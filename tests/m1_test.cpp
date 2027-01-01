#include "diagnostic.h"
#include <cstdlib>
#include <iostream>
#define CHECK(x)                                                                                                       \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(x))                                                                                                      \
        {                                                                                                              \
            std::cerr << #x << " line " << __LINE__;                                                                   \
            return 1;                                                                                                  \
        }                                                                                                              \
    } while (0)
using namespace pfh;
int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    if (std::string(argv[1]) == "route")
    {
        OutputGuard guard;
        CHECK(!guard.accepts(31));
        CHECK(guard.confirm(31) && guard.accepts(31));
        CHECK(!guard.accepts(2) && !guard.accepts(31));
        CHECK(guard.confirm(2) && guard.accepts(2));
        guard.interrupt();
        CHECK(!guard.accepts(2));
        CHECK(guard.confirm(31) && !guard.accepts((1LL << 32) | 31));
        CHECK(!guard.confirm(0) && !guard.accepts(31));
        CHECK(guard.confirm(31) && !guard.accepts(0));
        return 0;
    }
    if (std::string(argv[1]) == "audio")
    {
        CHECK(sample(0) == 0 && sample(4800) == 0 && sample(4801) != 0 && sample(5280) == 0);
        CHECK(position(0, 4800) == 0 && position(4800, 9600) == 9600);
        CHECK(eventFrame(24960, 1000000000, 1000000000, 20) == 24000);
        CHECK(eventFrame(24960, 1000000000, 990000000, 0) == 24480);
        CHECK(displayFrame(0, -5) == 0 && displayFrame(length, 5) == length);
        Window q;
        CHECK(q.push(length) && q.push(length - 100));
        q.advance(length + 1919);
        CHECK(q.count == 1 && q.last == length - 100 && !q.done);
        CHECK(!q.push(length - 100) && q.late == 1);
        CHECK(q.advance(length + 1920) && q.last == length && q.count == 2);
        CHECK(!q.advance(length + 2000) && !q.push(length));
        Watch watch{0, 0};
        CHECK(watch.progress(100, 900000000) && !watch.progress(100, 1900000000));
        return 0;
    }
    CHECK(View(2400, 1080).x == 240 && View(2048, 1536).y == 192);
    View safe(1970, 1120, 20, 10, 30, 30);
    CHECK(safe.x == 20 && safe.y == 10 && safe.w == 1920 && safe.h == 1080);
    CHECK(View(3036, 1523).map(1518, 761.5).x == 0.5);
    for (View v :
         {View(2400, 1080), View(1920, 1080), View(2048, 1536), View(1970, 1120, 20, 10, 30, 30), View(3036, 1400)})
    {
        for (double u : {0., .5, 1.})
            for (double t : {0., .5, 1.})
            {
                auto p = v.map(v.x + u * v.w, v.y + t * v.h);
                CHECK(p.valid() && std::abs(p.x - u) * v.w <= 1 && std::abs(p.y - t) * v.h <= 1);
            }
        CHECK(!v.map(v.x - 1, v.y).valid());
    }
    Touch a;
    CHECK(!a.down(1, {-1, 0}));
    for (int i = 0; i < 4; i++)
        CHECK(a.down(i, {i / 4., 0}));
    a.move(0, {1, 1});
    a.move(3, {0, 0});
    CHECK(a.fingers.size() == 4 && a.fingers.at(0).back().x == 1 && a.fingers.at(3).back().x == 0);
    a.move(0, {2, 0});
    a.move(0, {.5, .5});
    CHECK(a.cancelled == 1 && !a.fingers.count(0));
    a.clear();
    CHECK(a.fingers.empty() && a.cancelled == 4);
    Window q;
    for (int i = 0; i < 256; i++)
        CHECK(q.push(i));
    CHECK(!q.push(256) && q.overflow && q.pending() == 0);
    q = Window{};
    CHECK(q.push(0));
}
