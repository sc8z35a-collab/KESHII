// The glass house of the four levels: storeys, ladders, private rooms.
// Physics, climbing, drawing and the hand all ask here.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"

struct Ladder { float x; int from; };                       // flat against the back wall, from storey `from` to the next
struct TankPlan {
    static constexpr float PITCH = 0.088f, SLAB = 0.003f;   // floor to floor; thickness of a floor
    static constexpr float HOLE_W = 0.042f, HOLE_D = 0.030f;     // opening above a ladder, at the back
    static constexpr float LADDER_W = 0.027f, RUNG = 0.0125f;
    static constexpr float ROOM = 0.100f, GAP = 0.046f, LINTEL = 0.078f;     // private rooms: width, doorway, its height
    float w, d;
    int floors;
    std::vector<Ladder> ladders;
    bool rooms;
    float x0 = 0;                                           // where its middle stands; the ladders are given in the same measure
    float h() const { return PITCH * float(floors); }
    vec3 size() const { return {w, h(), d}; }
    float level(int storey) const { return PITCH * float(storey); }
    int storey(float y) const { return std::clamp(int(std::floor((y + 0.012f) / PITCH)), 0, floors - 1); }
    bool inside(vec3 p, float slack = 0.004f) const { return std::fabs(p.x - x0) < w / 2 + slack && std::fabs(p.z) < d / 2 + slack && p.y > -0.02f && p.y < h() + 0.02f; }
    // 0 none, 1 the left one, 2 the right one
    int room(vec3 p) const { return rooms && inside(p) && storey(p.y) == floors - 1 && std::fabs(p.x - x0) > w / 2 - ROOM ? (p.x < x0 ? 1 : 2) : 0; }
    vec3 roomAt(int k) const { return {x0 + (k == 1 ? -1.f : 1.f) * (w / 2 - ROOM / 2), level(floors - 1), -0.012f}; }
    // Just inside or just outside the doorway of a room.
    vec3 doorway(int k, bool in) const { return {x0 + (k == 1 ? -1.f : 1.f) * (w / 2 - ROOM + (in ? 0.030f : -0.030f)), level(floors - 1), d / 2 - GAP / 2}; }
    vec3 foot(const Ladder& l) const { return {l.x, level(l.from), -d / 2 + 0.0195f}; }
};
inline const TankPlan& tankPlan(int house) {
    static const TankPlan P[4] = {
        {0.30f, 0.150f, 2, {{-0.105f, 0}, {0.000f, 0}, {0.070f, 0}}, false},
        {0.38f, 0.150f, 2, {{-0.140f, 0}, {-0.010f, 0}, {0.105f, 0}}, false},
        {0.48f, 0.160f, 3, {{-0.190f, 0}, {-0.070f, 0}, {0.040f, 0}, {0.145f, 0}, {-0.130f, 1}, {0.000f, 1}, {0.120f, 1}}, false},
        {0.56f, 0.170f, 4, {{-0.210f, 0}, {-0.030f, 0}, {0.150f, 0}, {-0.150f, 1}, {0.030f, 1}, {0.210f, 1}, {-0.120f, 2}, {0.000f, 2}, {0.120f, 2}}, true}};
    return P[std::clamp(house, 0, 3)];
}
// The second house stands to the left of the first one and is always of the small kind.
inline TankPlan annexPlan(int level) {
    TankPlan p = tankPlan(0);
    p.x0 = -(tankPlan(level).w / 2 + p.w / 2 + 0.075f);
    for (Ladder& l : p.ladders) l.x += p.x0;
    return p;
}
