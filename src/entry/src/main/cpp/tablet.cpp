#include "diagnostic.h"
#include "orbit.h"
#include "stage.h"
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <ace/xcomponent/native_interface_xcomponent.h>
#include <atomic>
#include <cstring>
#include <ctime>
#include <hilog/log.h>
#include <memory>
#include <mutex>
#include <napi/native_api.h>
#include <ohaudio/native_audio_routing_manager.h>
#include <ohaudio/native_audiorenderer.h>
#include <ohaudio/native_audiostreambuilder.h>
#include <string>

namespace
{
using namespace pfh;
using XC = OH_NativeXComponent;
std::mutex lock;
OH_AudioRenderer *audio = nullptr;
OutputGuard output;
int64_t nextRouteCheck = 0;
OH_AudioRoutingManager *routing = nullptr;
int16_t pcm[(prefill + length) * 2];
int64_t songFrames = 30 * 48000;
std::vector<int16_t> clicks;
tap::Chart chart;
tap::Stage stage;
std::unique_ptr<tap::Round> game;
tap::Tape lastTape{};
std::vector<tap::Result> previous;
int mode = 0;
int64_t nsAt(int64_t frame)
{
    return frame * 1000000000LL / 48000;
}
int selection = -1;
void prepare(int level)
{
    if (selection == level)
        return;
    if (level)
    {
        auto wav = tap::music();
        auto next = tap::compileSong(tap::orbit(level == 2), tap::duration(wav));
        songFrames = (wav.size() - 22) / 2;
        clicks.assign(prefill * 2, 0);
        clicks.insert(clicks.end(), wav.begin() + 22, wav.end());
        chart = std::move(next);
        selection = level;
        return;
    }
    selection = 0;
    songFrames = 30 * 48000;
    clicks.clear();
    chart = tap::compile(tap::practice());
    clicks.resize((songFrames + prefill) * 2);
    for (auto t : chart.cues)
    {
        auto startFrame = prefill + t * 48 / tap::ms;
        for (int i = 0; i < 480 && startFrame + i < prefill + songFrames; i++)
            clicks[2 * (startFrame + i)] = clicks[2 * (startFrame + i) + 1] = sample(prefill + i);
    }
}
int64_t cursor = 0, base = 0, pos = 0, stamp = 0, raw = 0;
Window queue;
Touch touch;
Watch watch{};
std::string state = "就绪", route;
int rounds = 0, flashes = 0, lastFlash = -1;
bool freezeFrame = false, progressed = false;
std::map<int, int> originSide;
bool crossed = false;
bool fast = false, injected = false, dirty = true;
EGLDisplay display = EGL_NO_DISPLAY;
EGLSurface surface = EGL_NO_SURFACE;
EGLContext context = EGL_NO_CONTEXT;
uint64_t width = 0, height = 0;
void *active = nullptr;
int64_t now()
{
    timespec t{};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}
// Query the game output on the control thread, never in writeData.
// A renderer may disappear between two rounds, including its notification.
uint64_t preferredOutput()
{
    if (!routing && OH_AudioManager_GetAudioRoutingManager(&routing))
        return 0;
    OH_AudioDeviceDescriptorArray *devices = nullptr;
    auto result = OH_AudioRoutingManager_GetPreferredOutputDevice(routing, AUDIOSTREAM_USAGE_GAME, &devices);
    uint64_t key = 0;
    if (!result && devices && devices->size && devices->descriptors && devices->descriptors[0])
    {
        auto *d = devices->descriptors[0];
        OH_AudioDevice_Type type{};
        uint32_t id = 0;
        if (!OH_AudioDeviceDescriptor_GetDeviceType(d, &type) && !OH_AudioDeviceDescriptor_GetDeviceId(d, &id))
            key = (uint64_t(id) << 32) | uint32_t(type);
    }
    if (devices)
        OH_AudioRoutingManager_ReleaseDevices(routing, devices);
    return key;
}
bool checkOutput(bool confirm, bool force)
{
    auto t = now();
    if (!force && !output.paused() && t < nextRouteCheck)
        return true;
    nextRouteCheck = t + 32000000;
    bool signalled = output.paused();
    auto device = preferredOutput();
    bool allowed = confirm ? output.confirm(device) : output.accepts(device);
    if (confirm || !allowed)
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "output %{public}s type=%{public}u notified=%{public}d",
                     confirm ? "bind" : "stop", uint32_t(device), int(signalled));
    return allowed;
}
void stop(const char *reason)
{
    touch.clear();
    originSide.clear();
    freezeFrame = false;
    if (audio)
    {
        OH_AudioRenderer_Stop(audio);
        OH_AudioRenderer_Release(audio);
        audio = nullptr;
    }
    dirty = true;
    state = reason;
    if (game && state == "暂停")
        game->pause(nsAt(pos));
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1",
                 "%{public}s frame=%{public}lld audio=%{public}d contacts=%{public}d pending=%{public}d", reason,
                 (long long)pos, audio != nullptr, (int)touch.fingers.size(), (int)queue.pending.size());
    stamp = 0;
}
OH_AudioData_Callback_Result writeData(OH_AudioRenderer *, void *, void *out, int32_t bytes)
{
    // Each renderer starts with fresh silence, even when resuming.
    auto dst = static_cast<int16_t *>(out);
    memset(out, 0, bytes);
    if (output.paused())
        return AUDIO_DATA_CALLBACK_RESULT_VALID;
    int64_t frames = bytes / 4;
    auto skip = std::clamp<int64_t>(prefill - cursor, 0, frames);
    auto from = base + cursor + skip;
    auto n = std::min(frames - skip, prefill + (game ? songFrames : length) - from);
    if (n > 0)
        memcpy(dst + skip * 2, (game ? clicks.data() : pcm) + from * 2, n * 4);
    cursor += frames;
    return AUDIO_DATA_CALLBACK_RESULT_VALID;
}
bool openAudio(bool low)
{
    OH_AudioStreamBuilder *b = nullptr;
    if (OH_AudioStreamBuilder_Create(&b, AUDIOSTREAM_TYPE_RENDERER))
        return false;
    bool failed =
        OH_AudioStreamBuilder_SetSamplingRate(b, 48000) || OH_AudioStreamBuilder_SetChannelCount(b, 2) ||
        OH_AudioStreamBuilder_SetSampleFormat(b, AUDIOSTREAM_SAMPLE_S16LE) ||
        OH_AudioStreamBuilder_SetRendererInfo(b, AUDIOSTREAM_USAGE_GAME) ||
        OH_AudioStreamBuilder_SetLatencyMode(b,
                                             low ? AUDIOSTREAM_LATENCY_MODE_FAST : AUDIOSTREAM_LATENCY_MODE_NORMAL) ||
        OH_AudioStreamBuilder_SetRendererWriteDataCallback(b, writeData, nullptr) ||
        OH_AudioStreamBuilder_SetRendererOutputDeviceChangeCallback(
            b, [](OH_AudioRenderer *, void *, OH_AudioStream_DeviceChangeReason) { output.interrupt(); }, nullptr) ||
        OH_AudioStreamBuilder_SetRendererInterruptCallback(
            b,
            [](OH_AudioRenderer *, void *, OH_AudioInterrupt_ForceType, OH_AudioInterrupt_Hint) { output.interrupt(); },
            nullptr) ||
        OH_AudioStreamBuilder_GenerateRenderer(b, &audio);
    OH_AudioStreamBuilder_Destroy(b);
    OH_AudioStream_LatencyMode mode;
    if (failed || OH_AudioRenderer_GetLatencyMode(audio, &mode) || OH_AudioRenderer_Start(audio))
    {
        stop("音频失败 · 请重试");
        return false;
    }
    route = mode == AUDIOSTREAM_LATENCY_MODE_FAST ? "FAST" : "NORMAL";
    return true;
}
void start(bool resume, bool automatic = false)
{
    stop("准备");
    if (!surface)
    {
        state = "画面不可用 · 请重试";
        return;
    }
    if (!resume)
    {
        queue = Window{};
        touch = Touch{};
        pos = 0;
        flashes = 0;
        lastFlash = -1;
        injected = false;
    }
    base = pos;
    raw = 0;
    cursor = 0;
    if (!checkOutput(!automatic, true))
    {
        stop(automatic ? "暂停" : "输出不可用 · 请重试");
        return;
    }
    if (!(fast && openAudio(true)) && !openAudio(false))
    {
        state = "音频失败 · 请重试";
        return;
    }
    if (!checkOutput(false, true))
    {
        stop("暂停");
        return;
    }
    watch = {0, now()};
    state = "播放";
    progressed = false;
    crossed = false;
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "mode %{public}s", route.c_str());
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "start base=%{public}lld", (long long)base);
}
void rect(double x, double y, double w, double h, float r, float g, float b)
{
    glScissor(x, height - y - h, w, h);
    glClearColor(r, g, b, 1);
    glClear(GL_COLOR_BUFFER_BIT);
}
bool draw()
{
    if (!eglMakeCurrent(display, surface, surface, context))
        return false;
    glEnable(GL_SCISSOR_TEST);
    View v(width, height);
    rect(0, 0, width, height, 0.03, 0.05, 0.09);
    rect(v.x, v.y, v.w, v.h, 0.08, 0.15, 0.23);
    auto f = displayFrame(pos, 0);
    if (game)
    {
        auto t = std::min(chart.end, nsAt(pos));
        auto unit = v.w / 1600;
        auto box = [&](double x, double y, double w, double h, float r, float g, float b) {
            rect(v.x + (x - w / 2) * unit, v.y + (y - h / 2) * unit, w * unit, h * unit, r, g, b);
        };
        auto line = selection ? 0. : chart.y(t);
        auto beat = std::upper_bound(chart.cues.begin(), chart.cues.end(), t);
        bool pulse = beat != chart.cues.begin() && t - *(beat - 1) < 70000000;
        if (t < 2000 * tap::ms)
        {
            for (int i = 0; i < 4; i++)
                box(680 + i * 80, 350, 56, 16, i <= t / (500 * tap::ms) ? .95 : .24, .7, .4);
        }
        if (selection)
        {
            glViewport(v.x, height - v.y - v.h, v.w, v.h);
            glScissor(v.x, height - v.y - v.h, v.w, v.h);
            if (!stage.draw(chart, *game, t, pulse))
                return false;
        }
        else
        {
            box(800, line, 1480, pulse ? 9 : 4, .45, .93, .88);
            for (double x : {480., 1120.})
            {
                box(x, 450, 2, 900, .16, .27, .36);
                box(x, line, 144, 34, .18, .42, .48);
                box(x, line, 138, 28, .08, .15, .23);
            }
            for (auto n : chart.notes)
            {
                if (game->hit.count(n.id))
                    continue;
                auto dt = (n.t - t) / 1e9;
                auto y = line - dt * 520;
                if (y < 20 || dt < -.12)
                    continue;
                box(n.x, y, 132, 32, .14, .49, .61);
                box(n.x, y, 124, 22, dt <= .12 ? 1 : .43, .91, dt <= .12 ? .45 : 1);
            }
        }
        rect(v.x, v.y + v.h - 8, v.w * t / chart.end, 8, .4, .9, .8);
    }
    else if (audio && raw >= prefill && f < length && f % 24000 < 3840)
    {
        rect(v.x + v.w * .4, v.y + v.h * .32, v.w * .2, v.h * .36, 1, 1, 1);
        if (lastFlash != f / 24000)
        {
            lastFlash = f / 24000;
            ++flashes;
        }
    }
    if (!game)
        rect(v.x, v.y + v.h - 12, v.w * f / length, 12, .4, .9, .8);
    for (auto &[id, trail] : touch.fingers)
    {
        int size = 12;
        for (auto p : trail)
        {
            size += 2;
            rect(v.x + v.w * p.x - size / 2, v.y + v.h * p.y - size / 2, size, size, id % 2 ? .95 : .35, .8,
                 id % 3 ? .4 : 1);
        }
    }
    bool ok = eglSwapBuffers(display, surface);
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    return ok;
}
void tick()
{
    if (audio)
    {
        if (!checkOutput(false, false))
        {
            stop("暂停");
            return;
        }
        int64_t frame = 0, ns = 0;
        auto result = OH_AudioRenderer_GetTimestamp(audio, CLOCK_MONOTONIC, &frame, &ns);
        auto t = now();
        if (result || ns <= 0)
        {
            if (t - watch.since >= 1000000000)
                stop("ClockStall · 请重试");
            return;
        }
        if (std::abs(t - ns) > 1000000000)
        {
            stop("时钟异常 · 请退出");
            return;
        }
        if (freezeFrame)
            frame = watch.frame;
        if (!watch.progress(frame, t))
        {
            stop("ClockStall · 请重试");
            return;
        }
        raw = frame;
        stamp = ns;
        pos = position(base, frame);
        if (!progressed && pos > base)
        {
            progressed = true;
            OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "progress");
        }
        // Inject at the first measured crossing, before advancing the watermark.
        if (game)
        {
            if (game->failed)
            {
                stop("输入溢出 · 请重试");
                return;
            }
            if (game->advance(nsAt(pos)))
            {
                if (!checkOutput(false, true))
                {
                    stop("换路中断 · 请重试");
                    return;
                }
                if (mode == 22 && previous != game->results)
                {
                    stop("回放不一致 · 请重试");
                    return;
                }
                lastTape = game->tape;
                previous = game->results;
                stop("结算");
                OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM2",
                             "finish mode=%{public}d score=%{public}lld p=%{public}d g=%{public}d miss=%{public}d "
                             "late=%{public}d frame=%{public}lld",
                             mode, (long long)game->score(), game->p, game->g, game->miss, game->late, (long long)pos);
            }
        }
        else if (!injected && pos >= length)
        {
            injected = true;
            if (!queue.push(length) || !queue.push(length - 96))
            {
                stop("末窗失败 · 请重试");
                return;
            }
        }
        if (!game && queue.advance(pos))
        {
            OH_LOG_Print(LOG_APP, LOG_INFO, 0x0001, "PFHM1",
                         "end %{public}s round=%{public}d frame=%{public}lld last=%{public}lld count=%{public}d "
                         "late=%{public}d flash=%{public}d",
                         route.c_str(), 11 - rounds, (long long)pos, (long long)queue.last, queue.count, queue.late,
                         flashes);
            stop("完成");
            if (--rounds > 0)
                start(false, true);
        }
    }
    if (surface && (dirty || audio))
    {
        dirty = false;
        if (!draw())
            stop("绘制失败 · 请重试");
    }
}
void release()
{
    if (audio)
        stop("暂停");
    touch.clear();
    if (surface)
        eglDestroySurface(display, surface);
    if (context)
        eglDestroyContext(display, context);
    stage = {};
    surface = EGL_NO_SURFACE;
    context = EGL_NO_CONTEXT;
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "release");
    active = nullptr;
}
void resize(XC *c, void *w)
{
    if (audio)
        stop("暂停");
    touch.clear();
    dirty = true;
    OH_NativeXComponent_GetXComponentSize(c, w, &width, &height);
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "view %{public}d x %{public}d", (int)width, (int)height);
}
void create(XC *c, void *w)
{
    std::lock_guard guard(lock);
    release();
    active = w;
    resize(c, w);
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint attr[] = {EGL_SURFACE_TYPE,
                     EGL_WINDOW_BIT,
                     EGL_RENDERABLE_TYPE,
                     EGL_OPENGL_ES3_BIT,
                     EGL_ALPHA_SIZE,
                     8,
                     EGL_RED_SIZE,
                     8,
                     EGL_GREEN_SIZE,
                     8,
                     EGL_BLUE_SIZE,
                     8,
                     EGL_NONE};
    EGLConfig cfg;
    EGLint n;
    if (!eglInitialize(display, nullptr, nullptr) || !eglChooseConfig(display, attr, &cfg, 1, &n) || !n)
    {
        OH_LOG_Print(LOG_APP, LOG_ERROR, 1, "PFHM1", "config error %{public}x", eglGetError());
        return;
    }
    EGLint attrs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    context = eglCreateContext(display, cfg, EGL_NO_CONTEXT, attrs);
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "context %{public}x", eglGetError());
    if (context)
        surface = eglCreateWindowSurface(display, cfg, (EGLNativeWindowType)w, nullptr);
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "egl %{public}x surface %{public}d", eglGetError(), surface != nullptr);
}
void cancelAll()
{
    int before = touch.fingers.size();
    touch.clear();
    originSide.clear();
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "cancel before=%{public}d after=%{public}d", before,
                 (int)touch.fingers.size());
}
void checkOverflow()
{
    if (queue.overflow)
        stop("输入溢出 · 请重试");
}
void input(XC *c, void *w)
{
    std::lock_guard guard(lock);
    OH_NativeXComponent_TouchEvent e{};
    if (active != w || !audio || output.paused() || OH_NativeXComponent_GetTouchEvent(c, w, &e))
        return;
    View v(width, height);
    bool playing = game && mode == 20 && stamp && raw >= prefill;
    auto delta = int64_t(e.timeStamp) - stamp;
    if (playing && std::abs(now() - int64_t(e.timeStamp)) > 1000000000)
    {
        stop("触摸时钟异常 · 请退出");
        return;
    }
    auto submit = [&](int id, Point p, tap::Action action) {
        if (playing)
            game->push({tap::correct(nsAt(pos) + delta, 0), p.x * 1600, p.y * 900, false, id, action});
    };
    if (e.type == OH_NATIVEXCOMPONENT_CANCEL)
    {
        if (playing)
            game->pause(nsAt(pos) + delta);
        cancelAll();
        return;
    }
    if (e.type == OH_NATIVEXCOMPONENT_UP)
    {
        if (touch.fingers.count(e.id))
            submit(e.id, v.map(e.x, e.y), tap::Up);
        touch.fingers.erase(e.id);
        originSide.erase(e.id);
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "up remaining=%{public}d", (int)touch.fingers.size());
        return;
    }
    if (e.type == OH_NATIVEXCOMPONENT_MOVE)
    {
        for (unsigned i = 0; i < e.numPoints; i++)
        {
            auto &p = e.touchPoints[i];
            auto before = touch.cancelled;
            auto point = v.map(p.x, p.y);
            if (touch.fingers.count(p.id))
                submit(p.id, point, point.valid() ? tap::Move : tap::Cancel);
            touch.move(p.id, point);
            if (touch.cancelled != before)
            {
                originSide.erase(p.id);
                OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "boundary cancelled=%{public}d contacts=%{public}d",
                             touch.cancelled, (int)touch.fingers.size());
            }
        }
        if (!crossed && touch.fingers.size() == 2)
        {
            int opposite = 0, sum = 0;
            for (auto &[id, trail] : touch.fingers)
            {
                int side = originSide.at(id);
                sum += side;
                if ((trail.back().x - .5) * side < -.15)
                    ++opposite;
            }
            if (sum == 0 && opposite == 2)
            {
                crossed = true;
                OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "cross=2");
            }
        }
        return;
    }
    if (e.type != OH_NATIVEXCOMPONENT_DOWN || !touch.down(e.id, v.map(e.x, e.y)))
        return;
    originSide[e.id] = v.map(e.x, e.y).x < .5 ? -1 : 1;
    auto delay = now() - e.timeStamp;
    if (std::abs(delay) > 1000000000)
    {
        stop("触摸时钟异常 · 请退出");
        return;
    }
    if (game)
    {
        if (mode == 20 && stamp && raw >= prefill)
        {
            auto p = v.map(e.x, e.y);
            submit(e.id, p, tap::Press);
            if (game->failed)
                stop("输入溢出 · 请重试");
        }
        return;
    }
    if (stamp && raw >= prefill)
        queue.push(eventFrame(pos, stamp, e.timeStamp, 0));
    OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "contacts=%{public}d delayMs=%{public}d", (int)touch.fingers.size(),
                 (int)(delay / 1000000));
    checkOverflow();
}
OH_NativeXComponent_Callback callbacks = {create,
                                          [](XC *c, void *w) {
                                              std::lock_guard guard(lock);
                                              if (w == active)
                                                  resize(c, w);
                                          },
                                          [](XC *, void *w) {
                                              std::lock_guard guard(lock);
                                              if (w == active)
                                              {
                                                  OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "destroy");
                                                  release();
                                              }
                                          },
                                          input};
