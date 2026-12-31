#include "timeline.h"

int main() {
    const hrk::TimingMap map({{0, 120}, {4, 60}});
    if (map.beatToTime(0) != 0 || map.beatToTime(3) != 1500 * hrk::ms) return 1;
    if (map.beatToTime(4) != 2000 * hrk::ms || map.timeToBeat(2000 * hrk::ms) != 4) return 2;
    return pfh::probeTimeline() == 3000 ? 0 : 3;
}
