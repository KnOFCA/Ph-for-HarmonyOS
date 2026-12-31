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
enum Action
{
    Press,
    Move,
    Up,
    Cancel
};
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
inline int64_t correct(int64_t eventNs, int offsetMs)
{
    return eventNs - offsetMs * ms;
}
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
struct Tape
{
    std::array<uint64_t, 4> key;
    std::vector<Down> events;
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
class Round
{
    const Chart &c;
    std::multimap<int64_t, Down> pending;
    int64_t water = -1;
    size_t next = 0;
    bool playback = false, done = false;
    void record(const Note &n, char grade, int64_t err)
    {
        hit.insert(n.id);
        if (grade == 'M')
        {
            miss++;
            combo = 0;
        }
        else
        {
            if (grade == 'P')
                p++;
            else
                g++;
            best = std::max(best, ++combo);
            early += err < 0;
            lateHits += err > 0;
        }
        results.push_back({n.id, grade, err, score(), combo});
    }
    struct Finger
    {
        Down last;
        std::deque<Down> history;
        bool armed = true;
        int64_t motion = 0;
    };
    struct Binding
    {
        const Note *note;
        int finger;
        int64_t error;
        int64_t away = -1;
        bool released = false;
    };
    std::map<int, Finger> fingers;
    std::map<int, Binding> holds;
    std::set<int64_t> alarms;
    static char grade(int64_t dt)
    {
        return std::abs(dt) <= 60 * ms ? 'P' : 'G';
    }
    double distance(const Down &e, const Note &n, int64_t t) const
    {
        auto p = c.target(n, t);
        return std::hypot(e.x - p.x, e.y - p.y);
    }
    void track(int64_t t)
    {
        for (auto it = holds.begin(); it != holds.end();)
        {
            auto &h = it->second;
            auto &n = *h.note;
            auto f = fingers.find(h.finger);
            bool fail = h.away >= 0 && t - h.away > 80 * ms;
            if (!h.released)
            {
                if (f == fingers.end())
                    fail = true;
                else if (distance(f->second.last, n, t) <= 72)
                    h.away = -1;
                else if (h.away < 0)
                {
                    h.away = t;
                    alarms.insert(t + 80 * ms + 1);
                }
            }
            if (fail || t >= n.tail)
            {
                record(n, fail ? 'M' : grade(h.error), h.error);
                it = holds.erase(it);
            }
            else
                ++it;
        }
    }
    void contact(Down e, bool flick, bool coverage)
    {
        const Note *pick = nullptr;
        std::tuple<int64_t, double, int> key;
        for (size_t i = next; i < c.notes.size(); ++i)
        {
            auto &n = c.notes[i];
            auto dt = e.t - n.t;
            if (dt < -windowNs)
                break;
            if (dt > windowNs || hit.count(n.id) || holds.count(n.id))
                continue;
            bool ok = n.kind == Drag ? dt >= 0 : !coverage && (n.kind == Flick ? flick : e.action == Press);
            if (!ok)
                continue;
            auto d = distance(e, n, e.t);
            auto k = std::make_tuple(std::abs(dt), d, n.id);
            if (d <= 72 && (!pick || k < key))
            {
                pick = &n;
                key = k;
            }
        }
        if (!pick)
            return;
        auto err = e.t - pick->t;
        if (pick->kind == Hold)
        {
            holds.emplace(pick->id, Binding{pick, e.finger, err});
            alarms.insert(pick->tail);
        }
        else
        {
            record(*pick, grade(err), err);
            if (pick->kind == Flick)
                fingers.at(e.finger).armed = false;
        }
    }
    // Only chart deadlines, input and fixed song-time samples can change results.
    int64_t sampleAt = 0;
    void until(int64_t limit)
    {
        while (!alarms.empty() || !holds.empty() || !fingers.empty())
        {
            auto t = alarms.empty() ? c.end + 1 : *alarms.begin();
            if (!holds.empty() || !fingers.empty())
                t = std::min(t, sampleAt);
            if (t > limit || t > c.end)
                break;
            alarms.erase(t);
            if (t == sampleAt)
                sampleAt += ms;
            track(t);
            while (next < c.notes.size() && c.notes[next].t + windowNs <= t)
            {
                auto &n = c.notes[next++];
                if (!hit.count(n.id) && !holds.count(n.id))
                    record(n, 'M', 0);
            }
            if (next < c.notes.size() && c.notes[next].t <= t)
            {
                for (auto &[id, f] : fingers)
                {
                    auto e = f.last;
                    e.t = t;
                    contact(e, false, true);
                }
            }
        }
    }
    void judge(Down e)
    {
        until(e.t - 1);
        sampleAt = std::max(sampleAt, (e.t / ms + 1) * ms);
        if (e.interruption)
        {
            fingers.clear();
            for (auto &[id, h] : holds)
                h.released = false;
            track(e.t);
            return;
        }
        if (e.action == Up || e.action == Cancel)
        {
            for (auto &[id, h] : holds)
                if (h.finger == e.finger && !h.released && e.action == Up && e.t >= h.note->tail - 80 * ms)
                    h.released = true;
            fingers.erase(e.finger);
            track(e.t);
            return;
        }
        bool flick = false;
        if (e.action == Press)
            fingers[e.finger] = Finger{e, {}, true, e.t};
        auto it = fingers.find(e.finger);
        if (it == fingers.end())
            return;
        auto &f = it->second;
        if (e.action == Move)
        {
            while (!f.history.empty() && e.t - f.history.front().t > 50 * ms)
                f.history.pop_front();
            if (!f.armed && e.t - f.motion >= 50 * ms)
                f.armed = true;
            if (e.x != f.last.x || e.y != f.last.y)
                f.motion = e.t;
            for (auto &a : f.history)
                if (f.armed && std::hypot(e.x - a.x, e.y - a.y) >= 45)
                    flick = true;
        }
        f.history.push_back(e);
        f.last = e;
        track(e.t);
        contact(e, flick, false);
    }

