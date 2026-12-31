// The inner life of one eraser. Nothing in here is ever shown to the player.
//
// stimulus -> traffic control -> appraisal (traits, beliefs, learned cues) -> emotions, body, beliefs, memory
//          -> display rules -> behaviour (behaviour.h)
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "sim/reason.h"
#include "sim/annals.h"

namespace mind {

// ---- constitution, fixed at birth (0..1)
enum Trait : uint8_t {
    GREED, SELFISH, TEMPER, IMPULSE, COWARD, PAINFUL, SHAMEFUL, VAIN, CLEAN, PRIDE,
    TEARFUL, LOUD, DRAMA, DECEIT, POLITE, DUTIFUL, PATIENT, CURIOUS, SOCIAL, EMPATHY,
    JEALOUS, GRUDGE, RESILIENT, OPTIMIST, TRUSTING, STUBBORN, LAZY, VIGOUR, DOMINANT, HUMOUR,
    JUMPY, FOCUS, MEMORY, LEARNING, TOUCHY, CLAUSTRO, OBSESSIVE, TALKATIVE, SUPERSTITIOUS, BRAVADO,
    CRUEL, CLEVER, AGILE, LOYAL,        // takes pleasure in it; thinks before it hits; born to jump into cartons; stays with its own
    TRAIT_COUNT
};
static_assert(TRAIT_COUNT == 44);

// ---- bodily state
enum Phys : uint8_t {
    BLOOD, PRESSURE, HEART, BREATH, ADRENALINE, CORTISOL, ENDORPHIN, FATIGUE, SLEEPDEBT, WARMTH, TREMOR, SWEAT,
    TEARS, NAUSEA, SHOCK, INFECTION, IMMUNITY, ROT, STIFFNESS, AWAKE, CLOTTING, INFLAMED, SKIN, DEMENTIA,
    PHYS_COUNT
};
static_assert(PHYS_COUNT == 24);

enum Part : uint8_t { P_HEAD, P_FACE, P_EYES, P_CHEST, P_BELLY, P_BASE, P_LEFT, P_RIGHT, P_BACK, P_ARM_L, P_ARM_R, P_GUTS, PART_COUNT };
static_assert(PART_COUNT == 12);

enum Emo : uint8_t {
    FEAR, PANIC, DISTRESS, ANGER, RAGE, SHAME, DISGUST, SADNESS, GRIEF, JOY, HOPE, RELIEF, SWAGGER, ENVY, CONTEMPT,
    BOREDOM, LONELY, INTEREST, CRAVING, DESPAIR, EMO_COUNT
};
static_assert(EMO_COUNT == 20);

enum Belief : uint8_t {
    B_SHIP, B_PIT, B_CUT, B_RECYCLE, B_HAND_KIND, B_HAND_CRUEL, B_FAIR, B_WATCHED, B_RIVALS, B_WORTH, B_INTACT, B_CLEAN_PLACE,
    B_CLEANING_SHIPS, B_ESCAPE, B_FED, B_DEATH, BELIEF_COUNT
};
static_assert(BELIEF_COUNT == 16);

enum Need : uint8_t { N_SAFETY, N_SHIPPING, N_CLEAN, N_COVER, N_REST, N_COMPANY, N_STATUS, N_NOVELTY, N_FOOD, N_FREEDOM, N_PRIVACY, NEED_COUNT };
static_assert(NEED_COUNT == 11);

// Small habits that leak out when idle or tense.
enum Quirk : uint8_t {
    Q_HUM, Q_SNIFF, Q_BROW_TWITCH, Q_TONGUE_CLICK, Q_MUTTER, Q_RUB_HANDS, Q_SIDE_EYE, Q_LIP_LICK, Q_TEETH_GRIND, Q_SPIT, Q_DRUM_FINGERS,
    Q_KNOCK_FISTS, Q_NOD, Q_BLINKER, Q_SIGHER, Q_SCRATCH, QUIRK_COUNT
};
static_assert(QUIRK_COUNT == 16);

// ---- what can happen to them
enum Stim : uint8_t {
    S_NONE,
    // the inspector's hand
    S_HAND_NEAR, S_TOUCH, S_GRAB, S_LIFT, S_STROKE, S_POKE, S_SQUEEZE, S_SHAKE, S_RELEASED, S_THROWN, S_IMPACT, S_FALL, S_TOPPLED,
    S_STRETCH, S_TEAR, S_CUT, S_SLEEVE_TUG, S_SLEEVE_OFF, S_SLEEVE_ON, S_RUBBED, S_KNIFE_NEAR, S_KNIFE_CUT, S_WIPED, S_POCKETED,
    // fate
    S_PASSED, S_BOXED, S_SEALED, S_SHIP_HINT, S_NOT_CHOSEN, S_CHUTE_NEAR, S_CHUTE_DROP, S_PIT_ARRIVE, S_PRESS_NEAR, S_PRESSED,
    S_LIFT_NEAR, S_LIFT_ACCEPT, S_LIFT_REJECT, S_SCISSORS_SEEN, S_SCISSORS_NEAR,
    // witnessed
    S_SEE_THROWN, S_SEE_TORN, S_SEE_CUT, S_SEE_DEATH, S_SEE_NAKED, S_SEE_CHOSEN, S_SEE_FED, S_SEE_CLEANING, S_SCREAM,
    // others
    S_PUNCHED, S_PUSHED, S_HELPED, S_COMFORTED, S_MOCKED, S_ROBBED, S_WON_FIGHT, S_COMPANY,
    // surroundings
    S_DIRT, S_MOULD, S_BLOOD_ON_ME, S_CLEANED_PLACE, S_DARK, S_NOISE, S_MANAGER, S_ALONE, S_NOTHING,
    // flies and food
    S_FLY_NEAR, S_FLY_PECK, S_FLY_KILLED, S_FLY_EATEN, S_CRUMB_SEEN, S_ATE_WHITE, S_ATE_BLACK, S_ATE_JUNK, S_ATE_SELF,
    // own body
    S_NAKED, S_PART_LOST, S_PART_BINNED, S_PART_RETURNED, S_WOUND_THROB, S_SICK, S_AGED, S_HOME, S_SLEEP, S_ESCAPED,
    // living together: talk, territory, weapons, toys, the glass around them
    S_TALKED, S_HEARD, S_GANG, S_PAID, S_ROOM_GOT, S_ROOM_LOST, S_CANT_CLIMB, S_PLAYED, S_ARMED, S_GOT_BLADE, S_STABBED, S_MEMENTO,
    S_GLASS_TAP, S_DOOR_OPEN, S_COVERED, S_YOUR_TURN, S_UNSOLD, S_BLACKOUT,
    // the pistol, the mounting board, the sweeper, the dead, and being pushed toward one's end
    S_SHOT, S_AIMED, S_BANG, S_PINNED, S_SEE_CORPSE, S_SWEEP, S_TRAPPED, S_NURSED,
    // lifted out of the carton again, or watching that; blood on the hand; calmed in the pocket; told on, betrayed, judged, let off;
    // grown together; parted from a friend by glass; what it had seen coming; a friend tells what is about to happen
    S_PROMISE, S_SEE_PROMISE, S_GLOVE, S_HUSHED, S_ACCUSED, S_BETRAYED, S_JUDGED, S_FORGIVEN, S_FUSED, S_PARTED, S_FORESEEN, S_WARNED,
    // an eye gone; stripped by one's own kind to be laughed at; the wounds covered; an arm around it; the friend is dying, is dead; saved by somebody;
    // robbed while away; a present from the inspector, one taken back; the machine that swallows everybody; coughing; a fight close by; blood; stood up to
    S_EYE_LOST, S_HUMILIATED, S_DRESSED_WOUND, S_HUGGED, S_FRIEND_DYING, S_FRIEND_DEAD, S_RESCUED, S_BURGLED, S_GIFT, S_GIFT_TAKEN, S_VACUUM, S_VIRUS,
    S_SEE_FIGHT, S_SEE_BLOOD, S_CALMED, S_GUN_DRAWN, S_CONSOLED, S_KEEPSAKE, S_WANTS_BOX,
    // straw of its own, and losing it; at rest in it; fruit, and fruit taken away; the heater; arms held; a family
    S_BALE_GOT, S_BALE_LOST, S_NEST, S_ATE_MIKAN, S_MIKAN_LOST, S_BURN, S_HELD_FAST, S_FAMILY,
    // somebody broke wind; a mishap of its own; somebody ill coughs close by, being ill itself; given something to do, cheered on together; somebody on its ground
    S_STINK, S_BLUSH, S_SICK_NEAR, S_FEVER, S_ORDERED, S_RALLIED, S_TRESPASS,
    STIM_COUNT
};

// Learned associations: which cue announces which outcome.
enum Cue : uint8_t { C_HAND, C_LIFTED, C_STROKE, C_SCISSORS, C_KNIFE, C_CLOTH, C_BOX, C_CHUTE, C_PRESS, C_GATE, C_FLY, C_DARK, C_SCREAM, C_TWO_FINGERS, C_CRUMB, C_SLEEVE, C_GUN, CUE_COUNT };
enum Outcome : uint8_t { O_PAIN, O_SHAME, O_SHIP, O_PIT, O_CARE, OUTCOME_COUNT };

struct Event {
    Stim type = S_NONE;
    float strength = 1;     // 0..1
    int source = -1;        // another eraser's id, or -1 for the inspector / surroundings
    vec3 where;             // world position to look at
    Part part = P_CHEST;    // where it is felt
};

// How an event is judged before personality comes in.
struct Appraisal {
    Stim type;
    float threat, hurt, shame, disgust, loss, insult, gain, ship, social, novelty, arousal;
    float dwell;            // seconds this occupies attention at least
    uint8_t rank;           // 0 background, 1 ordinary, 2 important, 3 vital
    int8_t cue, outcome;    // -1 none
    float refractory;       // seconds before the same thing weighs fully again
    bool reflex;            // bypasses the queue (startle, pain)
};
const Appraisal& appraisal(Stim s);

// ---------------------------------------------------------------------------------------------------------
// Affective Traffic Control: keeps dozens of simultaneous events from jamming the emotions.
//  * identical events merge; every kind of event tires (refractory) so nothing can flood the rest
//  * a short queue ordered by salience; what does not fit becomes `load`, never a lost or half-applied event
//  * one event holds the focus for a minimum time and is only interrupted by something clearly weightier
//  * sustained overload narrows attention, then freezes, then dissociates; afterwards the backlog is felt as an aftershock
enum class Flow : uint8_t { Clear, Narrowed, Frozen, Dissociated, Aftershock };
class Traffic {
  public:
    static constexpr int QUEUE = 10;
    struct Episode {
        Event ev;
        float salience = 0, age = 0, dwell = 0;
        int merged = 1;
    };
    void push(const Event& e, float relevance);
    // Advances time. Calls take(episode, weight) for what is being felt now: weight 1 for a new focus,
    // small weights for undertones. At most three calls per tick.
    template <class F>
    void tick(float dt, float capacity, F&& take) {
        Episode out[3];
        float w[3];
        int n = step(dt, capacity, out, w);
        for (int i = 0; i < n; i++) take(out[i], w[i]);
    }
    const Episode& focus() const { return focus_; }
    bool busy() const { return focus_.ev.type != S_NONE; }
    Flow flow() const { return flow_; }
    float load() const { return load_; }
    float debt() const { return debt_; }          // unprocessed strain, felt later
    void addDebt(float d) { debt_ = std::min(debt_ + d, 3.f); }
    int waiting() const { return n_; }
    void clear();
    template <class A>
    void io(A& a) { a(load_)(debt_)(flowT_); }

