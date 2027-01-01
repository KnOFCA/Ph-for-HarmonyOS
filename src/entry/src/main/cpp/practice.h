#pragma once
#include "kernel/timeline/timeline.h"
#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <tuple>
namespace pfh::tap
{
using hrk::ms;
constexpr int64_t endNs = 30000 * ms, windowNs = 120 * ms, slack = 40 * ms;
enum Kind
{
    Tap,
    Drag,
    Flick,
    Hold
};
using Action = hrk::InputPhase;
constexpr Action Press=Action::Down, Move=Action::Move, Up=Action::Up, Cancel=Action::Cancel;
struct Pose
{
    double x, y, angle;
};
struct Key
{
    double beat, x, y, angle;
};
struct SourceNote
{
    int id;
    double beat, x;
    int line = 1;
    Kind kind = Tap;
    double tail = 0;
    int side = 1;
};
struct Source
{
    int version = 1, audio = 1, offset = 0;
    std::vector<hrk::TempoPoint> tempo = {{0, 120}, {20, 150}, {45, 120}};
    std::vector<SourceNote> notes;
    int difficulty = 0;
    std::array<std::vector<Key>, 2> lines;
};
inline Source practice()
{
    Source s;
    int id = 0;
    for (int i = 4; i <= 64; i++)
    {
        double beat = i == 64 ? 64.76 : i;
        s.notes.push_back({++id, beat, i % 2 ? 1120. : 480.});
        if (i % 8 == 0 && i < 64)
            s.notes.push_back({++id, beat, 1120.});
    }
    return s;
}
struct Note
{
    int id;
    int64_t t;
    double x;
    int line = 1;
    Kind kind = Tap;
    int64_t tail = 0;
    int side = 1;
};
struct Chart
{
    std::vector<int64_t> cues;
    std::vector<Note> notes;
    std::vector<int64_t> clicks;
    uint64_t hash = 14695981039346656037ULL;
    void mix(uint64_t value)
    {
        hash = (hash ^ value) * 1099511628211ULL;
    }
    int64_t end = endNs;
    std::array<std::vector<std::pair<int64_t, Pose>>, 2> lines;
    Pose pose(int line, int64_t t) const
    {
        auto &keys = lines.at(line - 1);
        if (keys.empty())
            return {0, y(t), 0};
        auto prev = keys.front();
        if (t <= prev.first)
            return prev.second;
        for (auto &[time, b] : keys)
        {
            if (time <= t)
            {
                prev = {time, b};
                continue;
            }
            auto a = prev.second;
            double u = double(t - prev.first) / (time - prev.first);
            return {a.x + u * (b.x - a.x), a.y + u * (b.y - a.y), a.angle + u * (b.angle - a.angle)};
        }
        return prev.second;
    }
    Pose target(const Note &n, int64_t t, double approach = 0) const
    {
        auto p = pose(n.line, t);
        auto a = std::cos(p.angle), b = std::sin(p.angle);
        return {p.x + n.x * a + n.side * approach * b, p.y + n.x * b - n.side * approach * a, p.angle};
    }
    // Horizontal line, keyframes at beats 0,20,45,65.
    double y(int64_t t) const
    {
        const double ys[] = {640, 520, 690, 640};
        for (int i = 0; i < 3; i++)
        {
            int k[] = {0, 20, 45, 65};
            auto a = clicks[k[i]], b = clicks[k[i + 1]];
            if (t <= b)
                return ys[i] + (ys[i + 1] - ys[i]) * std::max<int64_t>(0, t - a) / (b - a);
        }
        return ys[3];
    }
};
inline Chart compile(const Source &s)
{
    if (s.version != 1 || s.audio != 1 || s.notes.empty())
        throw std::invalid_argument("Tap30/manifest");
    Chart c;
    try
    {
        hrk::TimingMap map(s.tempo);
        auto time = [&](double beat) { return map.beatToTime(beat) + s.offset * ms; };
        for (int i = 0; i <= 65; i++)
        {
            auto t = time(i);
            c.clicks.push_back(t);
            c.mix(t);
            c.mix(uint64_t(c.clicks.size()));
        }
        std::set<int> ids;
        for (auto n : s.notes)
        {
            if (!ids.insert(n.id).second || n.line != 1 || !(n.x >= 0 && n.x <= 1600) || !std::isfinite(n.beat) ||
                n.beat < 0 || n.beat > 65)
                throw std::invalid_argument("Tap30/note");
            auto t = time(n.beat);
            if (t < 0 || t + windowNs > endNs)
                throw std::invalid_argument("Tap30/window");
            c.notes.push_back({n.id, t, n.x});
            c.mix(n.id);
            c.mix(t);
            c.mix(std::hash<double>{}(n.x));
        }
    }
    catch (const std::invalid_argument &e)
    {
        if (std::string(e.what()).find("Tap30/") == 0)
            throw;
        throw std::invalid_argument("Tap30/tempo");
    }
    catch (const std::exception &)
    {
        throw std::invalid_argument("Tap30/tempo");
    }
    std::stable_sort(c.notes.begin(), c.notes.end(), [](auto a, auto b) { return a.t < b.t; });
    // One sound per onset, including simultaneous notes and the off-grid ending.
    for (int i = 0; i < 4; i++)
        if (c.clicks[i] >= 0 && c.clicks[i] < endNs)
            c.cues.push_back(c.clicks[i]);
    for (auto n : c.notes)
        c.cues.push_back(n.t);
    std::sort(c.cues.begin(), c.cues.end());
    c.cues.erase(std::unique(c.cues.begin(), c.cues.end()), c.cues.end());
    return c;
}
struct Down
{
    int64_t t;
    double x, y;
    bool interruption = false;
    int finger = 0;
    Action action = Press;
};
struct Result
{
    int id;
    char grade;
    int64_t error, points;
    int combo;
    bool operator==(const Result &o) const
    {
        return id == o.id && grade == o.grade && error == o.error && points == o.points && combo == o.combo;
    }
};
} // namespace pfh::tap
