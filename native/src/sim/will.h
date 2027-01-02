// The will: what one of them wants to do next, how it makes up its mind, and what it learns from how it went.
//
// The world offers what is possible right now (with whom, where, how likely it is to work). How much it wants that follows from what it cares
// about at this moment, about whom, and what a deed is good for (wants.h); from the wish it lives for and the plan that leads there (wish.h);
// from how it went before, with that one, at that place, in that way; and from what stands against it. The wish to do it has to build up before
// anything happens: a hot-head gives in at once, a patient one broods. What has been begun is seen through as long as it is worth while, and left
// at a point where one leaves off; only danger, pain and need break into it.
#pragma once
#include "sim/mind.h"
#include "sim/wants.h"
#include "sim/wish.h"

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
    D_GO,                                                       // goes there, for a reason of its own or because of what has happened: not for a walk (Stage::queue)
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
    float veto = 0;                // it has given its word not to, or it would be ashamed of itself
    float word = 0;                // it has given its word to
    float wish = 0;                // it brings it nearer to what it lives for, 0..1
    float past = 0;                // how that has gone before: with this one, here, in this way, -1..1
    uint8_t place = mind::Trace::DARK, how = 0;      // where it stands, and Skill::How
    bool meant = false;            // agreed on, promised or planned: not dropped for the first thing that comes along
    Want why = Want::Count;        // what it does it for: whatever weighed most
    float gain = 0;                // and how much of it that was
    float guess = 0, sure = 0;     // what it expects to come of it, -1..1, and how firmly (Stage::imagines)
    float react = 0;               // what the other one will make of it, as far as it can tell
};

// What it has learnt about what it does: how it went, in general, with that one, at that place, in that way (REQUIREMENTS 589).
struct Lesson {
    uint8_t deed = 255, place = mind::Trace::DARK, how = 0, n = 0;
    int32_t who = -1;              // -1: with whomever
    float win = 0;                 // -1 it always goes wrong .. 1 it always works
    uint32_t at = 0;               // thousandths of a day
};
class Skill {
  public:
    enum How : uint8_t { Armed = 1, Backed = 2, Unseen = 4, Weak = 8, Strong = 16 };      // with a weapon; with others behind it; nobody looked; weaker or stronger than the other
    static constexpr size_t MOST = 240;
    std::vector<Lesson> all;
    float expects(Deed d, int who, uint8_t place, uint8_t how) const;       // -1..1; 0: it does not know
    int tried(Deed d, int who = -1) const;
    // rate: how quickly it learns; what it has only watched counts for less.
    void note(Deed d, int who, uint8_t place, uint8_t how, float win, float rate, uint32_t now);
    template <class A> void io(A& a) { a(all); }
  private:
    void put(uint8_t d, int who, uint8_t place, uint8_t how, float win, float rate, uint32_t now);
};

// How one of them behaves where others would not. Two to four of these are strong in each, by character and by what it has been through, the
// rest weak or absent (REQUIREMENTS 527). What they do is in game/marks.cpp.
enum class Mark : uint8_t { Dreams, Wavers, Pays, Sly, Excuses, Leaks, Mixed, Fussy, Vents, Tests, Fame, TwoFaced, Regrets, Silent, Habits, Count };
constexpr int MARKS = int(Mark::Count);
void marks(const mind::Mind& m, std::array<float, MARKS>& out);
const char* name(Mark k);

// "Later": something it has set out to do, or has said it would do, and that something else has come before (REQUIREMENTS 590).
struct Errand {
    uint8_t deed = 255, tries = 0;
    int32_t who = -1, thing = -1;
    uint32_t born = 0;             // thousandths of a day
    float weight = 0;              // how much it means to it, 0..1
    template <class A> void io(A& a) { a(deed)(tries)(who)(thing)(born)(weight); }
};

