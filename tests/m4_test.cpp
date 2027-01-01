#include "host_round.h"
#include "library.h"
#include <filesystem>
#include <chrono>
#include <stdexcept>
using namespace pfh::library;
namespace fs = std::filesystem;
#define CHECK(x)                                                                                                       \
    if (!(x))                                                                                                          \
    throw std::runtime_error(#x)
int64_t display(Settings s, int64_t t, int64_t end)
{
    auto c = pfh::tap::compile(pfh::tap::practice());
    CHECK(c.end == end);
    pfh::tap::HostRound r(c, s.timing());
    r.advance(t);
    int64_t shown = -1;
    CHECK(r.render(t, [&](int64_t value) {
        shown = value;
        return true;
    }));
    return shown;
}
void offsets()
{
    using namespace pfh::tap;
    std::vector<int64_t> v(20, 20 * ms);
    std::fill_n(v.begin(), 4, -240 * ms);
    CHECK(suggest(v) == 20);
    v.push_back(20);
    CHECK(!suggest(v));
    v.resize(19);
    CHECK(!suggest(v));
    for (double x : {-150., 150., -20.5, 20.5, 150.1, -151.})
    {
        v.assign(20, std::llround(x * ms));
        CHECK(std::abs(x) > 150 ? !suggest(v) : suggest(v) == std::round(x));
    }
    for (int d : {30, 31})
    {
        v.assign(20, d * ms);
        std::fill_n(v.begin(), 12, -d * ms);
        CHECK(d == 30 ? suggest(v) == 0 : !suggest(v));
    }
    auto c = compile(practice());
    HostRound corrected(c, {20, 0});
    CHECK(corrected.push({520 * ms, 0, 0}));
    corrected.advance(560 * ms);
    CHECK(corrected.tape().events.at(0).songTime == 500 * ms);
    for (int visual : {-150, 150})
    {
        Settings s{150, visual};
        CHECK(display(s, 0, c.end) == std::max(0, visual) * ms);
        CHECK(display(s, c.end, c.end) == c.end + std::min(0, visual) * ms);
        HostRound r(c, s.timing());
        auto n = c.notes.front();
        auto raw = n.t + 150 * ms;
        r.advance(raw);
        CHECK(r.push({raw, n.x, c.y(n.t)}));
        r.pause(raw);
        CHECK(!r.advance(c.end + slack));
        CHECK(r.advance(c.end + slack + 150 * ms) && r.p == 1);
        HostRound replay(c);
        CHECK(replay.load(r.tape()) && replay.advance(c.end + slack) && replay.results == r.results);
    }
}
void syncTest()
{
    using pfh::tap::ms;
    CHECK(renderTime(4800, 1000 * ms, 1018 * ms) == 18 * ms);
    CHECK(renderTime(0, 1000 * ms, 1018 * ms) == -82 * ms);
    CHECK(renderTime(28800, 1000 * ms, 990 * ms) == 490 * ms);
    CHECK(renderTime(28800, 1000 * ms, 1500 * ms) == 500 * ms);
    Settings s{-42, 20};
    CHECK(display(s, renderTime(28800, 1000 * ms, 1018 * ms), 30000 * ms) == 538 * ms);
    CHECK(display(s, renderTime(4800, 0, 1234 * ms), 30000 * ms) == 20 * ms);
    CHECK(!flashAt(-ms) && flashAt(0) && !flashAt(80 * ms) && flashAt(500 * ms));
    Calibration preview{true}, input{false};
    for (int i = 0; i < 20; ++i)
    {
        preview.tap((i * 500 + 20) * ms);
        input.tap(((i + 1) * 500 - 42) * ms);
    }
    CHECK(preview.errors.empty() && preview.flash(500 * ms));
    CHECK(suggest(input.errors) == -42 && !input.flash(500 * ms));
}
void storage()
{
    auto dir = fs::current_path() /
               ("m4-fixture-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    Store a{dir.string()};
    Record k{1, 0, 34, 2};
    CHECK(!a.best(k) && !a.warning.size());
    CHECK(a.save({-150, 150}));
    CHECK(!a.save({151, 0}));
    Store b{dir.string()};
    auto s = b.settings();
    CHECK(s.input == -150 && s.visual == 150);
    CHECK(a.finish(k, 20, true, 0) && b.best(k) == 0);
    CHECK(a.finish(k, 20, true, 100) && b.best(k) == 100);
    for (int mode : {20, 21, 22})
        CHECK(!a.finish(k, mode, mode != 20, 200));
    CHECK(!a.finish(k, 20, true, 99) && !a.finish(k, 20, true, 100) && b.best(k) == 100);
    for (Record other : std::vector<Record>{{2, 0, 34, 2}, {1, 1, 34, 2}, {1, 0, 33, 2}, {1, 0, 34, 3}})
        CHECK(!a.best(other));
    auto path = dir / "settings";
    std::ofstream(path) << "10 20 junk";
    CHECK(b.settings().input == 0 && !b.warning.empty());
    CHECK(b.save({5, 6}));
    std::string line;
    std::getline(std::ifstream(dir / "settings.bad"), line);
    CHECK(line == "10 20 junk");
    auto tmp = dir / (k.name() + ".tmp");
    fs::create_directory(tmp);
    CHECK(!a.finish(k, 20, true, 300) && !a.warning.empty() && b.best(k) == 100);
    fs::remove(tmp);
    std::ofstream(dir / k.name()) << "1000001";
    CHECK(!b.best(k) && !b.warning.empty());
    CHECK(b.finish(k, 20, true, 10) && b.best(k) == 10);
    fs::remove_all(dir);
}
int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    if (std::string(argv[1]) == "offset")
        offsets();
    else if (std::string(argv[1]) == "sync")
        syncTest();
    else if (std::string(argv[1]) == "store")
        storage();
    else
        return 1;
}
