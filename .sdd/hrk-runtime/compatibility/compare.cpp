#include "baseline.h"
#include "host_round.h"
#include <iostream>
#include <random>
using namespace pfh::tap;
// Same physical gestures and pauses against the pre-refactor PFH and HRK adapters.
int main()
{
    const auto c = compile(practice());
    const auto prior = before::compile(before::practice());
    std::mt19937 rand(20270101);
    int runs = 0, count = 0, pauses = 0;
    for (int bias : {-150, -42, 0, 20, 150})
        for (int seed = 0; seed < 24; seed++)
        {
            before::Round ref(prior);
            Round now(c, silence(c.end), {bias, 0});
            int64_t anchor = hrk::second;
            if (!now.start(anchor))
                return 1;
            for (size_t i = 0; i < c.notes.size();)
            {
                auto base = c.notes[i].t;
                int64_t error = seed == 0 ? 0 : int(rand() % 241) - 120;
                int64_t t = base + error * ms, raw = t + bias * ms;
                bool pause = rand() % 3 == 0;
                do
                {
                    auto n = c.notes[i++];
                    auto x = n.x + int(rand() % 153) - 76;
                    if (!ref.push({t, x, c.y(t), false, n.id}))
                        return 2;
                    if (!now.submit({anchor + raw, x, c.y(t), false, n.id}))
                        return 3;
                    if (!pause)
                    {
                        const bool oldUp = ref.push({t + ms, x, c.y(t), false, n.id, before::Up});
                        const bool newUp = now.submit({anchor + raw + ms, x, c.y(t), false, n.id, Up});
                        if (oldUp != newUp)
                            return 9;
                    }
                } while (i < c.notes.size() && c.notes[i].t == base);
                const auto frame = raw + 3 * ms;
                ref.advance(frame - std::max(0, bias) * ms);
                now.update(frame, anchor + frame, anchor + frame);
                if (pause)
                {
                    ref.pause(frame - bias * ms);
                    anchor += hrk::second;
                    if (!now.suspend() || !now.start(anchor + frame))
                        return 4;
                    ++pauses;
                }
            }
            if (!ref.advance(c.end + slack) ||
                !now.update(c.end + 200 * ms, anchor + c.end + 200 * ms, anchor + c.end + 200 * ms))
                return 5;
            if (ref.results.size() != now.results.size())
                return 6;
            for (size_t i = 0; i < ref.results.size(); ++i)
            {
                auto a = ref.results[i];
                auto b = now.results[i];
                if (a.id != b.id || a.error != b.error || a.grade != b.grade || a.combo != b.combo ||
                    a.points != b.points)
                {
                    std::cout << bias << " " << seed << " " << i << " " << a.grade << " " << b.grade << std::endl;
                    return 7;
                }
                ++count;
            }
            Round copy(c, silence(c.end));
            if (!copy.load(now.tape()) || !copy.start(0) || !copy.update(c.end + slack, c.end + slack, c.end + slack) ||
                copy.results != now.results)
                return 8;
            ++runs;
        }
    std::cout << "Runs " << runs << " compared " << count << " pauses " << pauses << std::endl;
    return runs == 120 && count == 8160 && pauses == 2374 ? 0 : 10;
}
