#pragma once
#include "practice.h"
#include <cstring>

namespace pfh::tap
{
inline std::vector<hrk::TempoPoint> orbitTempo()
{
    return {{0, 120}, {68, 150}, {108, 120}};
}
inline Source orbit(bool hard)
{
    Source s;
    s.audio = 2;
    s.difficulty = hard ? 2 : 1;
    s.tempo = orbitTempo();
    for (int l = 0; l < 2; ++l)
    {
        int sign = l ? 1 : -1;
        for (int i = 0; i <= 21; ++i)
        {
            double phase = i * 1.42;
            s.lines[l].push_back({std::min(164., 8. * i), 800 + sign * (370 + 65 * std::sin(phase)),
                                  515 + sign * 96 * std::sin(phase), sign * .53 * std::sin(phase * 1.22)});
        }
    }
    int id = 0;
    auto add = [&](double beat, int line, Kind kind, double x) {
        s.notes.push_back({++id, beat, x, line, kind, kind == Hold ? beat + 1.5 : 0., 1});
    };
    for (int bar = 0; bar < 40; ++bar)
    {
        int b = 4 + bar * 4, l = 1 + bar % 2;
        double x = bar % 4 < 2 ? -118 : 118;
        add(b, l, bar % 4 == 2 ? Hold : Tap, x);
        if (bar % 4 == 3 || (hard && bar % 2 == 0))
            add(b, 3 - l, Tap, -x);
        if (hard)
            add(b + 1, 3 - l, bar % 3 == 0 ? Flick : Drag, 0);
        add(b + 2, 3 - l, bar % 4 == 1 ? Flick : bar % 2 ? Tap : Drag, -x);
        if (hard && bar < 39)
        {
            add(b + 3, l, bar % 3 == 1 ? Drag : Tap, 0);
            if (bar % 4 == 3)
                add(b + 3.5, 3 - l, Tap, x);
        }
    }
    return s;
}
inline Chart compileSong(const Source &s, int64_t length)
{
    if (s.version != 1 || s.audio != 2 || s.difficulty < 1 || s.difficulty > 2 || s.notes.empty())
        throw std::invalid_argument("Orbit/manifest");
    if (length <= 0 || length > 180 * hrk::second)
        throw std::invalid_argument("Orbit/duration");
    Chart c;
    c.end = length;
    c.mix(s.audio);
    c.mix(s.difficulty);
    c.mix(length);
    auto mix = [&](double x) { c.mix(std::hash<double>{}(x)); };
    auto map = [&]() {
        try
        {
            return hrk::TimingMap(s.tempo);
        }
        catch (const std::exception &)
        {
            throw std::invalid_argument("Orbit/tempo");
        }
    }();
    auto time = [&](double b) {
        if (!(b >= 0 && b <= 164))
            throw std::invalid_argument("Orbit/beat");
        try
        {
            return map.beatToTime(b) + s.offset * ms;
        }
        catch (const std::exception &)
        {
            throw std::invalid_argument("Orbit/tempo");
        }
    };
    for (int i = 0; i <= 164; i++)
    {
        c.clicks.push_back(time(i));
        c.mix(time(i));
    }
    c.cues = c.clicks;
    for (int l = 0; l < 2; ++l)
    {
        auto &out = c.lines[l];
        if (s.lines[l].empty())
            throw std::invalid_argument("Orbit/line");
        c.mix(s.lines[l].size());
        for (auto k : s.lines[l])
        {
            auto t = time(k.beat);
            if ((!out.empty() && out.back().first >= t) || !std::isfinite(k.x) || !std::isfinite(k.y) ||
                !std::isfinite(k.angle))
                throw std::invalid_argument("Orbit/key");
            out.push_back({t, {k.x, k.y, k.angle}});
            c.mix(t);
            mix(k.x);
            mix(k.y);
            mix(k.angle);
        }
    }
    std::set<int> ids;
    for (auto n : s.notes)
    {
        if (!ids.insert(n.id).second || n.line < 1 || n.line > 2 || n.kind < Tap || n.kind > Hold ||
            !std::isfinite(n.x) || (n.side != 1 && n.side != -1))
            throw std::invalid_argument("Orbit/note");
        auto t = time(n.beat), tail = n.kind == Hold ? time(n.tail) : int64_t(0);
        if (n.kind == Hold ? tail <= t + windowNs : n.tail != 0)
            throw std::invalid_argument("Orbit/tail");
        if (t < 0 || std::max(t, tail) + windowNs > length)
            throw std::invalid_argument("Orbit/window");
        c.notes.push_back({n.id, t, n.x, n.line, n.kind, tail, n.side});
        c.mix(n.id);
        c.mix(t);
        mix(n.x);
        c.mix(n.line);
        c.mix(n.kind);
        c.mix(tail);
        c.mix(n.side);
    }
    std::stable_sort(c.notes.begin(), c.notes.end(), [](auto a, auto b) { return a.t < b.t; });
    return c;
}

// Canonical 44-byte little-endian WAV for the two supported little-endian targets.
using Wave = std::vector<int16_t>;
inline Wave wave(int frames)
{
    if (frames <= 0 || frames > 180 * 48000)
        throw std::invalid_argument("Orbit/WAV.duration");
    Wave w(22 + frames * 2);
    auto data = reinterpret_cast<unsigned char *>(w.data());
    auto put = [&](int at, uint32_t n) { std::memcpy(data + at, &n, 4); };
    std::memcpy(data, "RIFF", 4);
    put(4, 36 + frames * 4);
    std::memcpy(data + 8, "WAVEfmt ", 8);
    put(16, 16);
    w[10] = 1;
    w[11] = 2;
    put(24, 48000);
    put(28, 192000);
    w[16] = 4;
    w[17] = 16;
    std::memcpy(data + 36, "data", 4);
    put(40, frames * 4);
    return w;
}
inline int64_t duration(const Wave &w)
{
    if (w.size() <= 22 || w.size() > 22 + 180 * 96000 || (w.size() % 2))
        throw std::invalid_argument("Orbit/WAV.size");
    auto bytes = reinterpret_cast<const unsigned char *>(w.data());
    auto field = [&](int at) {
        uint32_t n;
        std::memcpy(&n, bytes + at, 4);
        return n;
    };
    if (std::memcmp(bytes, "RIFF", 4) || field(4) != w.size() * 2 - 8 || std::memcmp(bytes + 8, "WAVEfmt ", 8) ||
        field(16) != 16 || w[10] != 1 || w[11] != 2 || field(24) != 48000 || field(28) != 192000 || w[16] != 4 ||
        w[17] != 16 || std::memcmp(bytes + 36, "data", 4) || field(40) != w.size() * 2 - 44)
        throw std::invalid_argument("Orbit/WAV.header");
    return (w.size() - 22) * hrk::second / 96000;
}
// Original score. One count-in bar, two themes, accelerated bridge, reprise and cadence.
inline Wave music()
{
    hrk::TimingMap map(orbitTempo());
    auto frame = [&](double b) { return int(map.beatToTime(b) * 48000 / hrk::second); };
    auto w = wave(frame(164));
    std::array<float, 4096> sine{};
    for (int i = 0; i < 4096; ++i)
        sine[i] = float(std::sin(i * 6.283185307179586 / 4096));
    auto voice = [&](double beat, double beats, int pitch, int gain, int pan, bool drum = false) {
        int start = frame(beat), len = frame(beat + beats) - start;
        auto step = uint32_t(440. * std::exp2((pitch - 69) / 12.) * 4294967296. / 48000);
        uint32_t phase = 0;
        for (int i = 0; i < len; ++i)
        {
            float env = 1.f - float(i) / len;
            phase += drum ? step + uint32_t(step * 3.f * env * env) : step;
            float a = gain * env * env * std::min(1.f, i / 96.f) * (sine[phase >> 20] + .18f * sine[(phase * 2) >> 20]);
            int j = 22 + 2 * (start + i);
            w[j] += int16_t(a * (1 - pan * .01f));
            w[j + 1] += int16_t(a * (1 + pan * .01f));
        }
    };
    for (int i = 0; i < 4; i++)
        voice(i, .25, i ? 76 : 83, 6000, 0);
    const int root[] = {38, 34, 41, 36, 43, 38, 34, 33};
    const int theme[][8] = {{74, 0, 69, 72, 77, 76, 0, 69},
                            {81, 77, 0, 74, 72, 0, 76, 77},
                            {70, 74, 79, 0, 81, 77, 76, 72},
                            {77, 0, 74, 69, 72, 76, 74, 0}};
    for (int bar = 0; bar < 40; ++bar)
    {
        int b = 4 + 4 * bar, r = bar == 39 ? 38 : root[bar % 8], part = bar < 8 ? 0 : bar < 16 ? 1 : bar < 26 ? 2 : 3;
        int third = r == 38 || r == 43 ? 3 : 4;
        for (int d : {0, third, 7})
            voice(b, 4, r + 12 + d, 1450, (d - 3) * 8);
        voice(b, 2, r, 4400, 0);
        voice(b + 2, 2, bar == 39 ? r : r + 7, 3300, 0);
        for (int i = 0; i < (bar == 39 ? 5 : 8); ++i)
        {
            auto beat = b + i * .5;
            if (i % 2 == 0)
                voice(beat, .35, 29, 5600, 0, true);
            else
                voice(beat, .12, 98, 1200, 24, true);
            int note = theme[part][(i + 2 * (bar % 4)) % 8];
            if (bar == 39)
            {
                if (i == 0)
                    voice(beat, 4, 74, 4900, 0);
                continue;
            }
            if (note)
                voice(beat, .9, note, 3900, -12);
            if (part != 0 && i % 2)
                voice(beat, .48, r + 24 + (i == 3 ? third : 7), 2100, 38);
        }
    }
    return w;
}
} // namespace pfh::tap
