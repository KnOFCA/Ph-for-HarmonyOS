#pragma once
#include "rules.h"
#include "kernel/gameplay/session.h"
#include "kernel/time/presentation.h"

namespace pfh::tap
{
class ChartLoader final : public hrk::IChartLoader
{
    std::shared_ptr<const RuntimeChart> current;

  public:
    explicit ChartLoader(std::shared_ptr<const RuntimeChart> c) : current(std::move(c))
    {
    }
    std::shared_ptr<const hrk::IRuntimeChart> load(const std::string &id) override
    {
        hrk::require(id == std::to_string(current->hash()), hrk::Error::ChartParseError);
        return current;
    }
};
// Submit PFH stage commands with HRK visual time. A rejected scene must not advance the presentation floor.
struct Scene final : hrk::IRenderBackend
{
    std::function<bool(int64_t)> draw;
    bool success = false;
    explicit Scene(std::function<bool(int64_t)> draw) : draw(std::move(draw))
    {
    }
    bool begin() override
    {
        return true;
    }
    void end() override
    {
    }
    void clear(hrk::Color) override
    {
    }
    void sprite(const hrk::SpriteDrawCommand &) override
    {
    }
};
struct Renderer final : hrk::IGameRenderer
{
    void render(const hrk::IRuntimeChart &, int64_t t, hrk::IRenderContext &out) override
    {
        auto &scene = static_cast<Scene &>(out);
        scene.success = scene.draw(t);
    }
    hrk::Error scene(const hrk::IRuntimeChart &c, int64_t t, hrk::IRenderContext &out, const hrk::IGameRules &) override
    {
        render(c, t, out);
        return static_cast<Scene &>(out).success ? hrk::Error::Ok : hrk::Error::BackendFailure;
    }
};
struct Module final : hrk::IGameModule
{
    std::shared_ptr<const RuntimeChart> chart;
    Statistics &stats;
    Module(const Chart &c, Statistics &s) : chart(std::make_shared<RuntimeChart>(c)), stats(s)
    {
    }
    hrk::GameDescriptor descriptor() const override
    {
        return {1, 1, 2};
    }
    std::unique_ptr<hrk::IChartLoader> createChartLoader() override
    {
        return std::make_unique<ChartLoader>(chart);
    }
    std::unique_ptr<hrk::IGameRules> createRules() override
    {
        return std::make_unique<Rules>(chart->data);
    }
    std::unique_ptr<hrk::IGameInput> createInput() override
    {
        return std::make_unique<AutoInput>();
    }
    std::unique_ptr<hrk::IGameRenderer> createRenderer() override
    {
        return std::make_unique<Renderer>();
    }
    std::unique_ptr<hrk::IScoreSystem> createScoreSystem() override
    {
        return std::make_unique<Scoring>(stats, chart->size());
    }
};
// OHAudio owns the stream. Its control thread publishes matching device samples
// and monotonic callback times, including silence after the last PCM frame.
struct Device final : hrk::IAudioBackend, hrk::MonotonicClock
{
    int64_t host = 0, stamp = 0, song = 0, end = 0;
    bool running = false;
    int64_t now() const override
    {
        return host;
    }
    hrk::Error load(const hrk::Pcm &pcm) override
    {
        end = pcm.duration();
        return hrk::Error::Ok;
    }
    hrk::Error start() override
    {
        running = true;
        return hrk::Error::Ok;
    }
    hrk::Error resume() override
    {
        return start();
    }
    hrk::Error pause() override
    {
        running = false;
        return hrk::Error::Ok;
    }
    void stop() override
    {
        running = false;
        stamp = song = 0;
    }
    hrk::Error seek(int64_t) override
    {
        return hrk::Error::InvalidState;
    }
    int64_t duration() const override
    {
        return end;
    }
    int64_t position() const override
    {
        return song;
    }
    bool clockSample(int64_t &h, int64_t &s) const override
    {
        h = stamp;
        s = song;
        return running && stamp > 0;
    }
    bool reorderInputs() const override
    {
        return true;
    }
    int64_t inputDeliveryGrace() const override
    {
        return slack;
    }
};
class Round : public Statistics
{
    Module module;
    Device device;
    hrk::TimingSettings settings;
    std::unique_ptr<hrk::GameplaySession> session;
    hrk::PresentationClock visual{ms, 1, 100 * ms, 100 * ms};
    hrk::ClockMapper admission;
    hrk::SampleHistory samples;
    int64_t epoch = 0;
    size_t pending = 0;
    int64_t latestAccepted = 0, newestHost = -1;
    bool awaitingTail = false;
    hrk::PlaybackProgress recovery{&device};
    bool advanced = false;
    hrk::RuntimeMode mode = hrk::RuntimeMode::Play;
    const hrk::Pcm &pcm;
    bool prepare(hrk::RuntimeMode next, const hrk::Replay *replay = nullptr)
    {
        if (state() != hrk::SessionState::Created)
            return false;
        mode = next;
        return session->load(module.chart, pcm, mode, replay, settings) == hrk::Error::Ok;
    }

