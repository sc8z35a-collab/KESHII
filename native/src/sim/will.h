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
    D_TRAP, D_NURSE, D_SHIELD, D_OFFER, D_DRAG,                 // into the chute with it; tends a wound; stands before another; "take that one"; pulls it out of reach
    // ---- a life of its own, see game/deeds.cpp
    D_STROLL, D_EXPLORE, D_PATROL, D_STRUT, D_PANT, D_CHECKUP, D_LICKWOUND, D_DRESS, D_SOB, D_TELLON,
    D_MEDIATE, D_COMMAND, D_NEGOTIATE, D_RETREAT, D_WATCH, D_SORRY,
    D_STAKE, D_STASH, D_BURGLE, D_STRIPROB, D_LOOT, D_GOUGE, D_HUMILIATE, D_FREE, D_APPEAL, D_BOARD,
    D_HUG, D_ADVENTURE, D_ATTEND, D_CHECK, D_HAUL, D_VOW, D_CONSOLE, D_PUTTY,
    D_SHOOT, D_CRAFT, D_INVENT, D_ASKLEAD, D_TEACH, D_WARN, D_SEEKHAND,
    // ---- see game/comfort.cpp
    D_BALE, D_NEST, D_FEAST, D_PEE, D_HOLDARM, D_HAULOFF,
    // ---- see game/feud.cpp: words before blows, and what comes after them
    D_QUARREL, D_GRAPPLE,
    // ---- see game/outlaws.cpp
    D_DIG, D_SLIP, D_WEB, D_SWINDLE, D_BODY, D_MAKE, D_COURT, D_RETURN,
    D_WARM,                                                     // before the heater, when it is cold
    // ---- see game/dear.cpp, server.cpp, commune.cpp, wild.cpp: what it loves, whom it has lost, what they do together, how far they go
    D_CHERISH, D_RECLAIM, D_KEEP, D_DEFEND, D_SERVER, D_JOURNEY, D_COUNCIL, D_BEGHOME,
    // ---- see game/hunters.cpp, raids.cpp: against what eats them; against the giant and his machines; and out with those who are still in there
    D_FEND, D_RAID, D_SAVE,
    // ---- see game/regard.cpp, with somebody it hardly knows: asks what is wrong; has a good look at it; keeps out of its way; calls others to it
    D_ASK, D_EYE, D_KEEPOFF, D_CALL,
    DEED_COUNT
};
const char* name(Deed d);
// What it looks like from outside: words, face and body all have to agree with it.
enum class Stance : uint8_t { Calm, Hostile, Scared, Hurt, Sad, Warm, Joyful, Proud, Numb, Ashamed, Pleading, Busy, Count };
Stance stanceOf(Deed d);           // Count: the deed says nothing about it, the feelings decide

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
    float sore = 1;                // how much of its anger is meant for that one; the rest it has brought along from elsewhere
    float strange = 0;             // 1: has never met it before
    float veto = 0;                // it has given its word not to
    bool meant = false;            // agreed on, promised or planned: not dropped for the first thing that comes along
};

// What it is after these days, beyond the needs of the moment. Everybody finds something, and after a while something else.
enum class Aim : uint8_t { None, Explorer, Hoarder, Boss, Carer, Escapist, Homebody, Showoff, Tinkerer, Loner, Prankster, Socialite, Avenger, Neat, Count };
float aimed(Aim a, Deed d);

class Will {
  public:
    Aim aim = Aim::None;
    float aimT = 0;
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
    int done = 0;                                 // what it has seen through
    Deed over = D_REST;                           // the last of them, and how it went
    float overWas = 0;
    // What it will do as soon as this is over: one thing leads to the next, nobody stands about waiting for an idea.
    std::array<Offer, 5> chain;
    int chained = 0;
    float chainT = 0;                             // seconds until it has forgotten what it was going to do
    void then(const Offer& o) { if (chained < int(chain.size())) chain[size_t(chained++)] = o, chainT = 30; }
    void first(const Offer& o) { for (int i = std::min(chained, int(chain.size()) - 1); i > 0; i--) chain[size_t(i)] = chain[size_t(i) - 1]; chain[0] = o, chained = std::min(chained + 1, int(chain.size())), chainT = 30; }
    Offer pop() { Offer o = chain[0]; for (int i = 1; i < chained; i++) chain[size_t(i) - 1] = chain[size_t(i)]; chained--; return o; }

    // How strongly an offer pulls at this moment, about 0..1.5.
    float pull(const mind::Mind& m, const Offer& o) const;
    // Weighs the offers; true: it has decided on something new (`now`).
    bool decide(const mind::Mind& m, const std::vector<Offer>& offers, float dt, const float* rare = nullptr);      // rare: per deed, how long nobody here has done it, 0..1
    void begin(const Offer& o) { now = o, busy = true, t = 0, step = 0, stuck = 0, nap = 0; }
    // It is over. outcome -1 went wrong .. 1 worth it. Success and failure shape the character, a little every time.
    void finish(mind::Mind& m, float outcome);
    void drop() { busy = false, now = {}, step = 0; }
    // Something came between (a hand, a pain, a word): what it was at waits, and is taken up again as soon as that is over.
    static bool lasting(Deed d);
    static bool idle(Deed d);                 // passes the time, no more
    void interrupt();
    float waits = 0;                              // it is still being kept from it: what is waiting is not forgotten
    void tick(float dt);
    void night();
    static float sated(Deed d);

    template <class A>
    void io(A& a) { a(luck)(tired); }
};
}  // namespace will
