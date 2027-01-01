#include "host_round.h"
#include "practice.h"
#include <iostream>
using namespace pfh::tap;
#define CHECK(x)                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(x))                                                                                                      \
        {                                                                                                              \
            std::cerr << __LINE__ << " failed: " << #x;                                                                \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (false)
int main(int argc, char **argv)
{
    CHECK(argc == 2);
    std::string mode = argv[1];
    Chart c = compile(practice());
    auto first = c.notes.front();
    if (mode == "chart")
    {
        CHECK(first.t == 2000 * ms && c.notes.back().t == endNs - windowNs);
        CHECK(c.clicks[20] == 10000 * ms && c.clicks[21] == 10400 * ms && c.clicks[46] == 20500 * ms);
        CHECK(c.y(0) != c.y(10000 * ms));
        CHECK(c.notes.size() == 68);
        CHECK(c.cues.size() == 65 && c.cues[3] == 1500 * ms);
        for (auto n : c.notes)
            CHECK(std::count(c.cues.begin(), c.cues.end(), n.t) == 1);
        for (int i = 0; i < 8; i++)
        {
            auto s = practice();
            switch (i)
            {
            case 0:
                s.version++;
                break;
            case 1:
                s.notes[1].id = s.notes[0].id;
                break;
            case 2:
                s.tempo[1].bpm = 0;
                break;
            case 3:
                s.notes.back().beat = 65;
                break;
            case 4:
                s.notes[1].x = NAN;
                break;
            case 5:
                s.notes[0].line++;
                break;
            case 6:
                s.offset = -3000;
                break;
            case 7:
                s.audio++;
                break;
            }
            try
            {
                compile(s);
                CHECK(false);
            }
            catch (const std::exception &e)
            {
                CHECK(std::string(e.what()).find("Tap30/") == 0);
            }
        }
        CHECK(compile(practice()).hash == c.hash);
        return 0;
    }
    if (mode == "judge")
    {
        for (int sign : {-1, 1})
            for (int64_t edge : {60 * ms, 120 * ms})
                for (int d : {-1, 0, 1})
                {
                    HostRound r(c);
                    auto t = first.t + sign * (edge + d);
                    r.push({t, first.x + 72, c.y(t)});
                    r.advance(endNs + slack);
                    CHECK(r.p == (edge + d <= 60 * ms));
                    CHECK(r.g == (edge + d > 60 * ms && edge + d <= windowNs));
                    CHECK(r.miss + r.g + r.p == c.notes.size());
                }
        for (int dx : {71, 72, 73})
        {
            HostRound edge(c);
            edge.push({first.t, first.x + dx, c.y(first.t)});
            edge.advance(endNs + slack);
            CHECK(edge.p == (dx <= 72));
        }
        c.notes.resize(10);
        HostRound r(c);
        for (int i = 0; i < 10; i++)
        {
            auto n = c.notes[i];
            auto t = n.t + (i >= 6 ? 90 * ms : 0);
            r.push({t, n.x + (i == 9 ? 72.01 : 0), c.y(t)});
        }
        r.advance(endNs + slack);
        CHECK(r.score() == 810000 && r.best == 9 && r.combo == 0 && r.lateHits == 3 && !r.early);
        CHECK(r.timingText() == "0  \u665a 3");
        c.notes = {{9, first.t, 500}, {3, first.t, 500}, {1, first.t, 510}};
        HostRound closest(c);
        closest.push({first.t, 510, c.y(first.t)});
        closest.advance(endNs + slack);
        CHECK(closest.results.front().id == 1);
        HostRound tie(c);
        tie.push({first.t, 500, c.y(first.t)});
        tie.advance(endNs + slack);
        CHECK(tie.results.front().id == 3 && tie.p == 1);
        c.notes = {{2, first.t, 510}, {1, first.t + ms, 500}};
        HostRound timing(c);
        timing.push({first.t, 500, c.y(first.t)});
        timing.advance(endNs + slack);
        CHECK(timing.results.front().id == 2 && timing.miss == 1);
        return 0;
    }
    CHECK(mode == "replay");
    HostRound perfect(c);
    perfect.autoplay();
    CHECK(!perfect.advance(endNs + slack - 1));
    CHECK(perfect.advance(endNs + slack));
    CHECK(!perfect.advance(endNs + slack + 1));
    CHECK(perfect.score() == 1000000 && perfect.best == c.notes.size());
    HostRound r(c);
    r.push({first.t + ms, first.x, c.y(first.t)});
    r.push({first.t - ms, first.x, c.y(first.t)});
    r.advance(first.t + slack);
    CHECK(!r.push({first.t, 0, 0}) && r.late == 1);
    r.pause(first.t + slack);
    r.push({endNs, c.notes.back().x, c.y(endNs)});
    CHECK(r.advance(endNs + slack));
    CHECK(r.late == 1 && r.timingText() == "1  \u665a 1");
    CHECK(r.early == 1 && r.g == 1 && r.results.back().error == windowNs);
    CHECK(r.results.front().error == -ms && decode(r.tape().events[2]).interruption);
    for (int hz : {30, 60, 120})
    {
        HostRound replay(c);
        CHECK(replay.load(r.tape()));
        for (int64_t t = 0; t < endNs; t += 1000000000 / hz)
            if (std::rand() % 4)
                replay.advance(t);
        CHECK(replay.advance(endNs + slack));
        CHECK(replay.results == r.results);
    }
    for (int i = 0; i < 5; i++)
    {
        auto tape = r.tape();
        corrupt(tape, i);
        HostRound bad(c);
        CHECK(!bad.load(tape));
    }
    HostRound hands(c, {20, 0});
    for (auto n : c.notes)
    {
        auto t = n.t + (n.id % 2 ? 50 : -80) * ms;
        auto raw = t + 20 * ms;
        hands.push({raw, n.x, c.y(t)});
    }
    CHECK(hands.advance(endNs + slack + 20 * ms));
    CHECK(hands.p == 34 && hands.g == 34 && hands.score() == 850000 && hands.best == 68);
    for (int hz : {30, 60, 120})
    {
        HostRound copy(c);
        CHECK(copy.load(hands.tape()));
        for (int64_t t = 0; t < endNs; t += 1000000000 / hz)
            if (std::rand() % 3)
                copy.advance(t);
        CHECK(copy.advance(endNs + slack) && copy.results == hands.results);
    }
    HostRound flood(c);
    for (int i = 0; i < 257; i++)
        flood.push({0, 0, 0});
    CHECK(flood.failed && !flood.advance(endNs + slack));
}
