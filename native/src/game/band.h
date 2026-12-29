// Those who belong together, and those who work together for a moment.
#pragma once
#include <array>
#include <vector>

#include "core/math.h"

// A lasting group: how it holds together depends on what kind it is.
struct Crew {
    enum Kind : uint8_t { Herd, Family, Faith, Yankee, KINDS };
    enum Doing : uint8_t { Nothing, Trek, Rest, Meal, Night, Scold, Embrace, Sermon, Offering, Ecstasy, Parade, Shakedown, Oath, Elect, Council, Honour, Challenge, Expel, Recruit, Defend, DOINGS };
    int lead = -1;
    Kind kind = Herd;
    float born = 0, unity = 0.5f;       // unity: how well it sticks together, 0..1
    vec3 home; bool settled = false;    // the ground it holds in common
    // what it is doing right now
    Doing doing = Nothing;
    int beat = -1, subject = -1;        // -1: they are still gathering
    float t = 0, wait = 6;
    vec3 centre;
    std::vector<int> cast;              // who takes part, in the order of their rank
    std::array<uint8_t, 4> lately{};
};
// A few of them round somebody in need, each with his task.
struct Team {
    enum Task : uint8_t { Press, Cloth, Carry, Watch, Call, Shield, Distract, Back, Hand, Food, TASKS };       // as says::Order
    struct Hand_ { int id = -1; uint8_t task = 0; uint8_t state = 0; float t = 0; };                           // state: 0 told 1 has agreed 2 at it 3 done 4 refused
    int boss = -1, victim = -1;
    float t = 0, wait = 0, calm = 0;    // calm: for how long there has been no need any more
    float need = 0;                     // how bad it was when they began
    std::vector<Hand_> hands;
    bool over = false;
};
