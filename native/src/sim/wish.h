// What it lives for, and how it means to get there (REQUIREMENTS 528-534, 539, 540, 590).
//
// A wish comes out of what one of them has lived through: what somebody did to it or for it, whom it has lost, what it has seen or been told
// of. Most are small and are over in a day; some have none at all; a few have one big one that stays with them for good. A wish grows with
// everything that feeds it, wears out with every failure, is given up, or turns into another one.
// The plan is made backwards: what has to be so for that? what would make it so? and what does that need in turn? Three to five steps, no more,
// and only out of what the one who plans knows, or thinks it knows. Its steps are the very deeds they all have (will.h); a step that is due
// makes the matching deed more tempting, and that is all: hunger, pain and fear still have their say.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "sim/annals.h"

namespace will {
enum class Dream : uint8_t {
    None,
    Friend, Repay, Guard, Rescue, Find, Remember, Amends, Even,              // about somebody
    Respect, Lead, Place, Store, Strong, Healthy, Out, See, Box, Human, Have, Peace, Clean,
    Count
};
constexpr int DREAMS = int(Dream::Count);
const char* name(Dream d);

// What can be so, or not, for all it knows. He: the one the wish is about.
enum Fact : uint8_t {
    F_FOUND, F_MET, F_LIKED, F_CLOSE, F_CALM, F_SAID, F_FORGIVEN, F_REPAID, F_WELL, F_EVEN, F_FREE, F_HONOURED, F_PEACE,      // knows where he is; they have spoken; he likes it; they belong together; no quarrel; it has said sorry ...
    F_ARMED, F_BACKED, F_FIT, F_FED, F_STORE, F_GOODS, F_PLACE, F_TOOL, F_LORE, F_NAME, F_RANK, F_OUT, F_THERE, F_UNSEEN, F_TRUST, F_BOXED, F_HAS, F_CLEAN, F_TOLD,
    FACTS
};
static_assert(FACTS <= 32);
const char* name(Fact f);
constexpr uint32_t flag(Fact f) { return 1u << int(f); }

// One way to make something so.
struct Means {
    enum With : uint8_t { Him, Friend, Anybody, Alone, Giant };      // with whom: the one it is about; somebody who is fond of it; whoever will do; nobody; the human
    enum Where : uint8_t { Works = 1, Pit = 2, House = 4, Inside = 3, All = 7 };
    uint8_t deed;
    With with;
    uint32_t needs, makes;
    float sure;                    // how often that works, for all anybody knows
    uint8_t where = All;
};
const std::vector<Means>& ways();
uint32_t goal(Dream d, int other = 0);      // what has to be so; or, other = 1, what will do as well (0: nothing)

struct Plan {
    static constexpr int MOST = 5;
    std::array<int16_t, MOST> step{};      // in ways(), the first thing first
    int8_t n = 0, at = 0;
    int32_t with = -1;             // whom it wants to do the present step with, if not him
    float hope = 0;                // how likely it thinks it is, 0..1
    uint32_t made = 0;             // thousandths of a day
    const Means* due() const { return at < n ? &ways()[size_t(step[size_t(at)])] : nullptr; }
    template <class A> void io(A& a) { a(step)(n)(at)(with)(hope)(made); }
};
// facts: what is so already. cost: what each way costs it, < 0: out of the question for this one. depth: how many steps ahead it can think;
// thoughts: how many possibilities it looks at before it has to be content with the best it has.
bool devise(uint32_t goal, uint32_t facts, const std::vector<float>& cost, int depth, int thoughts, Plan& out, int* used = nullptr);

struct Yearning {
    enum State : uint8_t { Alive, Fulfilled, GivenUp, Turned };
    Dream what = Dream::None;
    State state = Alive;
    bool big = false, told = false;
    int32_t who = -1, thing = -1;  // about whom (-1 for Even, Human: the human); which kind of thing, which kind of place
    uint8_t place = mind::Trace::DARK;
    float power = 0;               // 0..1
    uint32_t born = 0, last = 0;   // when; when it last got anywhere with it
    uint16_t tries = 0, fails = 0, plans = 0;
    float waits = 0;               // seconds the present step has been due and nothing has come of it
    uint32_t got = 0, gotAt = 0;   // Fact: what it has brought about so far, and when that was
    std::array<int16_t, 4> shut{-1, -1, -1, -1};       // ways that have led nowhere
    uint8_t shutAt = 0;
    bool may = false;              // the last time it looked round, the present step could have been taken
    mind::Trace why;               // what it comes from
    Plan plan;
    bool alive() const { return what != Dream::None && state == Alive; }
    bool same(Dream d, int w, int t) const { return what == d && who == w && thing == t; }
    template <class A> void io(A& a) { a(what)(state)(big)(told)(who)(thing)(place)(power)(born)(last)(tries)(fails)(plans)(got)(gotAt)(shut)(why)(plan); }
};

// What it has made of a day that shook it, before it fell asleep. It changes what it does from the next morning on.
struct Insight {
    enum Kind : uint8_t { None, Beware, TrustHim, Together, ByMyself, OtherWay, MyFault, NotWorth, ICan, StayAway, Speak, KINDS };      // keep away from him; he is all right; only with others; alone; it has to be done differently; I was wrong; let it go; I am able to; never again there; I should tell somebody
    Kind kind = None;
    bool told = false;
    int32_t who = -1;
    uint8_t deed = 255;            // the way that led nowhere, or the one that did
    float force = 0;
    mind::Trace why;
    uint32_t at = 0;
    template <class A> void io(A& a) { a(kind)(told)(who)(deed)(force)(why)(at); }
};
const char* name(Insight::Kind k);
}  // namespace will