  private:
    int step(float dt, float capacity, Episode* out, float* w);
    std::array<Episode, QUEUE> q_{};
    int n_ = 0;
    Episode focus_{};
    std::array<float, STIM_COUNT> tired_{};       // refractory level per event kind, 0..1
    float load_ = 0, debt_ = 0, flowT_ = 0, reflexCool_ = 0;
    Flow flow_ = Flow::Clear;
    std::array<Episode, 3> reflex_{};
    int nr_ = 0;
};

// Pain has a shape: what did it decides how it is borne. Every kind runs its own course, see Mind::ordeal.
enum class Ache : uint8_t { None, Bump, Blow, Crash, Sting, Scrape, Stretch, Stab, Crush, Maim, Count };
struct Ordeal {
    Ache kind = Ache::None;
    Part part = P_CHEST;
    float t = 0, span = 0, force = 0;            // seconds since it struck, how long it reigns, 0..1
    float left() const { return kind == Ache::None ? 0.f : sat(1 - t / std::max(span, 0.01f)); }
    int tier() const;                            // 0 nothing .. 5 beyond bearing
    // The worst stretch, in which nothing else can be thought or done.
    bool rules() const { return tier() >= 4 && t < 0.60f * span; }
};
struct Memory { Stim what = S_NONE; int8_t valence = 0; uint8_t weight = 0; int16_t who = -1; int32_t day = 0; };
// How far one relies on somebody. It is earned slowly and lost quickly.
enum class Tie : uint8_t { Stranger, Acquaintance, Mate, Friend, Best, Family, Lifelong };
constexpr int TIES = 7;
struct Trust {
    enum Proof : uint8_t { Saved = 1, Nursed = 2, Word = 4, Secret = 8, Consoled = 16, Shared = 32, Stood = 64 };      // what has been done in need
    float pts = 0, held = 0;       // points; days for which everything the next step asks for has been true
    uint8_t proofs = 0;
    Tie tie = Tie::Stranger;
    int count() const { int n = 0; for (int k = 0; k < 7; k++) n += proofs >> k & 1; return n; }
    void gain(float p);            // slower the higher it stands, and hardly at all beyond a friend without proof
    void lose(float p);
    void prove(Proof p, float bonus) { if (!(proofs & p)) proofs |= p, pts = std::min(pts + bonus, 2000.f); }
    // `whole`: nothing stands between them on either side. Returns true at the moment a new step is reached.
    bool settle(float days, bool whole);
    // The way to the next step, 0..1.
    float next() const;
};
struct Relation {
    int id = -1;
    float like = 0, fear = 0, respect = 0, known = 0, owes = 0, bond = 0;
    int shared = 0;
    bool kin = false;
    float heat = 0;
    float ire = 0;                                                           // anger at this one, and nobody else, 0..1
    bool named = false;
    Trust trust;
    // ---- what the two have done to each other: how much, how many seconds ago, and what has become of it since (game/soul.cpp)
    float harm = 0, hurt = 0, help = 0, helped = 0;                          // I to it, it to me; I for it, it for me
    float tHarm = 1e6f, tHurt = 1e6f, tHelp = 1e6f, tHelped = 1e6f;
    float rue = 0;                                                           // how sorry I am for it, 0..1: that takes time, and a heart
    bool sorry = false, eased = false;                                       // I have said so; it is good again between us
};      // owes: ml of crumbs lent to it; bond: what they have been through together, 0..1

enum Place : uint8_t { AT_BELT, AT_TABLE, AT_TRAY, AT_BOX, AT_HAND, AT_POCKET, AT_PIT, AT_PRESS, AT_GATE, AT_HOME, AT_LOOSE };

struct Context {                     // what the world tells the mind every tick
    float dt = 1.f / 60;
    Place place = AT_BELT;
    float dirt = 0;                  // 0 spotless .. 1 filthy surroundings
    float dirtOnMe = 0;
    float dark = 0;
    float company = 0;               // others within reach
    bool naked = false, held = false, lying = false, armless = false;
    bool watched = false;
    float handDistance = 10;         // metres to the inspector's hand
    vec3 handPos;
    bool handThreat = true;         // it is doing something, or is about to
    int day = 0;
    float ageYears = 0, lifeYears = 4, healthyYears = 4;
    float months = 0;                // time spent living in a group
    float blood = 1, volume = 1;     // remaining fraction
    float openWounds = 0;            // bleeding strength 0..1
    bool asleep = false;             // has lain down to sleep
    uint8_t spot = Trace::DARK;      // where it is, as Trace::place
    uint32_t now = 0;                // thousandths of a day since the first one
    float privacy = 0;               // 0 seen from all sides .. 1 a place of its own with a wall around it
};

class Mind {
  public:
    std::array<float, TRAIT_COUNT> trait{};
    std::array<float, PHYS_COUNT> phys{};
    std::array<float, PART_COUNT> pain{};
    std::array<float, EMO_COUNT> emo{};
    std::array<float, EMO_COUNT> mood{};          // slow average, days
    std::array<float, BELIEF_COUNT> belief{};
    std::array<float, NEED_COUNT> need{};
    std::array<float, QUIRK_COUNT> quirk{};
    std::array<std::array<float, OUTCOME_COUNT>, CUE_COUNT> assoc{};
    std::array<float, CUE_COUNT> cueTrace{};      // recently seen cues, eligible for learning
    std::array<float, STIM_COUNT> habit{};        // long-term sensitisation (+) or habituation (-)
    std::array<Memory, 32> memory{};
    int memoryAt = 0;
    Annals annals;                                // all of it, for life
    std::vector<Relation> relations;
    Traffic traffic;
    Rng rng;
    Reason why;                                   // what every decision is put to, instead of the lot
    int self = -1;                                // its own number
    bool quiet = false;                           // the rare outwardly gentle ones
    bool snapped = false;                         // ... until they are thrown away
    float suppressed = 0;                         // what a quiet one swallows instead of showing
    float social = 0;                             // skills learned by living together, 0..1
    float nakedDays = 0;                          // getting used to having no sleeve
    float misdeed = 0;                            // guilt in the factory's eyes
    Ordeal ordeal;                                // the pain it is going through
    float torment = 0;                            // pain piled up; too much of it and the lights go out
    bool sunken = false, kindled = false;         // had given up; has just found its will again
    void lift(float x);                           // that much less despair, now and at the bottom of its heart
    float swoon = 0;                              // seconds of unconsciousness left
    float wept = 0;                               // how much of its tears it has cried
    float dry = 0;                                // seconds until there are any again
    bool weeper = false;                          // the very rare one that never stops
    bool contrary = false;                        // born without the wish to be shipped
    float trust = 0;                              // in the inspector: earned by what he does for it, -1..1
    Trust hand;                                   // the same, as the steps between strangers and companions for life
    float handWas = 0;
    // What moved it last, for the meter: why (Stim, or 128 + Care), by how much, how long ago.
    uint8_t handWhy = 0;
    float handBy = 0, handAgo = 99;
    // How far it is afraid of the hand itself, 0..1. There is this one answer, and face, words, flight and the meter all go by it: nobody
    // who trusts him shrinks from him, and nobody shrinks from a hand that has never done anything.
    float dread() const;
    // The step it stands on with him: never higher than the trust it really has just now.
    Tie footing() const;
    float shamed = 0;                             // days for which it will not get over it
    float grip = 0.45f;                           // what its body remembers of being held: 0 crushed and tossed about .. 1 carried like an egg
    float white = 0;                              // ml of white crumbs in the last minute or so
    float high = 0;                               // 0..1: beside itself with them
    std::array<float, 5> bent{};                  // how fear takes it, see Nerve
    float clock = 0;
    // ---- what wears it down, none of it with an upper limit: how dirty it is around it (Stage::squalor), minutes since it was full,
    // and what has piled up from all of that. `blind`: both eyes are gone, and there is no light any more.
    float stress = 0, hunger = 0, squalor = 0;
    bool blind = false;
    float strain() const { return std::log1p(stress / 30); }                             // 0 at ease, 1 at the end of its tether, and on
    float starved() const { return std::log1p(std::max(hunger - 6, 0.f) / 6); }          // 0 not hungry, 1 hungry enough for anything, and on
    void ease(float x) { stress = std::max(0.f, stress - x * (1 + 0.04f * stress)); }
    void eat(float x) { hunger = std::max(0.f, hunger - x); }

