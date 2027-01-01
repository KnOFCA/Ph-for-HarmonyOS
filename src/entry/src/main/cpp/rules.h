#pragma once
#include "practice.h"
#include "interface/game/game.h"

namespace pfh::tap
{
struct RuntimeChart final : hrk::IRuntimeChart
{
    Chart data;
    explicit RuntimeChart(const Chart &chart) : data(chart)
    {
    }
    uint64_t hash() const override
    {
        return data.hash;
    }
    size_t size() const override
    {
        return data.notes.size();
    }
    int64_t endTime() const override
    {
        return data.end;
    }
};
inline const Chart &chartOf(const hrk::IRuntimeChart &chart)
{
    return static_cast<const RuntimeChart &>(chart).data;
}
// Power-of-two scales keep stage-space float coordinates exact in HRK's unit square.
constexpr float scaleX = 2048, scaleY = 1024;
inline hrk::Vec2 encode(double x, double y)
{
    return {float(x / scaleX), float(y / scaleY)};
}
constexpr uint32_t cancelAllId = UINT32_MAX;
inline Down decode(const hrk::InputEvent &e)
{
    return {e.songTime,
            e.position.x * scaleX,
            e.position.y * scaleY,
            e.phase == hrk::InputPhase::Cancel && e.pointerId == cancelAllId,
            int(e.pointerId),
            e.phase};
}
struct Statistics
{
    int p = 0, g = 0, miss = 0, combo = 0, best = 0, early = 0, lateHits = 0;
    std::set<int> hit;
    std::vector<Result> results;
    std::string timingText() const
    {
        return std::to_string(early) + "  \u665a " + std::to_string(lateHits);
    }
};
class Scoring final : public hrk::IScoreSystem
{
    Statistics &stats;
    size_t count;

  public:
    Scoring(Statistics &stats, size_t count) : stats(stats), count(count)
    {
    }
    void reset() override
    {
        stats = {};
    }
    hrk::Score score() const override
    {
        const auto value = count ? 1000000ULL * (10ULL * stats.p + 7ULL * stats.g) / (10ULL * count) : 0;
        return {value, uint32_t(stats.p), uint32_t(stats.miss)};
    }
    void add(const hrk::JudgmentResult &j) override
    {
        char grade = char(j.type);
        stats.hit.insert(int(j.entity));
        if (grade == 'M')
        {
            ++stats.miss;
            stats.combo = 0;
        }
        else
        {
            if (grade == 'P')
                ++stats.p;
            else
                ++stats.g;
            stats.best = std::max(stats.best, ++stats.combo);
            stats.early += j.error < 0;
            stats.lateHits += j.error > 0;
        }
        stats.results.push_back({int(j.entity), grade, j.error, int64_t(score().value), stats.combo});
    }
};
class Rules final : public hrk::IGameRules
{
    const Chart &c;
    std::set<int> hit;
    size_t next = 0;
    hrk::IJudgmentSink *sink = nullptr;
    void record(const Note &n, char grade, int64_t err)
    {
        hit.insert(n.id);
        sink->emit({uint64_t(n.id), uint32_t(grade), n.t, n.t + err, err});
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
        return std::hypot(e.x - double(float(p.x)), e.y - double(float(p.y)));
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
    explicit Rules(const Chart &chart) : c(chart)
    {
    }
    void reset(const hrk::IRuntimeChart &chart) override
    {
        discardContinuous(chart);
        next = 0;
        sampleAt = 0;
        hit.clear();
        alarms.clear();
        for (const auto &n : c.notes)
        {
            alarms.insert(n.t + windowNs);
            if (n.kind == Drag)
                alarms.insert(n.t);
        }
    }
    void advance(int64_t t, hrk::IJudgmentSink &out) override
    {
        sink = &out;
        until(t);
    }
    void input(const hrk::InputEvent &e, hrk::IJudgmentSink &out) override
    {
        sink = &out;
        judge(decode(e));
    }
    bool complete() const override
    {
        return hit.size() == c.notes.size();
    }
    bool hasContinuousState() const override
    {
        return !holds.empty() || !fingers.empty();
    }
    void interrupt(int64_t t, hrk::IJudgmentSink &out) override
    {
        sink = &out;
        judge({t, 0, 0, true});
    }
    void discardContinuous(const hrk::IRuntimeChart &) override
    {
        fingers.clear();
        holds.clear();
    }
};
struct AutoInput final : hrk::IGameInput
{
    std::vector<hrk::InputEvent> autoPlay(const hrk::IRuntimeChart &chart) override
    {
        const auto &c = chartOf(chart);
        std::vector<hrk::InputEvent> events;
        for (auto n : c.notes)
        {
            auto add = [&](int64_t t, Action a, double dx = 0) {
                auto p = c.target(n, t);
                events.push_back({uint32_t(n.id), a, encode(p.x + dx, p.y), t});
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

        std::stable_sort(events.begin(), events.end(),
                         [](const auto &a, const auto &b) { return a.songTime < b.songTime; });
        return events;
    }
};
} // namespace pfh::tap
