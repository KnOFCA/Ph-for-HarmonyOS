#pragma once
#include "practice.h"
#include "kernel/calibration/offset.h"
#include "kernel/time/estimator.h"
#include "diagnostic.h"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>

namespace pfh::library
{
struct Settings
{
    int input = 0, visual = 0;
    hrk::TimingSettings timing() const
    {
        return {input, visual};
    }
    bool valid() const
    {
        return timing().valid();
    }
};
inline std::optional<int> suggest(const std::vector<hrk::TimeNs> &errors)
{
    if (errors.size() != hrk::OffsetConfig{}.samples)
        return {};
    return hrk::calibrate(errors).suggestion;
}
// Keep prefill negative. Never extrapolate a paused or stale timestamp.
inline int64_t renderTime(int64_t frame, int64_t stamp, int64_t now)
{
    const auto device = nsAt(frame);
    const auto lead = nsAt(prefill);
    if (stamp <= 0 || std::abs(now - stamp) > 100 * tap::ms)
        return device - lead;
    hrk::ClockEstimator clock(100 * tap::ms, 0);
    clock.reset(1, 0);
    clock.synchronize({stamp, device, 1});
    hrk::TimeNs song;
    if (now < stamp && clock.map(now, song) == hrk::Error::Ok)
        return song - lead;
    return clock.estimate(now, now).song - lead;
}
inline bool flashAt(int64_t t)
{
    return t >= 0 && t % (500 * tap::ms) < 80 * tap::ms;
}
struct Calibration
{
    bool preview = false;
    std::vector<hrk::TimeNs> errors;
    void tap(int64_t t)
    {
        if (!preview && errors.size() < hrk::OffsetConfig{}.samples)
            errors.push_back(static_cast<int64_t>(std::remainder(double(t), 500.0 * pfh::tap::ms)));
    }
    bool flash(int64_t t) const
    {
        return preview && flashAt(t);
    }
};
struct Record
{
    int song, difficulty;
    uint64_t hash, rules;
    std::string name() const
    {
        return "best-" + std::to_string(song) + "-" + std::to_string(difficulty) + "-" + std::to_string(hash) + "-" +
               std::to_string(rules);
    }
};
namespace fs = std::filesystem;
class Store
{
    fs::path root;
    std::optional<std::string> read(const std::string &key)
    {
        warning.clear();
        std::error_code ec;
        auto path = root / key;
        if (root.empty())
        {
            warning = "存储不可用";
            return {};
        }
        if (!fs::exists(path, ec) && !ec)
            return {};
        std::ifstream file(path, std::ios::binary);
        char buf[128];
        if (!file)
        {
            warning = "读取失败";
            return {};
        }
        file.read(buf, sizeof buf);
        if (file.bad())
        {
            warning = "读取失败";
            return {};
        }
        return std::string(buf, file.gcount());
    }
    bool write(const std::string &key, const std::string &value)
    {
        auto path = root / key;
        std::error_code ec;
        bool corrupt = warning == "坏档已保留";
        bool allowed = warning.empty() || corrupt;
        warning = "未保存";
        if (!allowed || root.empty())
            return false;
        if (corrupt)
        {
            auto copy = path.string() + ".bad";
            while (fs::exists(copy, ec) && !ec)
                copy += ".bad";
            if (ec || !fs::copy_file(path, copy, ec))
                return false;
        }
        auto tmp = path.string() + ".tmp";
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << value;
        out.close();
        if (!out)
            return false;
        fs::rename(tmp, path, ec);
        if (ec)
            return false;
        warning = corrupt ? "坏档已保留" : "";
        return true;
    }
    static std::string encode(int a, int b)
    {
        return "PFH1 " + std::to_string(a) + " " + std::to_string(b) + " end";
    }

  public:
    std::string warning;
    explicit Store(std::string dir) : root(dir)
    {
    }
    Settings settings()
    {
        Settings s;
        auto data = read("settings");
        if (!data)
            return {};
        if (data->size() > 5 && std::istringstream(data->substr(5)) >> s.input >> s.visual && s.valid() &&
            *data == encode(s.input, s.visual))
            return s;
        warning = "坏档已保留";
        return {};
    }
    bool save(Settings s)
    {
        settings();
        return s.valid() && write("settings", encode(s.input, s.visual));
    }
    std::optional<int> best(Record k)
    {
        auto data = read(k.name());
        if (!data)
            return {};
        int score;
        if (data->size() > 5 && std::istringstream(data->substr(5)) >> score && score >= 0 && score <= 1000000 &&
            *data == encode(score, 1000000 - score))
            return score;
        warning = "坏档已保留";
        return {};
    }
    bool finish(Record k, int mode, bool complete, int score)
    {
        if (!complete || mode != 20 || score < 0 || score > 1000000)
            return false;
        if (score <= best(k).value_or(-1))
            return false;
        return write(k.name(), encode(score, 1000000 - score));
    }
};
} // namespace pfh::library