  public:
    bool failed = false;
    int late = 0;
    Round(const Chart &c, const hrk::Pcm &data, hrk::TimingSettings timing = {})
        : module(c, *this), settings(timing),
          session(std::make_unique<hrk::GameplaySession>(module, device, hrk::ControlPolicy::Runtime, &device)),
          pcm(data)
    {
        hrk::require(data.sampleRate == 48000 && data.channels == 2 && data.samples.size() % 2 == 0 &&
                         data.duration() == c.end && timing.valid(),
                     hrk::Error::InvalidArgument);
    }
    Round(const Round &) = delete;
    Round &operator=(const Round &) = delete;
    bool play()
    {
        return prepare(hrk::RuntimeMode::Play);
    }
    bool load(const hrk::Replay &tape)
    {
        return prepare(hrk::RuntimeMode::Replay, &tape);
    }
    void autoplay()
    {
        hrk::require(prepare(hrk::RuntimeMode::AutoPlay), hrk::Error::InvalidState);
    }
    hrk::SessionState state() const
    {
        return session->state();
    }
    hrk::FaultCause fault() const
    {
        return session->faultCause();
    }
    int64_t committed() const
    {
        return session->committedTime();
    }
    size_t queued() const
    {
        return pending;
    }
    int64_t score() const
    {
        return session->score().value;
    }
    const hrk::Replay &tape() const
    {
        return session->replay();
    }
    bool start(int64_t host)
    {
        if (failed || host < 0 || state() == hrk::SessionState::Playing || state() == hrk::SessionState::Finished)
            return false;
        if (state() == hrk::SessionState::Created && !prepare(hrk::RuntimeMode::Play))
            return false;
        device.host = host;
        device.stamp = 0;
        auto status = state() == hrk::SessionState::Paused ? session->resume(host) : session->start(host);
        if (status != hrk::Error::Ok)
            return false;
        // SongClock is monotonic. A negative offset may have committed the
        // final note before the audio has reached EOF. Do not start HRK's
        // EOF timeout during the renderer's fresh prefill in that case.
        awaitingTail = session->time() >= device.end;
        if (awaitingTail)
            recovery.reset(device.song);
        epoch = host;
        samples = {};
        admission.anchor(host, device.position());
        visual.reset(1, host, device.position());
        return true;
    }
    bool suspend()
    {
        if (state() != hrk::SessionState::Playing || failed)
            return false;
        // pause() clears both HRK queues. The platform is quiescent here.
        // Close delivery through the last accepted touch using HRK's own
        // ordering. Never publish this delivery horizon as a device sample.
        if (mode == hrk::RuntimeMode::Play && (pending || !session->replay().events.empty()))
        {
            mapBatchEnd();
            const auto physical = device.song;
            // A Hold may already have ended inside the grace window even if
            // no packets remain. An interruption wins a tie with its tail.
            const auto cut = physical - settings.inputMs * ms - 1;
            const auto boundary = std::min(device.end, std::max(pending ? latestAccepted : committed(), cut));
            device.song = boundary + slack + std::max(settings.inputMs, 0) * ms;
            device.stamp = 0;
            pump();
            device.song = physical;
            if (failed || pending || state() != hrk::SessionState::Playing)
            {
                failed = true;
                stop();
                return false;
            }
        }
        if (session->pause() != hrk::Error::Ok)
            return false;
        pending = 0;
        visual.pause(device.position());
        return true;
    }
    void stop()
    {
        session->stop();
        pending = 0;
    }
    bool submit(Down e)
    {
        if (failed || state() != hrk::SessionState::Playing || mode != hrk::RuntimeMode::Play)
            return false;
        // PFH closes the exact committed instant and aborts at 257 queued events.
        // HRK still receives raw timestamps and applies the offset once.
        int64_t mapped;
        if (admission.map(e.t, mapped) != hrk::Error::Ok)
            return false;
        const auto corrected = mapped - settings.inputMs * ms;
        if (corrected > device.end)
            return false;
        if (corrected < 0 || (advanced && corrected <= committed()))
        {
            ++late;
            return false;
        }
        if (pending >= 256)
        {
            failed = true;
            session->stop();
            pending = 0;
            return false;
        }
        auto result = session->push({e.interruption ? cancelAllId : uint32_t(e.finger),
                                     e.interruption ? hrk::InputPhase::Cancel : e.action, encode(e.x, e.y), e.t});
        if (result != hrk::Error::Ok)
        {
            failed = result == hrk::Error::QueueFull;
            return false;
        }
        newestHost = std::max(newestHost, e.t);
        ++pending;
        return true;
    }
    bool update(int64_t song, int64_t stamp, int64_t now)
    {
        if (failed || state() != hrk::SessionState::Playing)
            return false;
        device.host = now;
        device.stamp = stamp;
        device.song = song;
        // Replay and autoplay have no HRK input grace. Keep the final frame
        // open for the same 40 ms as live play, without changing PCM duration.
        if (mode != hrk::RuntimeMode::Play && song >= device.end)
            device.song = song < device.end + slack ? device.end - 1 : device.end;
        if (stamp > 0 && samples.inspect(stamp, device.song, epoch, now) == hrk::SampleHistory::Result::Fresh)
        {
            admission.synchronize(stamp, device.song);
            visual.synchronize({stamp, device.song, 1});
        }
        if (awaitingTail)
        {
            if ((stamp <= 0 || song < device.end) && !recovery.stalled(song, hrk::maxTime))
                return false;
            awaitingTail = false;
        }
        mapBatchEnd();
        return pump();
    }

