// Where in the world the three stages stand, what is solid there, and how a man of flesh and bone gets about in it.
#pragma once
#include "game/stage.h"

// The middle of the table at home is the middle of the world; the bench and the basin stand far to the west and lower down.
const vec3 ORIGIN[3] = {{-90.0f, -2.835f, -41.2f}, {-90.232f, -5.675f, -40.58f}, {0, 0, 0}};
constexpr float HALL_Y = -3.695f, CELLAR_Y = -6.255f, STREET_Y = -3.845f;      // floors
const vec3 HALL_LO{-104, HALL_Y, -51}, HALL_HI{-76, 1.75f, -31}, GATE{-90.2f, HALL_Y + 1.2f, -31}, HOME_DOOR{-1.36f, 0.2f, -6.39f};

// Whose stage that place in the world belongs to. was: the one it was in, so that nobody flickers to and fro on the border.
int siteAt(vec3 world, int was = -1);
// Everything fixed that has been built there, in the coordinates of that stage.
std::vector<phys::Static> scenery(int site);

// The inspector: as wide as his shoulders, as tall as he is, and how high a step he takes without jumping.
namespace man { constexpr float R = 0.20f, TALL = 1.63f, EYES = 1.50f, STEP = 0.38f, LEAP = 3.05f; }      // LEAP: m/s, half a metre high

// The whole world as it stands in the way of somebody who walks.
class Earth {
  public:
    void build();
    bool there() const { return !w_.statics.empty(); }
    void door(int which, bool shut) { if (door_[which] >= 0) w_.statics[size_t(door_[which])].on = shut; }      // 0 the flat, 1 the works
    // A body at `foot`, whatever reaches from `low` to his crown in its way: where it stands when it has been pushed aside, never up or down.
    vec3 aside(vec3 foot, float low, float tall = man::TALL, bool* stuck = nullptr) const;      // stuck: there is no way out near by
    bool fits(vec3 foot, float tall = man::TALL) const;    // does he stand there without being in anything, and on something?
    float floor(vec3 foot, float up, float down) const;    // the highest thing under his soles, no higher than `up` above them; -1e9: none
    struct Stand { vec3 foot; float vy = 0; bool air = false; };
    void go(Stand& s, vec3 v, float dt) const;             // one picture of walking, climbing, leaping, falling
    float below(vec3 p, float far, bool any = false) const;                  // height of the ground under it (any: of whatever is under it); -1e9: none
    float room(vec3 p, float far) const;                   // how far to the nearest thing
    float ray(vec3 o, vec3 d, float far, vec3* n = nullptr) const { return w_.cast(o, d, far, [](int) { return true; }, n); }
  private:
    phys::World w_;
    int door_[2] = {-1, -1};
};
