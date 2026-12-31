#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <deque>
#include <map>
#include <set>

namespace pfh
{
constexpr int64_t length = 144000, prefill = 4800, margin = 1920;
// 100 ms silence followed by a 10 ms bipolar test pulse every half second.
inline int16_t sample(int64_t frame)
{
    if (frame < prefill || frame >= length + prefill)
        return 0;
    auto i = (frame - prefill) % 24000;
    return i < 480 ? (i % 48 < 24 ? 1 : -1) * std::min(i, 480 - i) * 16 : 0;
}
inline int64_t position(int64_t base, int64_t frame)
{
    return base + std::max<int64_t>(0, frame - prefill);
}
inline int64_t eventFrame(int64_t frame, int64_t stamp, int64_t event, int offsetMs)
{
    return frame + (event - stamp) * 48 / 1000000 - offsetMs * 48;
}
inline int64_t displayFrame(int64_t frame, int offsetMs)
{
    return std::clamp<int64_t>(frame + offsetMs * 48, 0, length);
}
// Only the control thread owns the binding. Audio callbacks can latch a stop
// independently of the lifetime of each renderer in the ten-round run.
class OutputGuard
{
    uint64_t bound = 0;
    std::atomic<bool> blocked{true};

  public:
    bool confirm(uint64_t device)
    {
        bound = device;
        blocked = device == 0;
        return !blocked;
    }
    void interrupt()
    {
        blocked = true;
    }
    bool paused() const
    {
        return blocked;
    }
    bool accepts(uint64_t device)
    {
        if (!device || device != bound)
            interrupt();
        return !paused();
    }
};
struct Watch
{
    int64_t frame, since;
    bool progress(int64_t next, int64_t now)
    {
        if (next < frame)
            return false;
        if (next > frame)
        {
            frame = next;
            since = now;
        }
        return now - since < 1000000000;
    }
};
struct Window
{
    std::multiset<int64_t> pending;
    int64_t watermark = -1, last = -1;
    int count = 0, late = 0;
    bool overflow = false, done = false;
    bool push(int64_t frame)
    {
        if (done || overflow || frame > length)
            return false;
        if (frame <= watermark)
        {
            ++late;
            return false;
        }
        if (pending.size() >= 256)
        {
            pending.clear();
            overflow = true;
            return false;
        }
        pending.insert(frame);
        return true;
    }
    bool advance(int64_t frame)
    {
        if (done || overflow)
            return false;
        watermark = std::max(watermark, frame - margin);
        while (!pending.empty() && *pending.begin() <= watermark)
        {
            last = *pending.begin();
            ++count;
            pending.erase(pending.begin());
        }
        done = watermark >= length;
        return done;
    }
};
struct Point
{
    double x, y;
    bool valid() const
    {
        return x >= 0 && x <= 1 && y >= 0 && y <= 1;
    }
};
struct View
{
    double x, y, w, h;
    View(double width, double height, double l = 0, double t = 0, double r = 0, double b = 0)
    {
        w = std::min(width - l - r, (height - t - b) * 16 / 9);
        h = w * 9 / 16;
        x = l + (width - l - r - w) / 2;
        y = t + (height - t - b - h) / 2;
    }
    Point map(double px, double py) const
    {
        return {(px - x) / w, (py - y) / h};
    }
};
struct Touch
{
    std::map<int, std::deque<Point>> fingers;
    int cancelled = 0;
    bool down(int id, Point p)
    {
        return p.valid() && fingers.emplace(id, std::deque<Point>{p}).second;
    }
    void move(int id, Point p)
    {
        auto it = fingers.find(id);
        if (it == fingers.end())
            return;
        if (!p.valid())
        {
            fingers.erase(it);
            ++cancelled;
            return;
        }
        auto &trail = it->second;
        if (trail.size() == 16)
            trail.pop_front();
        trail.push_back(p);
    }
    void clear()
    {
        cancelled += fingers.size();
        fingers.clear();
    }
};
} // namespace pfh