// M1 diagnostic controls. Never submit artificial events outside an active run.
void inject(int cmd)
{
    switch (cmd)
    {
    case 6:
        freezeFrame = true;
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "freeze");
        break;
    case 7:
        for (int i = 0; i <= 256; i++)
            queue.push(length);
        checkOverflow();
        break;
    case 8: {
        int late = queue.late, pending = queue.pending.size(), count = queue.count;
        queue.push(queue.watermark);
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1",
                     "late delta=%{public}d pendingDelta=%{public}d countDelta=%{public}d", queue.late - late,
                     (int)queue.pending.size() - pending, queue.count - count);
        break;
    }
    case 9:
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "simulate route");
        output.interrupt();
        break;
    case 10:
        if (touch.fingers.empty())
        {
            touch.down(-1, {.25, .5});
            cancelAll();
        }
        break;
    }
}
napi_value command(napi_env env, napi_callback_info info)
{
    std::lock_guard guard(lock);
    napi_value arg, result;
    size_t n = 1;
    int32_t cmd = 0;
    napi_get_cb_info(env, info, &n, &arg, nullptr, nullptr);
    if (n)
        napi_get_value_int32(env, arg, &cmd);
    if (cmd >= 20 && cmd <= 42 && cmd % 10 <= 2 && !audio && state != "暂停")
    {
        try
        {
            prepare(cmd / 10 - 2);
            cmd = 20 + cmd % 10;
            auto next = std::make_unique<tap::Round>(chart);
            if (cmd == 21)
                next->autoplay();
            if (cmd == 22 && (previous.empty() || !next->load(lastTape)))
                state = "无有效回放";
            else
            {
                mode = cmd;
                game = std::move(next);
                fast = true;
                rounds = 1;
                start(false);
            }
        }
        catch (const std::exception &e)
        {
            state = std::string("加载失败 ") + e.what();
        }
    }
    else if (!game && (cmd == 1 || cmd == 2))
    {
        fast = cmd == 1;
        rounds = 10;
        start(false);
    }
    else if (cmd == 11 || cmd == 12)
    {
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "%{public}s", cmd == 11 ? "inactive" : "hidden");
        if (audio)
            stop("暂停");
    }
    else if (cmd >= 6 && cmd <= 10 && audio && !game)
        inject(cmd);
    else if (cmd == 3 && audio)
        stop("暂停");
    else if (cmd == 4 && state == "暂停")
    {
        OH_LOG_Print(LOG_APP, LOG_INFO, 1, "PFHM1", "resume frame=%{public}lld", (long long)pos);
        start(true);
    }
    else if (cmd == 5)
    {
        stop("就绪");
        game.reset();
        mode = 0;
        pos = 0;
        route.clear();
        lastTape = {};
        previous.clear();
    }
    else if (cmd == 0)
        tick();
    auto text = state + "  " + route + "  " + std::to_string(displayFrame(pos, 0) / 48) + " ms   触点 " +
                std::to_string(touch.fingers.size()) + "   取消 " + std::to_string(touch.cancelled) + "   迟到 " +
                std::to_string(queue.late) + "   闪标 " + std::to_string(flashes);
    if (game)
    {
        auto &r = *game;
        text = state + "  " + (mode == 20 ? "手打" : mode == 21 ? "自动" : "回放") + "  " + route;
        if (state == "结算")
        {
            text += "  " + std::to_string(r.score()) + " 分  最大连击 " + std::to_string(r.best) + "  P " +
                    std::to_string(r.p) + "  G " + std::to_string(r.g) + "  Miss " + std::to_string(r.miss) + "  早 " +
                    r.timingText();
            if (mode == 22)
                text += "  逐音一致";
        }
        else if (audio || state == "暂停")
        {
            text += "  " + std::to_string(std::min(pos, songFrames) / 48000) + " / " +
                    std::to_string(songFrames / 48000) + " s  连击 " + std::to_string(r.combo);
            if (!r.results.empty())
            {
                auto last = r.results.back();
                text += "  " + std::string(1, last.grade);
                if (last.grade != 'M')
                    text += " " + std::to_string(last.error / tap::ms) + " ms";
            }
        }
    }
    napi_create_string_utf8(env, text.c_str(), NAPI_AUTO_LENGTH, &result);
    return result;
}
} // namespace
void RegisterTablet(napi_env env, napi_value exports)
{
    static std::once_flag init;
    std::call_once(init, [] {
        for (int i = 0; i < length + prefill; i++)
            pcm[i * 2] = pcm[i * 2 + 1] = sample(i);
    });
    napi_value obj, fn;
    XC *c = nullptr;
    if (napi_get_named_property(env, exports, OH_NATIVE_XCOMPONENT_OBJ, &obj) == napi_ok &&
        napi_unwrap(env, obj, reinterpret_cast<void **>(&c)) == napi_ok && c)
        OH_NativeXComponent_RegisterCallback(c, &callbacks);
    napi_create_function(env, "tablet", NAPI_AUTO_LENGTH, command, nullptr, &fn);
    napi_set_named_property(env, exports, "tablet", fn);
}
