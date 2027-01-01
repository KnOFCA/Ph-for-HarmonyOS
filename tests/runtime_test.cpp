#include "runtime.h"
#include <stdexcept>
#include <iostream>
using namespace pfh::tap;
#define CHECK(x)                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(x))                                                                                                      \
            throw std::runtime_error(#x);                                                                              \
    } while (false)
void pauseWindow(int offset, bool delivered)
{
    auto c = compile(practice());
    const auto t = 2000 * ms;
    c.notes = {{1, t, 480}, {2, t, 1120}, {3, t + 500 * ms, 480, 1, Hold, t + 1000 * ms}};
    hrk::Pcm pcm;
    pcm.samples.resize(30 * 96000);
    Round live(c, pcm, {offset, 0});
    const auto epoch = hrk::second;
    CHECK(live.start(epoch));
    const auto raw = t + offset * ms;
    auto tick = [&](int64_t song) { return live.update(song, epoch + song, epoch + song); };
    CHECK(!tick(raw - 10 * ms));
    CHECK(live.submit({epoch + raw, 480, c.y(t), false, 1}));
    CHECK(live.submit({epoch + raw, 1120, c.y(t), false, 2}));
    if (delivered)
        CHECK(!tick(raw + ms));
    CHECK(live.queued() == 2);
    CHECK(live.suspend());
    CHECK(live.p == 2 && live.tape().events.size() == 2 && live.queued() == 0);
    CHECK(live.state() == hrk::SessionState::Paused && !live.suspend());
    const auto resume = epoch + 4 * hrk::second;
    CHECK(live.start(resume));
    const auto anchor = resume - (raw + (delivered ? ms : -10 * ms));
    CHECK(!live.update(raw + 400 * ms, anchor + raw + 400 * ms, anchor + raw + 400 * ms));
    CHECK(live.submit({anchor + raw + 500 * ms, 480, c.y(t + 500 * ms), false, 3}));
    CHECK(!live.update(raw + 501 * ms, anchor + raw + 501 * ms, anchor + raw + 501 * ms));
    CHECK(live.suspend() && live.miss == 1);
    CHECK(live.start(resume + 2 * hrk::second));
    CHECK(live.update(c.end + 200 * ms, epoch + 40 * hrk::second, epoch + 40 * hrk::second));
    CHECK(live.p == 2 && live.miss == 1 && live.tape().events.size() == 3);
    Round copy(c, pcm);
    CHECK(copy.load(live.tape()) && copy.start(epoch));
    CHECK(copy.update(c.end + slack, epoch + c.end + slack, epoch + c.end + slack));
    CHECK(copy.results == live.results);
}
void completedHold(int offset, bool release)
{
    auto c = compile(practice());
    const auto t = 2000 * ms, tail = t + 500 * ms;
    c.notes = {{1, t, 480, 1, Hold, tail}};
    hrk::Pcm pcm;
    pcm.samples.resize(30 * 96000);
    Round live(c, pcm, {offset, 0});
    CHECK(live.start(0));
    CHECK(live.submit({t + offset * ms, 480, c.y(t)}));
    auto tick = [&](int64_t song) { return live.update(song, song, song); };
    CHECK(!tick(t + offset * ms + 210 * ms));
    if (release)
        CHECK(live.submit({tail + offset * ms - 80 * ms, 480, c.y(tail), false, 0, Up}));
    CHECK(!tick(tail + offset * ms + ms));
    CHECK(live.results.empty());
    CHECK(live.suspend());
    CHECK(live.p == 1 && live.miss == 0 && live.tape().events.size() == (release ? 2 : 1));
    Round copy(c, pcm);
    CHECK(copy.load(live.tape()) && copy.start(0));
    CHECK(copy.update(c.end + slack, c.end + slack, c.end + slack));
    CHECK(copy.results == live.results);
}
void anchorChange()
{
    auto c = compile(practice());
    hrk::Pcm pcm;
    pcm.samples.resize(30 * 96000);
    Round r(c, pcm);
    CHECK(r.start(0));
    auto n = c.notes.front();
    CHECK(!r.update(n.t - 10 * ms, n.t - 10 * ms, n.t - 10 * ms));
    CHECK(r.submit({n.t, n.x, c.y(n.t + ms)}));
    // The device block covering this event moves its mapped song time by 1 ms.
    CHECK(!r.update(n.t + ms, n.t, n.t + ms));
    CHECK(r.queued() == 1);
    CHECK(r.suspend());
    CHECK(r.p == 1 && r.results.at(0).error == ms && r.tape().events.at(0).songTime == n.t + ms);
    CHECK(r.start(n.t + 100 * ms));
    CHECK(r.update(c.end + slack, c.end + 500 * ms, c.end + 500 * ms));
    Round copy(c, pcm);
    CHECK(copy.load(r.tape()) && copy.start(0));
    CHECK(copy.update(c.end + slack, c.end + slack, c.end + slack));
    CHECK(copy.results == r.results);
}
void tailPause()
{
    auto c = compile(practice());
    hrk::Pcm pcm;
    pcm.samples.resize(30 * 96000);
    Round r(c, pcm, {-150, 20});
    const auto freeze = c.end - 150 * ms;
    CHECK(r.start(0));
    CHECK(!r.update(freeze, freeze, freeze));
    CHECK(r.submit({freeze, c.notes.back().x, c.y(c.end)}));
    CHECK(r.suspend() && r.g == 1 && r.state() == hrk::SessionState::Paused);
    CHECK(r.render(freeze, [&](int64_t t) { return t == freeze + 20 * ms; }));
    const auto resume = c.end + hrk::second;
    CHECK(r.start(resume));
    for (int i = 0; i < 290; i += 10)
    {
        auto host = resume + i * ms;
        CHECK(!r.update(freeze + std::max(0, i - 100) * ms, i < 100 ? 0 : host, host));
        CHECK(!r.failed);
    }
    CHECK(r.update(c.end + slack, resume + 290 * ms, resume + 290 * ms) && r.g == 1);
}
int main()
try
{
    anchorChange();
    tailPause();
    for (int offset : {0, -150, 150})
        for (bool delivered : {false, true})
        {
            pauseWindow(offset, delivered);
            completedHold(offset, delivered);
        }
    auto c = compile(practice());
    auto n = c.notes.front();
    hrk::Pcm pcm;
    pcm.samples.resize(30 * 96000);
    const auto epoch = 10 * hrk::second;
    Round r(c, pcm, {20, -10});
    CHECK(r.start(epoch));
    CHECK(r.submit({epoch + n.t + 20 * ms, n.x, c.y(n.t)}));
    CHECK(!r.update(n.t + 60 * ms, epoch + n.t + 60 * ms, epoch + n.t + 60 * ms));
    CHECK(r.p == 1 && r.results.front().error == 0 && r.committed() == n.t);
    CHECK(!r.render(epoch + n.t + 80 * ms, [](int64_t) { return false; }));
    int64_t shown = -1;
    CHECK(r.render(epoch + n.t + 60 * ms, [&](int64_t value) {
        shown = value;
        return true;
    }));
    CHECK(shown == n.t + 50 * ms && r.results.size() == 1);
    CHECK(!r.submit({epoch + n.t + 20 * ms, n.x, c.y(n.t)}) && r.late == 1);
    CHECK(r.suspend() && r.state() == hrk::SessionState::Paused);
    CHECK(!r.submit({epoch + n.t + 61 * ms, 0, 0}));
    auto resume = epoch + 5 * hrk::second;
    CHECK(r.start(resume));
    CHECK(!r.submit({resume - 1, 0, 0}));
    auto tail = resume + c.end - n.t;
    CHECK(!r.update(c.end + 60 * ms - 1, tail - 1, tail - 1));
    CHECK(r.update(c.end + 60 * ms, tail, tail));
    CHECK(!r.update(c.end + 61 * ms, tail + ms, tail + ms) && !r.failed);
    CHECK(r.tape().interruptions.size() == 1);
    Round copy(c, pcm, {150, 0});
    CHECK(copy.load(r.tape()) && copy.start(epoch));
    CHECK(copy.update(c.end + slack, epoch + c.end + slack, epoch + c.end + slack));
    CHECK(copy.results == r.results);
    auto hold = c;
    hold.notes = {{1, n.t, n.x, 1, Hold, n.t + 500 * ms}};
    Round live(hold, pcm);
    CHECK(live.start(epoch));
    CHECK(live.submit({epoch + n.t, n.x, hold.y(n.t)}));
    CHECK(!live.update(n.t + slack, epoch + n.t + slack, epoch + n.t + slack));
    CHECK(live.results.empty() && live.suspend() && live.miss == 1);
    CHECK(live.start(resume) && live.update(c.end + slack, tail, tail));
    CHECK(live.miss == 1 && live.tape().interruptions.size() == 1);
    Round replayHold(hold, pcm);
    CHECK(replayHold.load(live.tape()) && replayHold.start(epoch));
    CHECK(replayHold.update(c.end + slack, epoch + c.end + slack, epoch + c.end + slack));
    CHECK(replayHold.results == live.results);
    for (int offset : {-150, 0, 150})
    {
        Round window(c, pcm, {offset, 0});
        CHECK(window.start(epoch));
        const auto cutoff = c.end + slack + std::max(offset, 0) * ms;
        CHECK(window.submit({epoch + c.end + offset * ms, c.notes.back().x, c.y(c.end)}));
        CHECK(!window.update(cutoff - 1, epoch + cutoff - 1, epoch + cutoff - 1));
        CHECK(window.queued() == 1 && window.g == 0);
        CHECK(window.update(cutoff, epoch + cutoff, epoch + cutoff));
        CHECK(window.g == 1 && window.tape().events.at(0).songTime == c.end);
    }
    Round stall(c, pcm);
    CHECK(stall.start(epoch));
    CHECK(!stall.update(0, 0, epoch + 500 * ms) && stall.failed && stall.fault() == hrk::FaultCause::ClockStall);
    Round timeout(c, pcm);
    CHECK(timeout.start(epoch));
    CHECK(!timeout.update(c.end, epoch + c.end, epoch + c.end));
    CHECK(!timeout.update(c.end, epoch + c.end, epoch + c.end + 140 * ms));
    CHECK(timeout.failed && timeout.fault() == hrk::FaultCause::EofTimeout);
}
catch (const std::exception &e)
{
    std::cerr << e.what() << std::endl;
    return 1;
}
