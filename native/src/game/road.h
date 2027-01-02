// The traffic lights of the crossing, and who has to stop where. The pictures of the lamps blink after the same numbers (tools/world/town.py).
#pragma once
#include <cmath>

#include "core/math.h"

namespace road {
constexpr float ROUND = 50, GREEN = 22, AMBER = 3;       // seconds; the crossing street has the other half
constexpr float LEVEL = -3.845f;                        // the height of the road
enum Lamp { GO, CLEAR, STOP };
// street 0 runs from east to west, 1 from north to south; left: seconds until it changes.
inline Lamp lamp(float clock, int street, float* left = nullptr) {
    const float t = std::fmod(clock + (street ? ROUND / 2 : 0), ROUND);
    if (left) *left = t < GREEN ? GREEN - t : t < GREEN + AMBER ? GREEN + AMBER - t : ROUND - t;
    return t < GREEN ? GO : t < GREEN + AMBER ? CLEAR : STOP;
}
// Lines across a lane: middle, the way the traffic there goes, half the width, whose lamp (-1: none, a crossing for people without one).
struct Line { vec3 at, way; float half; int street; };
constexpr Line LINES[] = {
    {{-49.7f, 0, -12.6f}, {-1, 0, 0}, 1.6f, 0}, {{-66.3f, 0, -15.4f}, {1, 0, 0}, 1.6f, 0},
    {{-59.6f, 0, -7.4f}, {0, 0, -1}, 2.2f, 1}, {{-56.4f, 0, -20.6f}, {0, 0, 1}, 2.2f, 1},
    {{-4.4f, 0, -12.6f}, {-1, 0, 0}, 1.6f, -1}, {{-8.4f, 0, -15.4f}, {1, 0, 0}, 1.6f, -1},
};
}  // namespace road
