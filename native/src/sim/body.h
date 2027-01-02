// Geometry of one eraser: the C++ side of shaders/eraser.glsl, plus the arms.
#pragma once
#include "render/gpu_types.h"

namespace body {
constexpr float HX = 15, HY = 35, HZ = 8;      // half size, mm
constexpr float UPPER = 13.0f, FORE = 12.5f;   // arm segments, mm
constexpr float SHOULDER_Y = 45.5f;

// What an arm is asked to do, in posed body space (mm).
struct HandPose {
    vec3 wrist{19, 21, 2};
    vec3 fwd{0, -1, 0.1f};    // toward the fingertips
    vec3 back{1, 0, 0};       // out of the back of the hand
    float curl[5] = {0.3f, 0.35f, 0.4f, 0.45f, 0.25f};
    float spread = 0.15f;
    vec3 elbow{1, -0.7f, -0.35f};  // direction the elbow points to
    HandPose mirrored() const {
        HandPose h = *this;
        h.wrist.x = -h.wrist.x, h.fwd.x = -h.fwd.x, h.back.x = -h.back.x, h.elbow.x = -h.elbow.x;
        return h;
    }
};
HandPose mix(const HandPose& a, const HandPose& b, float t);

vec3 mould(const EraserGpu& e, vec3 p);
vec3 pose(const EraserGpu& e, vec3 p);
inline vec3 toWorld(const EraserGpu& e, vec3 q) { return (e.r0 * q.x + e.r1 * q.y + e.r2 * q.z) * 0.001f + vec3{e.tx, e.ty, e.tz}; }
inline vec3 dirWorld(const EraserGpu& e, vec3 d) { return e.r0 * d.x + e.r1 * d.y + e.r2 * d.z; }
inline vec3 dirLocal(const EraserGpu& e, vec3 d) { return {dot(e.r0, d), dot(e.r1, d), dot(e.r2, d)}; }
inline vec3 toLocal(const EraserGpu& e, vec3 w) { return dirLocal(e, w - vec3{e.tx, e.ty, e.tz}) * 1000.f; }
inline vec3 restToWorld(const EraserGpu& e, vec3 p) { return toWorld(e, pose(e, mould(e, p))); }

// side +1: the arm at x>0. Fills the joint positions and the hand frame.
void solveArm(const EraserGpu& e, float side, const HandPose& h, ArmGpu& out);
// Fingertip centre of a solved arm, world space.
inline vec3 palmCentre(const ArmGpu& a) { return a.w + a.hy * (0.0028f * a.r); }
}  // namespace body
