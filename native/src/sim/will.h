// The will: what one of them wants to do next, how it makes up its mind, and what it learns from how it went.
//
// The world offers what is possible right now (with whom, where, how likely it is to work). Needs, feelings, character,
// what it thinks of the other one and past success decide how strongly each offer pulls. The pull has to build up before
// anything happens: a hot-head gives in at once, a patient one broods. Doing the same thing over and over wears off.
#pragma once
#include "sim/mind.h"

namespace will {
enum Deed : uint8_t {
    D_REST, D_LOOK, D_WANDER, D_GREET, D_CHAT, D_RUMOUR, D_INSULT, D_MOCK, D_SHOVE, D_FIGHT, D_BULLY, D_SKIN, D_ROB,
    D_FLEE, D_HIDE, D_HELP, D_COMFORT, D_SHARE, D_EAT, D_SEEK, D_HOARD, D_TOLL, D_CLAIM, D_HOLD, D_HIRE, D_BORROW,
    D_ESCAPE, D_PLOT, D_RALLY, D_LICK, D_GROOM, D_SCRUB, D_SLEEP, D_PLAY, D_HUM, D_SULK, D_GLARE, D_MOURN, D_SWAT, D_EATFLY,
    D_PICK, D_STAB, D_THREAT, D_WALL, D_BEG, D_STRIKE, D_BOLT, D_KNOCK,
    D_TRAP, D_NURSE, D_SHIELD, D_OFFER, D_DRAG, DEED_COUNT      // into the chute with it; tends a wound; stands before another; "take that one"; pulls it out of reach
};
const char* name(Deed d);

struct Offer {
    Deed deed = D_REST;
    int who = -1, thing = -1;      // another eraser; a toy, a tool, a room, a wall
    vec3 at;                       // where it has to be for that
    float reach = 0.03f;           // how near, metres
    float far = 0;                 // way to go, metres
    float value = 0;               // what is in it, 0..1
    float odds = 1;                // chance that it works, as an onlooker would judge it
    float risk = 0;                // what it could cost, 0..1
    float like = 0, fear = 0;      // what it thinks of the other one
};

class Will {
  public:
    std::array<float, DEED_COUNT> luck{};         // -1..1: how it went so far
    std::array<float, DEED_COUNT> tired{};        // 0..1: has had enough of it
    std::array<float, DEED_COUNT> urge{};         // building up
    mind::Mind::Nerve nerve = mind::Mind::Nerve::Run;     // how fear takes it at present
    float common = 0;                             // how much it sees them all as being in the same boat
    Offer now;
    bool busy = false;
    float t = 0;                                  // seconds since it began
    int step = 0;
    float clock = 0, stuck = 0, nap = 0;
    vec3 was;                                     // where it was when it last got anywhere
    int done = 0;                                 // what it has seen through, for the tests

    // How strongly an offer pulls at this moment, about 0..1.5.
    float pull(const mind::Mind& m, const Offer& o) const;
    // Weighs the offers; true: it has decided on something new (`now`).
    bool decide(const mind::Mind& m, const std::vector<Offer>& offers, float dt, Rng& rng);
    void begin(const Offer& o) { now = o, busy = true, t = 0, step = 0, stuck = 0, nap = 0; }
    // It is over. outcome -1 went wrong .. 1 worth it. Success and failure shape the character, a little every time.
    void finish(mind::Mind& m, float outcome);
    void drop() { busy = false, now = {}, step = 0; }
    void tick(float dt);
    void night();

    template <class A>
    void io(A& a) { a(luck)(tired); }
};
}  // namespace will