    void birth(uint64_t seed, bool rareQuiet);
    void feel(const Event& e);                    // something happened
    void hold(float dt, float speed, float jerk); // lies in his hand: m/s, m/s2
    void feel(Stim t, float strength = 1, int source = -1, vec3 where = {}, Part part = P_CHEST) { feel(Event{t, strength, source, where, part}); }
    void tick(const Context& c);
    void night(const Context& c);                 // one day passes

    // ---- derived, for behaviour
    // What fear does to this one, right now: they are not all alike, and one is not always the same.
    enum class Nerve : uint8_t { Run, Freeze, GiveUp, Stand, Offer };     // Stand: for the others; Offer: others first, please
    Nerve nerve() const;
    // How much the hand has become the enemy of them all.
    float common() const;
    // Full of itself, spiteful, out for its own good: 0..1.
    float scum() const;
    // How a scar makes it start at what others hardly notice, 0..1.
    float scarred(Stim s) const { const int c = appraisal(s).cue; return c >= 0 ? annals.scar[size_t(c)] : 0.f; }
    uint32_t now() const { return ctx_.now; }
    uint8_t spot() const { return ctx_.spot; }
    bool out() const { return swoon > 0; }
    float arousal() const;
    float valence() const;                        // -1..1
    // How hard it fights being handled: 0 limp .. 1 frantic. Fear and rage drive it, despair and blood loss sap it.
    float resistance() const;
    float painTotal() const;
    float show(Emo e) const;                      // emotion after display rules (hidden or exaggerated)
    float expects(Cue c, Outcome o) const { return assoc[c][o]; }
    Emo dominant() const;
    Relation& relation(int id);
    const Relation* knows(int id) const;
    Tie tie(int id) const { const Relation* r = knows(id); return r ? r->trust.tie : Tie::Stranger; }
    bool named(int id) const { const Relation* r = knows(id); return r && r->named; }      // has been told its number, which is its name
    float stiff() const { return phys[STIFFNESS]; }
    // Whose lines suit it: anyone's, a cheeky one's, a weeper's, a tough one's, a polite one's.
    int manner() const;                   // the voice it was born with
    void persona(float w[5]) const;
    // Consistency guard, also used by the tests.
    bool sane() const;

    template <class A>
    void io(A& a) {
        a(trait)(phys)(pain)(emo)(mood)(belief)(need)(quirk)(assoc)(habit)(memory)(memoryAt)(relations)(rng)(quiet)(snapped)(suppressed)(social)(nakedDays)(misdeed)(clock)(wept)(dry)(weeper)(contrary)(trust)(hand)(handWas)(shamed)(grip)(bent)(self)(stress)(hunger)(squalor);
        traffic.io(a), annals.io(a);
    }

    void add(Emo e, float x) { emo[e] = sat(emo[e] + x * (1 - 0.55f * emo[e])); }
    void vexed(int by, float x) { add(ANGER, x); if (by >= 0) { Relation& r = relation(by); r.ire = sat(r.ire + x); } }       // angry, and at whom
  private:
    void appraise(const Traffic::Episode& e, float w);
    void learn(int outcome, float amount);
    void remember(const Event& e, float valence, float weight);
    Context ctx_;
    float whyT_ = 0;
};
}  // namespace mind
