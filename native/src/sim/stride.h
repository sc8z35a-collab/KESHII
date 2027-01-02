// How a human walks: two feet that stand still where they stand, legs that reach them, a trunk carried over them, arms that swing against the legs.
#pragma once
#include <functional>
#include <vector>

#include "core/math.h"

namespace stride {
enum Bone_ { PELVIS, SPINE1, SPINE2, SPINE3, CLAV_L, ARM_L, FORE_L, HAND_L, CLAV_R = 23, ARM_R, FORE_R, HAND_R, NECK = 42, HEAD, THIGH_L, CALF_L, FOOT_L, BALL_L, THIGH_R, CALF_R, FOOT_R, BALL_R, BONES };
struct Foot {
    vec3 at, from;                 // under the ankle, on the ground
    float yaw = 0, yaw0 = 0;
    bool air = false;
};
struct Walk {                      // saved with the stage
    vec3 p;                        // on the ground, under the trunk
    float yaw = 0, v = 0, turn = 0;
    float ph = 0;                  // where in the double step: 0 the left heel comes down, half: the right one
    Foot foot[2];                  // left, right
    float hip = 0;                 // how high the trunk is carried, against standing upright
    vec3 look{0, 0, 1};            // where the eyes go, in the world
    float seen = 0;                // how much the head follows them
    float sway = 0, breath = 0;
    uint8_t busy = 0;              // arms: 0 swing 1 a telephone in the right hand 2 a bag on the left arm 3 both behind the back
    int landed = -1;               // the foot that has come down in this step
};
struct Frame { const std::vector<vec3>& head; };      // of the bones, at rest
using Ground = std::function<float(vec3)>;
void put(Walk& w, vec3 p, float yaw, float tall, const Ground& ground);
// want: metres per second; to: the direction it wants to go.
// by: somebody else moves it (the inspector's own body goes where his eyes go): the velocity it really has.
void step(Walk& w, float want, float to, float tall, float dt, const Ground& ground, const vec3* by = nullptr);
// Where every bone carries what hangs on it.
void pose(const Walk& w, const std::vector<vec3>& rest, float tall, std::vector<mat4>& out);
}  // namespace stride
