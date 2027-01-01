#include "host_round.h"
#include "orbit.h"
#include <iostream>
using namespace pfh::tap;
#define CHECK(x)                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(x))                                                                                                      \
        {                                                                                                              \
            std::cerr << __LINE__ << " failed " << #x;                                                                 \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (false)
template <class F> void rejects(F f)
{
    try
    {
        f();
    }
    catch (const std::invalid_argument &e)
    {
        CHECK(std::string(e.what()).find("Orbit/") == 0);
        return;
    }
    CHECK(false);
}
void chartTest()
{
    auto wav = music();
    CHECK(duration(wav) == 78000 * ms);
    for (int second = 0; second < 78; ++second)
    {
        auto a = wav.begin() + 22 + second * 96000;
        CHECK(*std::max_element(a, a + 96000) > 500);
    }
    for (int i : {0, 2, 10, 11, 12, 14, 16, 17, 18, 20})
    {
        wav[i] ^= 1;
        rejects([&] { duration(wav); });
        wav[i] ^= 1;
    }
    wav.pop_back();
    rejects([&] { duration(wav); });
    rejects([] { wave(181 * 48000); });
    CHECK(duration(wave(180 * 48000)) == 180 * hrk::second);
    rejects([] { wave(180 * 48000 + 1); });
    rejects([] { duration({}); });
    auto edge = orbit(false);
    edge.notes.clear();
    rejects([&] { compileSong(edge, 78000 * ms); });
    edge.notes = {{1, 4, 0, 1, Hold, 163.76}};
    CHECK(compileSong(edge, 78000 * ms).notes.back().tail == 77880 * ms);
    rejects([&] { compileSong(edge, 78000 * ms - hrk::second / 48000); });
    edge.notes[0].kind = Tap;
    edge.notes[0].tail = 0;
    edge.notes[0].beat = 163.76;
    CHECK(compileSong(edge, 78000 * ms).notes.back().t == 77880 * ms);
    rejects([&] { compileSong(edge, 78000 * ms - hrk::second / 48000); });
    for (int i = 0; i < 15; ++i)
    {
        auto s = orbit(false);
        auto &n = s.notes.front();
        switch (i)
        {
        case 0:
            s.version++;
            break;
        case 1:
            s.audio++;
            break;
        case 2:
            s.tempo[1].bpm = 0;
            break;
        case 3:
            s.tempo[1].beat = 0;
            break;
        case 4:
            n.id = s.notes.back().id;
            break;
        case 5:
            n.line = 3;
            break;
        case 6:
            n.x = NAN;
            break;
        case 7:
            n.side = 0;
            break;
        case 8:
            n.tail = 10;
            break;
        case 9:
            n.kind = Hold;
            n.tail = n.beat + .24;
            break;
        case 10:
            n.kind = Hold;
            n.tail = 164;
            break;
        case 11:
            s.offset = -3000;
            break;
        case 12:
            s.lines[0][1].angle = NAN;
            break;
        case 13:
            s.lines[1][1].beat = 0;
            break;
        case 14:
            n.beat = 164;
            break;
        }
        rejects([&] { compileSong(s, 78000 * ms); });
    }
    auto c = compileSong(orbit(false), 78000 * ms);
    CHECK(c.clicks[68] == 34000 * ms && c.clicks[69] == 34400 * ms && c.clicks[109] == 50500 * ms);
    for (int l : {1, 2})
    {
        auto a = c.pose(l, 0), b = c.pose(l, 4000 * ms), mid = c.pose(l, 2000 * ms);
        CHECK(a.angle != b.angle && std::abs(mid.angle - (a.angle + b.angle) / 2) < 1e-9);
        CHECK(c.pose(l, -1).angle == a.angle);
    }
}
void judgeTest()
{
    Chart c = compile(practice());
    const int64_t t = 2000 * ms;
    auto run = [&](Kind kind, std::vector<Down> events) {
        c.notes = {{1, t, 480, 1, kind, kind == Hold ? t + 500 * ms : 0}};
        HostRound r(c);
        for (auto e : events)
            CHECK(r.push(e));
        CHECK(r.advance(endNs + slack) && r.results.size() == 1);
        return r.results.front().grade;
    };
    auto y = c.y(t);
    Down down{t, 480, y};
    CHECK(run(Drag, {{t - 300 * ms, 480, y}}) == 'P');
    CHECK(run(Drag, {{t + 120 * ms, 480, y}}) == 'G');
    CHECK(run(Drag, {{t + 120 * ms + 1, 480, y}}) == 'M');
    CHECK(run(Drag, {{t - ms, 300, y}, {t + 61 * ms, 480, y, false, 0, Move}}) == 'G');
    CHECK(run(Drag, {{t - ms, 480, y}, {t - 1, 480, y, false, 0, Up}}) == 'M');
    CHECK(run(Flick, {{t - ms, 436, y}, {t, 480, y, false, 0, Move}}) == 'M');
    CHECK(run(Flick, {{t - ms, 400, y}, {t, 480, y, false, 1, Move}}) == 'M');
    CHECK(run(Hold, {down, {t + ms, 480, y, false, 1, Press}, {t + 2 * ms, 480, y, false, 0, Up}}) == 'M');
    CHECK(run(Flick, {down}) == 'M');
    for (int d : {-1, 0, 1})
    {
        CHECK(run(Flick, {{t - 50 * ms - d, 435, y}, {t, 480, y, false, 0, Move}}) == (d > 0 ? 'M' : 'P'));
        CHECK(run(Flick, {{t - ms, 435. - d * .01, y}, {t, 480, y, false, 0, Move}}) == (d < 0 ? 'M' : 'P'));
        CHECK(run(Hold, {down, {t + 420 * ms + d, 480, y, false, 0, Up}}) == (d < 0 ? 'M' : 'P'));
        CHECK(run(Hold, {down, {t + ms, 700, y, false, 0, Move}, {t + 81 * ms + d, 480, y, false, 0, Move}}) ==
              (d > 0 ? 'M' : 'P'));
    }
    CHECK(run(Hold, {down, {t + ms, 0, 0, true}}) == 'M');
    CHECK(run(Hold, {down, {t + ms, 0, 0, false, 0, Cancel}}) == 'M');
    CHECK(run(Hold, {down, {t + ms, 0, 0, false, 1, Up}}) == 'P');
    CHECK(run(Hold, {{t + 80 * ms, 480, y}}) == 'G');
    for (int d : {-1, 0, 1})
    {
        c.notes = {{1, t, 480, 1, Flick}, {2, t + 50 * ms, 525, 1, Flick}};
        HostRound r(c);
        r.push({t - ms, 435, y});
        r.push({t, 480, y, false, 0, Move});
        r.push({t + 50 * ms + d, 480, y, false, 0, Move});
        r.push({t + 50 * ms + d, 525, y, false, 0, Move});
        CHECK(r.advance(endNs + slack) && r.p == (d < 0 ? 1 : 2));
    }
}
void movingTest()
{
    auto s = orbit(false);
    s.lines[0] = {{0, 400, 450, 0}, {4, 800, 450, 0}, {5, 1100, 450, 1}};
    s.lines[1] = {{0, 1200, 450, 0}, {4, 800, 450, 0}, {5, 500, 450, -1}};
    s.notes = {{9, 4, 0, 1, Tap}, {1, 4, 0, 2, Tap}};
    auto c = compileSong(s, 78000 * ms);
    HostRound crossing(c);
    CHECK(crossing.push({2000 * ms, 800, 450}));
    CHECK(crossing.advance(c.end + slack) && crossing.p == 1 && crossing.results[0].id == 1);
    s.notes = {{1, 4, 100, 1, Hold, 5}};
    c = compileSong(s, 78000 * ms);
    auto pos = c.target(c.notes[0], 2500 * ms);
    CHECK(std::abs(pos.x - 1100 - 100 * std::cos(1.)) < 1e-6);
    CHECK(std::abs(pos.y - 450 - 100 * std::sin(1.)) < 1e-6);
    HostRound still(c);
    CHECK(still.push({2000 * ms, 900, 450}));
    CHECK(still.advance(c.end + slack) && still.miss == 1);
    HostRound moving(c);
    moving.autoplay();
    CHECK(moving.advance(c.end + slack) && moving.p == 1);
    s.notes = {{1, 4, 0, 1, Flick}, {2, 4.04, 0, 1, Flick}};
    c = compileSong(s, 78000 * ms);
    for (bool lift : {true, false})
    {
        HostRound r(c);
        CHECK(r.push({1990 * ms, 750, 450}));
        CHECK(r.push({2000 * ms, 800, 450, false, 0, Move}));
        if (lift)
        {
            CHECK(r.push({2001 * ms, 800, 450, false, 0, Up}));
            CHECK(r.push({2002 * ms, 800, 450}));
        }
        CHECK(r.push({2020 * ms, 850, 450, false, 0, Move}));
        CHECK(r.advance(c.end + slack) && r.p == (lift ? 2 : 1));
    }
}
void replayTest()
{
    auto c = compileSong(orbit(false), 78000 * ms), hard = compileSong(orbit(true), 78000 * ms);
    CHECK(c.notes.size() == 90 && hard.notes.size() == 198);
    CHECK(c.clicks == hard.clicks && c.end == hard.end && c.hash != hard.hash);
    for (auto chart : {&c, &hard})
    {
        std::set<Kind> kinds;
        int64_t freeAt[3]{};
        for (auto n : chart->notes)
        {
            kinds.insert(n.kind);
            CHECK(n.t >= freeAt[n.line]);
            freeAt[n.line] = std::max(n.t, n.tail) + 150 * ms;
            auto p = chart->target(n, n.t);
            CHECK(p.x > 80 && p.x < 1520 && p.y > 100 && p.y < 800);
        }
        CHECK(kinds.size() == 4);
        HostRound r(*chart);
        r.autoplay();
        CHECK(!r.advance(chart->end + slack - 1));
        CHECK(r.advance(chart->end + slack));
        std::cout << r.p << "/" << chart->notes.size() << std::endl;
        CHECK(r.score() == 1000000 && !r.advance(chart->end + slack));
        HostRound other(chart == &c ? hard : c);
        CHECK(!other.load(r.tape()));
        for (int i = 0; i < 5; ++i)
        {
            auto wrong = r.tape();
            corrupt(wrong, i);
            HostRound bad(*chart);
            CHECK(!bad.load(wrong));
        }
        std::vector<Down> events;
        for (auto e : r.tape().events)
            events.push_back(decode(e));
        auto h = *std::find_if(chart->notes.begin(), chart->notes.end(), [](Note n) { return n.kind == Hold; });
        events.push_back({h.t + ms, 0, 0, true});
        // Delay the whole first gesture, then apply the input offset once during recording.
        for (auto &e : events)
        {
            const auto raw = e.t + 20 * ms + (e.finger == 1 ? 20 * ms : 0);
            e.t = raw;
        }
        std::stable_sort(events.begin(), events.end(), [](auto a, auto b) { return a.t < b.t; });
        HostRound baseline(*chart, {20, 0});
        for (auto e : events)
        {
            CHECK(baseline.push(e));
            CHECK(!baseline.advance(e.t));
        }
        CHECK(baseline.advance(chart->end + slack + 20 * ms) && baseline.miss == 1);
        CHECK(baseline.lateHits == 1 && baseline.late == 0);
        auto first = std::find_if(baseline.results.begin(), baseline.results.end(), [](auto r) { return r.id == 1; });
        CHECK(first != baseline.results.end() && first->error == 20 * ms);
        for (int hz : {30, 60, 120})
        {
            HostRound copy(*chart);
            CHECK(copy.load(baseline.tape()));
            for (int64_t t = 0; t < chart->end; t += 1000000000 / hz)
                if (std::rand() % 3)
                    copy.advance(t);
            CHECK(copy.advance(chart->end + slack) && copy.results == baseline.results);
        }
    }
}
int main(int argc, char **argv)
{
    CHECK(argc == 2);
    std::string mode = argv[1];
    if (mode == "chart")
        chartTest();
    else if (mode == "judge")
    {
        judgeTest();
        movingTest();
    }
    else
    {
        CHECK(mode == "replay");
        replayTest();
    }
}
