#pragma once
#include "kernel/timeline/timeline.h"
#include <stdexcept>

namespace pfh {
inline double probeTimeline() {
    const hrk::TimingMap map({{0, 120}, {4, 60}});
    const auto time = map.beatToTime(5);
    if (map.timeToBeat(time) != 5) {
        throw std::runtime_error("HRK timeline round trip failed");
    }
    return static_cast<double>(time) / hrk::ms;
}
}
