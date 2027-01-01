#pragma once
#include "runtime.h"
namespace pfh::tap
{
inline const hrk::Pcm &silence(int64_t duration)
{
    static std::map<int64_t, hrk::Pcm> buffers;
    auto &pcm = buffers[duration];
    if (pcm.samples.empty())
        pcm.samples.resize(duration * 96000 / hrk::second);
    return pcm;
}
class HostRound : public Round
{
    bool launch()
    {
        return state() == hrk::SessionState::Playing || start(0);
    }

  public:
    explicit HostRound(const Chart &c, hrk::TimingSettings settings = {}) : Round(c, silence(c.end), settings)
    {
    }
    bool push(Down e)
    {
        return launch() && submit(e);
    }
    bool advance(int64_t t)
    {
        return launch() && update(t, t, t);
    }
    void pause(int64_t t)
    {
        push({t, 0, 0, true});
    }
};
inline void corrupt(hrk::Replay &tape, int i)
{
    switch (i)
    {
    case 0:
        ++tape.header.chartHash;
        break;
    case 1:
        ++tape.header.kernelVersion;
        break;
    case 2:
        ++tape.header.gameId;
        break;
    case 3:
        ++tape.header.formatVersion;
        break;
    case 4:
        ++tape.header.ruleVersion;
        break;
    }
}
} // namespace pfh::tap