  public:
    Tape tape;
    std::set<int> hit;
    std::vector<Result> results;
    int p = 0, g = 0, miss = 0, combo = 0, best = 0, early = 0, lateHits = 0, late = 0;
    bool failed = false;
    explicit Round(const Chart &chart) : c(chart), tape{{chart.hash, 1, 1, 2}, {}}
    {
        for (auto &n : c.notes)
        {
            alarms.insert(n.t + windowNs);
            if (n.kind == Drag)
                alarms.insert(n.t);
        }
    }
    // Queue rejections (late) are independent of successful late hits.
    std::string timingText() const
    {
        return std::to_string(early) + "  \u665a " + std::to_string(lateHits);
    }
    int64_t score() const
    {
        return 1000000LL * (10LL * p + 7LL * g) / (10LL * c.notes.size());
    }
    bool push(Down e)
    {
        if (done || failed || playback || e.t > c.end)
            return false;
        if (e.t <= water)
        {
            late++;
            return false;
        }
        if (pending.size() >= 256)
        {
            failed = true;
            return false;
        }
        pending.emplace(e.t, e);
        return true;
    }
    void pause(int64_t t)
    {
        push({t, 0, 0, true});
    }
    bool load(const Tape &src)
    {
        if (src.key != tape.key || water >= 0 || !pending.empty() || playback)
            return false;
        playback = true;
        for (auto e : src.events)
            pending.emplace(e.t, e);
        return true;
    }
    void autoplay()
    {
        Tape source{tape.key, {}};
        for (auto n : c.notes)
        {
            auto add = [&](int64_t t, Action a, double dx = 0) {
                auto p = c.target(n, t);
                source.events.push_back({t, p.x + dx, p.y, false, n.id, a});
            };
            if (n.kind == Flick)
            {
                add(n.t - 30 * ms, Press, -65);
                add(n.t, Move);
            }
            else
                add(n.t, Press);
            if (n.kind == Hold)
                for (auto t = n.t + 20 * ms; t < n.tail; t += 20 * ms)
                    add(t, Move);
            add(std::max(n.tail, n.t) + ms, Up);
        }
        load(source);
    }
    bool advance(int64_t t)
    {
        if (done || failed)
            return false;
        water = std::max(water, t - slack);
        while (!pending.empty() && pending.begin()->first <= water)
        {
            auto e = pending.begin()->second;
            pending.erase(pending.begin());
            tape.events.push_back(e);
            judge(e);
        }
        until(water);
        done = water >= c.end && results.size() == c.notes.size();
        return done;
    }
};
} // namespace pfh::tap
