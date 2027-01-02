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
    // the crossing by the river, built like the one in the middle of the town
    {{108.3f, 0, -12.6f}, {-1, 0, 0}, 1.6f, 0}, {{91.7f, 0, -15.4f}, {1, 0, 0}, 1.6f, 0},
    {{98.4f, 0, -7.4f}, {0, 0, -1}, 2.2f, 1}, {{101.6f, 0, -20.6f}, {0, 0, 1}, 2.2f, 1},
    // where the streets of the town run into the road that goes round it
    {{-56.5f, 0, -94.2f}, {0, 0, 1}, 1.6f, -1}, {{-59.5f, 0, -90.0f}, {0, 0, -1}, 1.6f, -1}, {{-56.5f, 0, 62.0f}, {0, 0, 1}, 1.6f, -1}, {{-59.5f, 0, 66.2f}, {0, 0, -1}, 1.6f, -1},
    {{-134.0f, 0, -12.5f}, {-1, 0, 0}, 1.6f, -1}, {{-138.2f, 0, -15.5f}, {1, 0, 0}, 1.6f, -1},
};
// How far above LEVEL the road is there: it climbs to the bridge over the river (tools/world/outer.py).
inline float rise(float x, float z) {
    constexpr float X[][2] = {{104.6f, 0}, {118, 1.2f}, {124, 2.1f}, {132, 2.5f}, {140, 2.62f}, {148, 2.5f}, {156, 2.1f}, {162, 1.2f}, {176, 0}};
    if (x <= X[0][0] || x >= X[8][0] || z > -8 || z < -20) return 0;
    int i = 0;
    while (x > X[i + 1][0]) i++;
    const float t = (x - X[i][0]) / (X[i + 1][0] - X[i][0]);
    return X[i][1] + (X[i + 1][1] - X[i][1]) * t;
}
}  // namespace road