  private:
    // HRK maps newly queued events on update, not on submit. Retained
    // events keep their original times across subsequent device samples.
    void mapBatchEnd()
    {
        if (newestHost < 0)
            return;
        int64_t mapped;
        if (admission.map(newestHost, mapped) == hrk::Error::Ok)
            latestAccepted = std::max(latestAccepted, mapped - settings.inputMs * ms);
        newestHost = -1;
    }
    bool pump()
    {
        auto before = session->diagnostics();
        auto result = session->update();
        auto &after = session->diagnostics();
        if (mode == hrk::RuntimeMode::Play)
        {
            auto rejected = after.rejectedInputs - before.rejectedInputs;
            pending -= after.inputs - before.inputs + rejected;
            late += int(rejected);
            if (!pending)
                latestAccepted = 0;
        }
        advanced = advanced || device.song >= slack + std::max(settings.inputMs, 0) * ms;
        failed = fault() != hrk::FaultCause::None ||
                 (result != hrk::Error::Ok && result != hrk::Error::LateInput && result != hrk::Error::StaleInput &&
                  result != hrk::Error::InvalidArgument);
        if (state() != hrk::SessionState::Finished)
            return false;
        pending = 0;
        failed = failed || results.size() != module.chart->size();
        return !failed;
    }

  public:
    bool render(int64_t host, std::function<bool(int64_t)> draw)
    {
        // The paused view freezes at the real PCM position, independent of
        // the delivery horizon used to drain pending touches.
        if (state() == hrk::SessionState::Paused)
            return draw(std::clamp(device.position() + settings.visualMs * ms, int64_t{0}, device.end));
        Scene scene(std::move(draw));
        return session->renderTimed(scene, {host}, visual) == hrk::Error::Ok && scene.success;
    }
};
} // namespace pfh::tap