class Will {
  public:
    std::array<float, WANTS> bent = [] { std::array<float, WANTS> a{}; a.fill(1); return a; }();      // what it cares about more than others do
    std::array<float, WANTS> grown{};             // ... as far as life has taught it that
    // ---- what it lives for, what it has made of the days that shook it, and what it still means to do (game/dreams.cpp)
    std::array<Yearning, 4> wishes;                   // at most one of them is a big one
    std::vector<Insight> insights;                // the last few, the newest at the end
    std::vector<Errand> later;
    uint32_t brought = 0;                         // Annals::lived, as far as it has gone over what happened to it
    std::array<float, DEED_COUNT> could{};        // 0..1: how lately it could have done that where it lives: nobody plans with what never comes up
    float brood = 4;                              // seconds until it goes over it again
    int devised = 0, changed = 0;                 // plans made; and made anew because one did not work
    const Yearning* wishing() const { const Yearning* b = nullptr; for (const Yearning& w : wishes) if (w.alive() && (!b || w.power + float(w.big) > b->power + float(b->big))) b = &w; return b; }
    void put(const Offer& o, uint32_t now);       // onto the list of what it means to do
    std::array<float, MARKS> mark{};
    bool made = false;                            // these are worked out anew after a night
    Wants wants;                                  // as it is just now
    Skill skill;                                  // how it went so far
    std::array<float, DEED_COUNT> tired{};        // 0..1: has had enough of it
    std::array<float, DEED_COUNT> often{};        // 0..1: how much of it there has been in the last ten minutes: the same again is dull, what it has not done for long is tempting
    std::array<float, DEED_COUNT> urge{};         // building up
    mind::Mind::Nerve nerve = mind::Mind::Nerve::Run;     // how fear takes it at present
    float common = 0;                             // how much it sees them all as being in the same boat
    Offer now;
    bool busy = false;
    float t = 0;                                  // seconds since it began, or since the last step of it
    int step = 0;
    float stuck = 0, nap = 0;
    bool met = false;                             // has reached whom, or what, it was going to
    vec3 was;                                     // where it was when it last got anywhere
    int done = 0;                                 // what it has seen through
    Deed over = D_REST;                           // the last of them, and how it went
    float overWas = 0;
    float wonder = 0;                             // how far that was from what it had expected, -1..1
    int overWho = -1;
    // One thing it does is one stretch of time, however many rounds there are to it.
    Deed kind = D_REST;
    int kindWho = -1;
    float since = 0, span = 6, gap = 99;          // so long it has been at it; so long it is worth while; seconds since it left off
    float sour = 0;                               // seconds for which it has no longer felt like it
    bool leaves = false;                          // it has had enough: it leaves off (Stage::pursue)
    float poise = 0;                              // it stands and turns to the next thing ...
    Offer doubt;                                  // ... or cannot make up its mind between that and this one
    bool torn = false;
    float calm = 0;                               // seconds until it may waver again
    int wavered = 0;
    // What it will do as soon as this is over: one thing leads to the next, nobody stands about waiting for an idea.
    std::array<Offer, 5> chain;
    int chained = 0;
    float chainT = 0;                             // seconds until it has forgotten what it was going to do
    void then(const Offer& o) { if (chained < int(chain.size())) chain[size_t(chained++)] = o, chainT = 30; }
    void first(const Offer& o) { for (int i = std::min(chained, int(chain.size()) - 1); i > 0; i--) chain[size_t(i)] = chain[size_t(i) - 1]; chain[0] = o, chained = std::min(chained + 1, int(chain.size())), chainT = 40; }
    Offer pop() { Offer o = chain[0]; for (int i = 1; i < chained; i++) chain[size_t(i) - 1] = chain[size_t(i)]; chained--; return o; }

    // How strongly an offer pulls at this moment, about 0..1.5, and what for.
    float pull(const mind::Mind& m, const Offer& o, Want* why = nullptr, float* gain = nullptr) const;
    // Whoever wants to know why (tests/why.h): called whenever one of them has made up its mind.
    inline static void (*told)(const Will&, const mind::Mind&, const std::vector<Offer>&) = nullptr;
    // Weighs the offers; true: it has decided on something new (`now`).
    bool decide(const mind::Mind& m, const std::vector<Offer>& offers, float dt);
    void begin(const Offer& o);
    // It is over. outcome -1 went wrong .. 1 worth it. Success and failure shape the character, a little every time.
    void finish(mind::Mind& m, float outcome);
    void drop() { if (busy) gap = 0; busy = false, now = {}, step = 0, poise = 0, torn = false, leaves = false; }
    bool strong(Want w) const { return bent[size_t(w)] > 1.15f; }
    float has(Mark k) const { return mark[size_t(k)]; }
    // Something came between (a hand, a pain, a word): what it was at waits, and is taken up again as soon as that is over.
    static bool lasting(Deed d);
    static bool idle(Deed d);                 // passes the time, no more
    static bool urgent(Deed d);               // cannot wait until something else is finished
    void interrupt();
    // Another one has hold of it just now (a quarrel, a grip, a warning it is giving): nothing of its own is begun as long as that lasts, and nothing forgotten.
    float bound = 0;
    void hold(float sec);
    float waits = 0;                              // it is still being kept from it: what is waiting is not forgotten
    void tick(float dt);
    void night();
    static float sated(Deed d);
    template <class A> void io(A& a) { a(skill)(tired)(often)(grown)(wishes)(insights)(later)(brought)(could); }
};
}  // namespace will
