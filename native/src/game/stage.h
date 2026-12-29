// A place where erasers live: the factory line, the disposal pit, the tank at home.
// Owns the bodies, the liquids, the flies and everything that happens among the residents.
#pragma once
#include <functional>
#include <map>
#include <memory>

#include "audio/bank.h"
#include "audio/moves.h"
#include "audio/sounds.h"
#include "game/tank.h"
#include "sim/anim.h"
#include "sim/fluids.h"
#include "sim/will.h"

enum Site : int { FACTORY = 0, PIT = 1, HOME = 2 };
enum StaticId : int { ST_FLOOR = 1, ST_WALL, ST_BELT, ST_TABLE, ST_THROW_FLOOR, ST_THROW_WALL, ST_TRAY, ST_BIN, ST_PRESS, ST_LIFT, ST_DESK, ST_PAPER, ST_FEEDER, ST_GLASS, ST_STOREY };

// Moved by its own arms or by somebody else's, not free: on a ladder, being pulled upright, letting itself through a hole.
struct Guide {
    enum Kind : uint8_t { None, Ladder, Raise, Over } kind = None;      // Over: across somebody who lies in the way
    int ladder = -1, dir = 0, phase = 0;
    float t = 0, y = 0, stroke = 0, yaw = 0;
    vec3 at, along;
    quat q;
};
// On its own feet, such as they are; see gait.cpp.
struct Gait {
    enum Kind : uint8_t { None, Walk, Crouch, Air, Land, Rise, Lower } kind = None;
    float t = 0, span = 0, phase = 0, amp = 0, yaw = 0, haste = 0;
    int side = 1;                  // the corner that carries: 1 its left, -1 its right
    int way = 0;                   // how it gets up: 0 both arms, 1 one arm, 2 on the corners alone
    int tries = 0;
    vec3 at, pivot, dir;           // the planted point in the world and in the body; where a leap goes
    quat from, to;
    float fast = 0, high = 0;
    float swing = 0;               // -1..1, for the arms
    float press = 0, spring = 0, springV = 0;      // drawn together (+) or stretched (-), wanted and actual
    float down = 0, rest = 0, daze = 0, off = 0, turned = 0;      // seconds: lying, not trying, not keeping its balance, without ground or room, turning
    float fit = 0, sink = 0;       // seconds to the next convulsion; how long it has been sagging
    int roll = 1;
    bool moved = false, limp = false;
};
// One thing it knows. Deed: `what` is one of says::News, `id` whoever it is about.
struct Ken {
    enum Kind : uint8_t { Who, Food, Toy, Blade, Sleeve, Deed } kind = Who;
    bool saw = false;              // with its own eyes; otherwise it was told, by `from`
    int id = -1, what = 0, from = -1;
    uint16_t n = 0;                // how often
    int day = 0;
    double when = -1e3;
    vec3 at;
};
struct Tale { mind::Stim what = mind::S_NONE; int about = -1; float charge = 0; int hops = 0; };      // hearsay; about -1: the inspector

// Somebody it loved is dead. How it takes that decides what becomes of it.
struct Loss {
    enum Stage : uint8_t { Nobody, Denial, Pain, After } stage = Nobody;      // will not believe it; has understood; lives on with it
    enum Path : uint8_t { Open, Keeps, Hauls, Empty, Vengeance, ForOthers, Talks } path = Open;
    int who = -1;
    int killer = -1;               // -2: the inspector, -1: nobody
    float depth = 0;               // what that one meant to it, 0..1
    float t = 0;                   // seconds in this stage
    int checks = 0;                // how often it has made sure
    int days = 0;
    template <class A>
    void io(A& a) { a(stage)(path)(who)(killer)(depth)(checks)(days); }
};
// What they find out for themselves and hand on, one bit each.
enum Lore : uint32_t { L_DRESS = 1, L_HAND = 2, L_LATCH = 4, L_TUNNEL = 8, L_ORDER = 16, L_LADDER = 32, L_GUN = 64, L_FLYCURE = 128 };      // the last one is wrong
struct Turf {                      // its own patch of ground; ml it left there. A second one it may have bought.
    bool on = false; vec3 at; float had = 0; bool two = false; vec3 other; int site = -1;
    template <class A> void io(A& a) { a(on)(at)(had)(two)(other)(site); }
};
// A word given, kept with whoever gave it; see pact.cpp.
struct Pact {
    enum Kind : uint8_t { Pay, Guard, Stay, Help, Secret, Peace, Lease, Join, KINDS } kind = Pay;
    int to = -1;                   // to whom
    float ml = 0;                  // what is owed, or the wages it has had
    int about = -1, what = 0;      // the secret: about whom, and which; what they were going to do
    float left = 0;                // seconds until it is due or has run out
    float asked = 0;               // until it is brought up again
    int strikes = 0;               // how often it has put the other one off; -1: it has stood by it
    int thing = -1;
    vec3 at;
    float reach = 1;
};

// One sentence: what it does, about what, about whom. Or, in anger, one of the older topics.
struct Line { Move move = Move::Count; int arg = 0, about = -1; Topic topic = Topic::Count; };
// Two of them talking; see dialogue.cpp.
struct Convo {
    int who[2] = {-1, -1};
    int turn = 0;                  // who has the word: 0 the one who began
    Line line[4];                  // what it is going to say in this turn
    int n = 0, at = 0;
    bool open = false;             // a line is being spoken
    float wait = 0.1f, t = 0;
    int turns = 0, budget = 8;
    uint32_t done = 0;             // purposes that have been spent
    int aim = -1, last = -1;
    int plan = -1, person = -1, thing = -1, price = -1, crime = -1, news = -1, seek = 0;
    vec3 spot;                     // the place that was named
    int named = 0, view = 0;       // bit per side: has said its name, its opinion
    bool lied = false, told = false, going = false, urged = false, agreed = false, struck = false, sour = false, rob = false, blamed = false;
    mind::Trace telling;           // the memory that is being handed on
    int teller = -1, facts = 0, asked = 0;      // whose it is; what has been said of it: place, end, feeling, who
    bool carry = false;            // keeps the word after a small sound
    bool bye = false, over = false;
    void put(const Line& l) { if (n < 4) line[n++] = l; }
    int side(int id) const { return who[1] == id; }
};

enum Aim { AIM_NAME, AIM_STATE, AIM_PAST, AIM_NEWS, AIM_PLAN, AIM_ITEM, AIM_WHERE, AIM_WARN, AIM_ACCUSE, AIM_REMIND, AIM_TEASE, AIM_PRAISE, AIM_VIEW, AIM_TALE, AIM_DOING, AIM_GO, AIM_PROMISE, AIM_PAY, AIM_RECALL, AIMS };

struct Moment {                    // something it will never forget: a second of its life, as it looked
    enum Kind : uint8_t { First, Glad, Afraid, Sad, Furious, Ashamed, Hurt, KINDS };
    struct Pose { int id = 0; bool naked = false, has[2] = {}; EraserGpu g{}; FaceGpu face{}; ArmGpu arm[2]; BoxGpu box; };
    static constexpr float STEP = 0.35f;      // seconds between two pictures of it
    using Frame = std::vector<Pose>;
    uint8_t kind = 0, site = 0;
    float weight = 0, pitch = 1;
    int clip = -1;                 // what it was saying
    std::vector<Frame> frames;
    template <class A>
    void io(A& s) {
        s(kind)(site)(weight)(pitch);
        if constexpr (A::reading) s(frames);
        else { std::vector<Frame> one(frames.begin(), frames.begin() + std::min<long>(1, long(frames.size()))); if (!one.empty() && one[0].size() > 2) one[0].resize(2); s(one); }
    }
};
struct Actor {
    Eraser e;
    Anim a;
    mind::Place place = mind::AT_BELT;
    float spotT = 0, museT = 3;    // until it looks round where it is; until something may remind it of something
    uint8_t spotNow = 255;         // Trace::place
    std::array<uint32_t, 24> recounted{};      // what it has told lately
    int recountedAt = 0;
    int body = -1;
    int slot = -1;                 // tray or carton position
    int tile = -1;                 // liquid film on its skin
    bool held = false, lying = false, air = false;
    float airT = 0, groundT = 0;
    Order order;
    float think = 0;               // seconds until it reconsiders what to do
    int foe = -1;                  // whom it is dealing with
    float busy = 0;
    float dripT = 0, tearT = 0, peckT = 0;
    float hop = 0;
    float squash = 0, tall = 0.07f;              // under the press, 0..1; how high it was before
    float tug = 0;                 // someone is pulling at its sleeve
    float stretch = 0, neckY = 42, neck = 0;
    float thrown = 0;              // seconds since it left the hand at speed
    float handKind = 0;
    int visits = 0;                // came back from the pit
    bool passed = false, escapee = false, homeOwned = false;
    bool hidden = false;           // under a lid
    float speaking = 0;            // seconds until its sentence is over
    int clip = -1;                 // the last recording it used
    Topic said = Topic::Count;
    Voice sound = Voice::None;     // or the cry it is uttering
    int talking = -1;              // the other one in a conversation
    uint64_t talked = 0;           // what has been spoken about today, one bit for each kind of purpose
    int lastTalk = -1;
    std::array<uint16_t, 10> gossip{};               // what it has told or been told
    int gossipAt = 0;
    uint32_t settled = 0;          // wrongs it has already brought up
    struct Told { int from = -1, what = 0, who = -1; vec3 at; float left = 0; bool lied = false; } told;      // where somebody sent it
    Mien wear = Mien::Calm;        // the face that goes with its words
    float wearT = 0;
    // ---- among the others
    will::Will will;
    Guide guide;
    Gait gait;
    float sole = 0;                // blood under its feet
    vec3 go;                       // where a runaway on the line is heading
    float goT = 0;
    int struckBy = -1;             // who did that to it
    float struckT = 0;
    float retch = 0, retchT = 0;   // bringing up blood
    float reunion = 0;             // seconds until it recognises him: sold, and bought by the very same hand
    // ---- with its own kind
    Loss loss;
    int mate = -1;                 // goes through life with this one
    int vow = -1;                  // whom it has sworn to make pay; -2: the inspector
    Turf turf;
    float tieT = 0, kenT = 0;
    std::vector<Ken> ken;          // what it has seen and been told
    std::vector<Pact> pacts;       // what it has given its word on
    struct Blow { Swing kind = Swing::Jab; float t = 0, span = 0.4f; bool on = false, done = false; int arm = 1; } blow;      // the one it is dealing right now
    int putty = 0;                 // lumps of kneaded eraser hidden behind its sleeve
    int rag = -1;                  // a strip of cloth in its hands: the pattern
    uint32_t lore = 0;
    int leads = 0, ammo = 0, loaded = 0;      // pencil leads; bullets broken from them; in the gun
    int wants = 0;                 // leads it is asking the inspector for
    uint32_t gifts = 0;            // kinds of things the inspector has given it, one bit each
    int gifted = -1;               // the thing it will not let go of
    std::vector<Moment> past;      // the lantern
    float lantern = 0;             // seconds since its life began to pass before its eyes
    float since = 0;               // seconds without anything to remember
    float memT = 1.5f;             // until it looks again
    int shoot = -1;                // the moment that is still going on
    float dying = 0;               // seconds left once the blood has run out
    double fading = -1e3;          // when that was last seen to (Stage::passing)
    bool farewell = false;         // has said what it had to say
    int lastFoe = -1;              // whom it was fighting a moment ago
    float foeT = 0;
    int marks = 0;                 // how often it has done something of that kind today: moves to a new place
    float span = 0;                // how long this step is meant to take
    float wayT = 0;                // seconds the way it has found still holds
    vec3 wayTo, wayAt;             // where it wants to be; the next corner on the way there
    struct Did { Act act = Act::Count; double at = -1e3; };
    struct Sight { int id = -1; double at = -1e3; };
    struct Been { vec3 p; double at = 0; };
    struct Spoke { Topic t = Topic::Count; double at = 0; };
    std::array<Did, 10> did;       // its last gestures, what it has looked at, where it has been, what it has said
    std::array<Sight, 6> sights;
    std::array<Been, 5> been;
    std::array<Spoke, 8> spoke;
    double fought = -1e3, argued = -1e3;
    double shifted = 0;            // when it last moved its weight
    float idle = 1;                // seconds to the next small movement
    int rank = 0;                  // of what it is saying now
    float cutT = 0;                // seconds before a scream may break off its own words again
    float breath = 0;              // seconds before it says the next thing
    float mute = 0;                // has nothing more to say of its own accord
    int nextClip = -1;             // the second half of a sentence that began with a name
    float nextGain = 0, turnT = 0;
    float freed = 0;               // how far its hands have been worked off the needles, 0..1
    int spooked = 0;               // fellows it has seen vanish in the machine
    // ---- before the inspector's eyes
    uint8_t step = 0;              // the last thing he did with it (Step)
    float wise = 0;                // how well it has read the order in which he does things, 0..1
    float braced = 0;              // ready for what comes next
    float sly = 0;                 // hides a flaw behind its hand and smiles
    bool faked = false;            // the figure beside it is not the true one
    float tellT = 0;               // until it has something to say about itself or its neighbour; 0: has not thought about it yet
    bool heard = false;            // the visitor has had its answer
    bool pinned = false;           // stuck to the board with four needles
    float pinT = 99;               // since when
    float gloat = 0, guilt = 0;    // what it has just done to another still shows
    float corpseT = 0, wriggle = 0;
    float lodged = 0;              // its blade is stuck in somebody: seconds of pulling
    vec3 lodgedAt;
    Tale tale;
    int item = -1;                 // what it holds in its hand (Thing::id)
    int lastHaul = -1, load = -1;   // the bale it carries in both arms
    float strawT = 0;              // for so long it looks at nobody's straw
    float belly = 0, bladder = 0;  // full of fruit; and of drink
    float burn = 0, burnT = 0, burnWay = 0;        // how scorched it is
    float grabT[2] = {};           // somebody has hold of that arm
    float wants_ = 0, spill = 0, kinT = 0;         // a fruit held out to it; a blow on a full belly; has just found a family
    uint8_t bind = 0;              // what keeps it where it is: 1 needles 2 ropes
    int gang = -1;                 // whom it follows; itself: the leader
    int ward = -1;                 // whom it protects for pay
    float wardT = 0;
    vec2 purse;                    // ml of white and black crumbs it carries
    int relic = 0;                 // a dead one's sleeve it keeps (Loose::id)
    bool bolted = false;           // ran away from the line
    vec3 regard;                   // what it has decided to look at
    float regardT = 0, waitT = 0, waitUp = 0;
    vec3 restP;                    // saved pose
    quat restQ;
    // this frame's picture
    EraserGpu g{};
    ArmGpu arms[2];
    vec3 upAxis{0, 1, 0};

    template <class A>
    void io(A& s) { s(e)(place)(slot)(visits)(passed)(escapee)(homeOwned)(will)(tale)(item)(gang)(purse)(relic)(bolted)(pinned)(reunion)(step)(wise)(restP)(restQ)(loss)(mate)(vow)(turf)(putty)(rag)(lore)(leads)(ammo)(loaded)(wants)(gifts)(gifted)(dying)(farewell)(belly)(bladder)(burn)(bind)(pacts)(ken); if constexpr (A::reading) { s(past); std::erase_if(past, [](const Moment& m) { return m.frames.empty() || m.frames[0].empty(); }); } else { std::vector<Moment> few; for (Moment& m : past) if (few.size() < 5) few.push_back(m); s(few); } }
};
struct Bit {                       // a severed part
    Severed s;
    int body = -1, tile = -1, id = 0;
    float days = 0, wet = 1;
    bool held = false;
    vec3 restP; quat restQ;
    template <class A>
    void io(A& a) { a(s)(id)(days)(restP)(restQ); }
};
struct Loose {                     // a sleeve without its owner
    Sleeve s;
    int body = -1, id = 0, owner = -1;
    int keeper = -1;               // somebody holds on to it
    uint64_t seed = 0;
    bool held = false;
    vec3 restP; quat restQ;
    template <class A>
    void io(A& a) { a(s)(id)(owner)(seed)(restP)(restQ); }
};
struct Thing {                     // toys and weapons
    enum Kind : uint8_t { Ball, Block, Eyeball, Putty, Gun, Needle, Blade, Lead, Bale, Mikan } kind = Ball;
    int id = 0, body = -1;
    int holder = -1, side = 0;     // an eraser's hand
    int owner = -1;                // lies on somebody's own patch of ground
    int rounds = 0;                // what is in the gun
    bool held = false;             // the inspector's
    float seed = 0, blood = 0;
    float away = 0;                // 1: stowed behind the sleeve
    vec3 restP; quat restQ;
    bool sharp() const { return kind >= Needle && kind <= Lead; }
    template <class A>
    void io(A& a) { a(kind)(id)(holder)(side)(owner)(rounds)(seed)(blood)(restP)(restQ); }
};
struct Cage {                      // the state of the glass house
    int level = 0;
    bool door = false, window = false, cloth = false;
    bool latched = true;           // shut and locked; otherwise it only looks shut
    float seat = 1;                // how far the lever has been pushed home
    float doorA = 0, windowA = 0, clothA = 0;      // how far they have swung, 0..1
    int owner[2] = {-1, -1};       // private rooms
    int hoarder = -1;              // who sits on the feeder
    template <class A>
    void io(A& a) { a(level)(door)(window)(cloth)(latched)(seat)(owner)(hoarder); }
};
struct Feeder {                    // white and black crumbs, handed out one mouthful at a time
    bool there = false;
    vec3 at;                       // the dish
    float *white = nullptr, *black = nullptr;
    float mix = 0.7f;              // share of white
    float wait = 0;
};
struct Fly {
    enum State : uint8_t { Roam, Land, Peck, Flee, Feign, Dead } state = Roam;
    vec3 p, v;
    quat q;
    vec3 goal;
    int prey = -1;
    vec3 perch;                    // rest-space point on the prey, mm
    float t = 0, hp = 1, wing = 0, size = 1;
    bool held = false;
    int sips = 0;                  // after two it has had enough and leaves
    float detour = 0;              // seconds it follows the pane before it tries again
    bool full = false, ill = false;                // ill: carries something
};
struct Crumbs { vec3 p; float ml = 0; bool black = false; int food = 0, owner = -1; };      // food 0 crumbs, 1 noodles, 2 drink; owner: somebody's store

// What one frame produces for the eyes, the ears and the hand.
struct Fx {
    std::vector<SoundReq> sounds;
    float buzz = 0;                // haptic strength wanted this frame
    int buzzKind = 0;              // 0 tick, 1 thud, 2 heavy
    std::vector<int> clearTiles;
    void play(Snd s, vec3 at, float gain = 1, float pitch = 1) { sounds.push_back({s, -1, at, gain, pitch, -1, 0, 0}); }
    void haptic(float s, int kind = 0) { if (s > buzz) buzz = s, buzzKind = kind; }
    void hush(int who) { sounds.push_back({Snd::Count, -2, {}, 0, 1, who, 0, 0}); }        // breaks off in the middle of the sentence
};
// Something the employer would object to.
struct Misdeed { int kind; float weight; vec3 at; };      // kind 0 cruelty, 1 killing, 2 theft, 3 filth, 4 waste

struct TilePool {                  // film tiles are shared by all sites
    int owner[BODY_TILES];
    uint32_t age[BODY_TILES] = {};
    uint32_t clock = 0;
    TilePool() { for (int& o : owner) o = 0; }
    int take(int id, Fx& fx);
    void drop(int tile) { if (tile >= 0) owner[tile] = 0; }
};

struct Hand {                      // the player's fingertip as the residents see it
    bool there = false;
    vec3 p;
    vec3 v;
    int holding = 0;               // id of what is held
    int tool = 0;                  // 0 bare 1 scissors 2 cloth 3 knife
};

// The small clear room for two stands on the desk, beside the jars.
const vec3 POD_AT{0.135f, -0.125f, 0.162f}, POD_H{0.052f, 0.046f, 0.044f};
constexpr int JUICE = -9;          // owner of a drop that is neither blood nor plain water

class Stage {
  public:
    int site = FACTORY;
    std::vector<std::unique_ptr<Actor>> actors;
    // deques, so that a reference to one of them survives when another is added
    std::deque<Bit> bits;
    std::deque<Loose> loose;
    std::deque<Fly> flies;
    std::deque<Crumbs> crumbs;
    std::deque<Thing> things;
    Cage cages[2];
    Cage& cage = cages[0];         // the big house
    Feeder feeders[2];
    Feeder& feeder = feeders[0];
    TankPlan second{};             // the small one beside it; w = 0: there is none
    bool podThere = false, podOpen = false;      // a clear little room for two; its door
    float podDoorA = 0, podLid = 0;
    vec3 podTo, podP, podV, podA;                // lifted and shaken by hand
    vec3 shakeTo, shakeP, shakeV, shakeA;        // the whole glass house, shoved about on its stand
    phys::World phys;
    Fluids fluids;
    std::vector<Misdeed> misdeeds;
    TilePool* tiles = nullptr;
    Rng rng;
    float age = 0;                 // 0 pristine .. 1 ruined
    float dark = 0;
    float time = 0;
    int day = 0;
    vec3 eye;
    int* nextId = nullptr;
    const audio::Bank* bank = nullptr;           // their voices; without them they only move their lips
    float wall = 0;                // what stands between them and the listener: 1 glass, 1.5 glass under a cloth
    // layout
    int belt = -1;                 // static index
    float beltSpeed = 0;
    vec3 exitDir;                  // where shipping lies, for longing looks
    vec3 lo, hi;                   // playable volume

    void build(int site);
    // The tank changes size with its level.
    void buildHome(int level, bool twin = false);
    // ---- recall.cpp: a whole life, and what it does
    static int pastOf(const mind::Memory& k);
    static int theirsOf(const mind::Trace& t);
    static int feltOf(const mind::Trace& t);
    static int lessonOf(const mind::Trace& t);
    int endOf(const Actor& a, const mind::Trace& t) const;
    float dearestBond(const Actor& a) const;
    bool opening(const Actor& me, const mind::Trace& t, Line& l) const;
    int story(const Actor& me, const Actor& you, Line& l);
    void handOn(Convo& c, Actor& by, Actor& to);
    void beware(Actor& a, int of, float faith);
    void recount(Convo& c, Actor& me, Actor& you, const Line& l, float warm);
    bool saying(Actor& a, Move k, int arg, float force, Fx& fx, int to = -1);      // a sentence by itself, outside a conversation
    void flashback(Actor& a, int i, Fx& fx);
    void lifelong(Actor& a, float dt, Fx& fx);
    int whereIs(const Actor& a) const;
    int placeName(vec3 p, int but) const;
    uint32_t now() const { return uint32_t(std::max(day, 0)) * 1000u + uint32_t(std::min(dayT_, 999.f)); }
    int handed = 0, lessons = 0, musings[3] = {}, uttered[int(Move::Count)] = {};      // for the tests
    float dayT_ = 0;                          // seconds since this day began
    int dayWas_ = -1;
    bool handSeen_ = false;
    vec3 handAt_;
    Actor* find(int id);
    const Actor* find(int id) const { return const_cast<Stage*>(this)->find(id); }
    Actor& spawn(std::unique_ptr<Actor> a, vec3 foot, float yaw, vec3 vel = {});
    std::unique_ptr<Actor> take(int id);        // removes it from this place
    void removeBody(int& body);
    void tick(float dt, const Hand& hand, Fx& fx, const std::function<float(int)>& voiceLevel);
    void draw(SceneView& v);
    void night(float whiteEach, float blackEach);

    // ---- things that can be done to an eraser
    void feel(Actor& a, mind::Stim s, float strength = 1, int source = -1, vec3 where = {}, mind::Part part = mind::P_CHEST);
    void tell(mind::Stim s, vec3 at, float radius, float strength, int except = -1, int source = -1);
    Loose* strip(Actor& a, Fx& fx, bool byForce);
    void dress(Actor& a, const Sleeve& s, Fx& fx);
    // Rest-space plane (mm). kind: 0 torn by hand, 1 scissors, 2 knife.
    bool sever(Actor& a, vec3 n, float d, int kind, Fx& fx);
    bool severArm(Actor& a, int side, float at, int kind, Fx& fx);
    void hurt(Actor& a, vec3 rest, float force, Fx& fx);      // a blow
    int press(vec3 at, vec2 half, float gap, float dt, Fx& fx);         // game/press.cpp
    std::vector<int> pressed;                                 // who is under it at the moment
    void stainAround(vec3 at, float r, int n);
    // ---- speech.cpp
    // Words and wordless sounds. `to`: whom it speaks to, who may answer. Returns the length in seconds.
    float say(Actor& a, Topic t, float force, Fx& fx, int to = -1);
    float cry(Actor& a, Voice v, float force, Fx& fx);
    float call(Actor& a, int name, Topic rest, float force, Fx& fx, int to = -1);      // begins with somebody's number, which is their name
    void hush(Actor& a, Fx& fx);
    void calm() { truce_ = 0; }
    // ---- pact.cpp: what has been agreed on
    Pact& pledge(Actor& by, Actor& to, Pact::Kind k, float secs, float ml = 0, int about = -1, int what = 0);
    Pact* pact(Actor& by, int to, Pact::Kind k);
    bool sworn(const Actor& by, int to, Pact::Kind k) const;
    void truce(Actor& a, Actor& b, float secs);
    void lend(Actor& from, Actor& to, float ml);              // from now on that much is owed
    float repay(Actor& by, Actor& to, Fx& fx);
    void settled(Actor& by, Actor& to, const Pact& p, bool well, Fx& fx);
    float honest(const Actor& a, int to) const;
    bool bound(const Actor& a, const Actor& o) const;
    bool protects(const Actor& a, int id) const;
    bool owns(const Actor& a, vec3 p, float r = 0.055f) const;
    Actor* landlord(const Actor& a, vec3 p, float r = 0.055f);
    bool welcome(const Actor& guest, const Actor& owner) const;
    void cede(Actor& from, Actor& to, Fx& fx);
    void join(Actor& a, Actor& o);
    void pacts(Actor& a, float dt, Fx& fx);
    // what it knows, and what may therefore be said
    Convo* convoOf(int id);
    bool findFor(const Actor& me, int what, int who, vec3& at) const;
    Ken* ken(Actor& a, Ken::Kind k, int id, int what = 0);
    void learnt(Actor& a, Ken::Kind k, int id, int what, vec3 at, bool saw, int from);
    int knowing(const Actor& a, int news, int who) const;
    static int newsOf(mind::Stim s);
    void witness(Actor& a, float dt);
    bool exists(const Ken& e);
    int sourceOf(const Convo& c, const Actor& me) const;
    bool truth(const Actor& a, Topic t, int to = -1) const;
    bool holds(const Actor& a, Claim n, int to = -1) const;
    // trust
    void ties(Actor& a, float dt, Fx& fx);
    void tiesNight();
    void rise(Actor& a, Actor& o, Fx& fx);
    bool whole(const Actor& a, const Actor& o) const;
    int agreed[Pact::KINDS] = {}, kept[Pact::KINDS] = {}, broken[Pact::KINDS] = {}, woken = 0;      // (for the tests)
    // One conversation, line by line, without waiting for the voices (for the tests)
    Convo said(Actor& by, Actor& to, std::initializer_list<Line> lines, Fx& fx);
    Moment::Pose likeness(Actor& a) const;
    void remember(Actor& a, float dt);
    will::Stance stance(const Actor& a) const;            // what it is up to and how it feels: nothing it says may contradict that
    static bool fits(Topic t, will::Stance s);
    static Voice wordless(will::Stance s);
    static int nameIndex(int id) { return (id * 97 + 13) % 320; }      // which of the recorded numbers is its own
    static Topic aboutWhat(mind::Stim what);              // "…he hits people", "…he takes things"
    std::function<void(const Actor&, const Actor&, const Line&)> onLine;      // to read along
    int focus = -1;                                       // the one the player is looking at: it is heard, the others murmur
    void kill(Actor& a, Fx& fx);
    void putAt(Actor& a, vec3 foot, float yaw);               // stands it down
    vec3 foot(const Actor& a) const;
    vec3 shoulder(const Actor& a) const { return foot(a) + a.upAxis * 0.045f; }
    vec3 restToWorld(const Actor& a, vec3 mm) const;
    vec3 worldToRest(const Actor& a, vec3 w) const;
    phys::Box boxOf(const Actor& a) const;
    vec3 sorest(const Actor& a) const;        // the worst wound, rest space
    float filthAt(vec3 p) const;
    void settle();                 // stores poses before saving
    void restore();                // rebuilds bodies after loading
    void refit(Actor& a);          // body shape after a loss
    void repaint(Actor& a, Fx& fx);     // blood and dirt on a skin whose picture was lost

    // ---- the glass house
    const TankPlan& plan(int h = 0) const { return h == 1 ? second : tankPlan(cage.level); }
    // which of the two houses that is in; -1: neither
    int houseOf(vec3 p) const { return site != HOME ? 0 : plan().inside(p) ? 0 : second.w > 0 && second.inside(p) ? 1 : -1; }
    bool inPod(vec3 p, float slack = 0.004f) const;
    const phys::Box podBox() const;
    void podTick(float dt, Fx& fx);
    void scorch(Actor& a, float heat, float dt, Fx& fx);      // tied to the heater
    void baleGone(Thing& t, int thief, vec3 at, Fx& fx);      // -1: the inspector has taken it
    void mikanGone(Actor& a, vec3 at, Fx& fx);
    const TankPlan& planAt(vec3 p) const { return plan(houseOf(p) == 1); }
    Cage& cageAt(vec3 p) { return cages[houseOf(p) == 1]; }
    const Cage& cageAt(vec3 p) const { return cages[houseOf(p) == 1]; }
    Feeder& feederAt(vec3 p) { return feeders[houseOf(p) == 1]; }
    const Feeder& feederAt(vec3 p) const { return feeders[houseOf(p) == 1]; }
    int storeyOf(vec3 p) const;               // -1: outside, on the desk
    float way(vec3 a, vec3 b) const;          // metres to crawl and climb; 9: no way there
    void openDoor(bool open, Fx& fx, int h = 0);
    void openWindow(bool open, Fx& fx, int h = 0);
    void cover(bool on, Fx& fx, int h = 0);
    void tapGlass(vec3 at, float force, Fx& fx);
    vec3 swayed(vec3 p) const { return p + shakeP * (site == HOME && plan().inside(p, 0.02f) ? 1.f : 0.f) + (inPod(p, 0.006f) ? podP : vec3{}); }
    Thing& put(Thing::Kind k, vec3 at, vec3 vel = {});
    Thing* thing(int id);
    void letGo(Actor& a);                     // off the ladder, out of the helper's hands
    void stopGait(Actor& a);
    void knock(Actor& a, vec3 impulse, vec3 at, float daze);      // a push it did not see coming
    vec3 refuge(const Actor& a, vec3 from) const;                 // the best place to be, away from there
    void dropItem(Actor& a, vec3 vel = {});
    void stab(Actor& a, Actor& victim, Fx& fx);
    vec3 menace;                              // something that takes everybody it reaches
    float menaceR = 0;
    float boltT = 0;                          // seconds until somebody else on the line may dare to run
    float boxLid = 0;                         // 0 open .. 1 shut
    vec3 boxAt;                               // where the open carton stands; boxR 0: none
    float boxR = 0;
    vec3 boxFront, boxUp{0, 1, 0};            // the ground before its open side; which way the opening looks
    bool boxOpenSide(vec3 p) const { return dot(p - boxAt, boxUp) > 0; }      // from behind there is only cardboard
    int boarding = -1;                        // has just climbed in by itself
    vec3 lens;                                // what the player looks at
    int deaths = 0;                           // since somebody last counted
    int counts[will::DEED_COUNT] = {}, came[will::DEED_COUNT][2] = {};        // begun; ended badly, ended well (for the tests)

    // Nearest thing under a ray; kinds: 1 eraser, 2 piece, 3 sleeve, 4 fly, 10 toy or weapon
    struct Pick { int kind = 0, id = 0; float t = 1e9f; vec3 p; };
    Pick pick(vec3 o, vec3 d, float slack, const std::function<bool(vec3)>& ok = {}) const;      // ok: whether a point can be reached at all
    Bit* bit(int id);
    Loose* looseSleeve(int id);

    template <class A>
    void io(A& a) { a(site)(actors)(bits)(loose)(crumbs)(things)(cages[0])(cages[1])(podOpen)(age)(day)(rng)(fluids.patches); }

    std::map<int, float> eatenWhite, eatenBlack, eatenJunk;      // ml today, by id

  private:
    struct Later { float t; int to; mind::Event ev; };
    std::vector<Later> later_;
    struct Answer { float t; int who, to; Topic topic; float force; float late = 0; };
    std::vector<Answer> answers_;
    float lately_[size_t(Topic::Count)] = {};         // seconds for which nobody else brings this up again
    float voicesUp_ = 0;                              // how many are speaking, smoothed
    float chatter_ = 1;                               // small talk the room can bear at the moment: one line, then a while of nothing
    float quiet_ = 0;                                 // seconds until somebody may bring up something new
    bool mayTalk(Actor& a, Topic t, float force);
    // One of them speaks at a time, and to the end. rank: 0 a noise, 1 words, 2 a cry, 3 a scream, 4 the last one
    bool hasFloor(const Actor& a, int rank) const;
    void speech(Actor& a, float dt, Fx& fx);          // what it says keeps to what it does
    float voice(Actor& a, int clip, float gain, Fx& fx);
    int nameClip(const Actor& a, int name) const;
    std::vector<Target> targets_;
    void impacts(Fx& fx);
    // One touch is one blow, however many corners and substeps it takes: who has been touching whom, how hard, and since when.
    struct Brush { int a, b; double at; float speed; };
    std::vector<Brush> brushes_;
    // ---- society.cpp
    // ---- dialogue.cpp
    std::vector<Convo> convos_;
    float peace_ = 0;                         // seconds before anybody starts another conversation
    bool converse(Actor& a, Actor& o, int aim, Fx& fx);
    void part(Convo& c, float outcome);
    void dialogue(float dt, Fx& fx);
    bool sayable(const Actor& by, const Line& l) const;
    int tale(const Actor& me, const Actor& you);
    std::vector<int> told_;                           // what they have gone over lately
    bool purpose(Convo& c, Actor& me, Actor& you);
    void reply(Convo& c, Actor& me, Actor& you, const Line& l);
    void utter(Convo& c, Actor& a, Actor& o, const Line& l, Fx& fx);
    void heard(Convo& c, Actor& by, Actor& to, const Line& l, Fx& fx);
    void finale(Convo& c, Actor& a, Actor& b, Fx& fx);
    int placeOf(vec3 p, const Actor& me) const;
    bool feasible(Actor& a, Actor& o, int plan, int& who);
    float keen(const Actor& a, const Actor& with, int plan, int who, int& why) const;
    void together(Actor& a, Actor& o, int plan, int who, Fx& fx);
    bool has(const Actor& a, int good);
    int covets(const Actor& a, const Actor& o);
    void handOver(Actor& from, Actor& to, int good, Fx& fx);
    float opinion(const Actor& a, int view) const;
    void society(Actor& a, float dt, Fx& fx);
    void offers(Actor& a, std::vector<will::Offer>& out);
    bool propose(Actor& a, std::vector<will::Offer>& out, will::Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0);
    void pursue(Actor& a, float dt, Fx& fx);
    float pay(Actor& from, Actor& to, float black);           // crumbs change hands
    // ---- deeds.cpp: a life of its own, first aid, friends, enemies, the dead
    void prospects(Actor& a, std::vector<will::Offer>& out);
    void errand(Actor& a, Actor* o, vec3 at, float dt, Fx& fx);
    void comrade(Actor& a, Actor* o, vec3 at, float dt, Fx& fx);         // bonds.cpp
    Act fitting(const Actor& a, std::initializer_list<Act> l);      // which of these would this one do, here and now?
    Act fitting(const Actor& a, const std::vector<std::pair<Act, float>>& l);
    bool attention(Actor& a, vec3& at);
    int fresh(const Actor& a, int kind, int id, int to = -1);
    std::vector<int> heard_;
    double lived_ = 1, truce_ = 0;                            // until then nobody begins another fight
    bool rested(const Actor& a) const;
    void part(Actor& a, Actor& o, Fx& fx);
    bool strikes(const Actor& a, const Actor& o);             // would it come to blows between these two, now?
    void fidget(Actor& a, Fx& fx);                            // nobody stands like a post
    vec3 spot(const Actor& a, float near, float far);         // somewhere it could go
    vec3 curio(const Actor& a, int& what);                    // something worth a closer look
    bool seen(const Actor& by, vec3 p) const;                 // lies before its open eyes
    float bond(const Actor& a, int id) const;
    Actor* dearest(const Actor& a, float least);
    int following(const Actor& leader) const;
    Actor* victimOf(const Actor& a);                          // whom it is attacking right now
    void aftermath(Actor& winner, Actor& loser, Fx& fx);
    void queue(Actor& a, will::Deed d, int who = -1, int thg = -1, bool first = false, vec3 at = {}, float reach = 1);
    void eyeOut(Actor& a, Actor& by, int side, Fx& fx);
    bool aid(Actor& a, Actor& o, float dt, Fx& fx);           // the steps of tearing off a strip and tying it round; true: done
    void shoot(Actor& a, Actor& o, Fx& fx);
    // ---- comfort.cpp
    void sweets(Actor& a, std::vector<will::Offer>& out);
    // game/feud.cpp
    float heat(const Actor& a, const Actor& o) const;        // how far a quarrel between them has got, 0..1
    void warm(Actor& a, Actor& o, float by);
    bool inflamed(const Actor& a, const Actor& o);
    bool savage(Actor& a, const Actor& o);
    bool feud(Actor& a, Actor* o, float dt, Fx& fx);
    void rip(Actor& v, int by, Fx& fx);
    bool tearOut(Actor& v, Actor& by, float rad, Fx& fx);
    void rend(Actor& a, Actor& o, int nth, Fx& fx);
    void boxLife(Actor& a, float dt, Fx& fx);                // game/boxlife.cpp
    bool treat(Actor& a, Actor* o, float dt, Fx& fx);         // true: the deed was one of these
    void cosy(Actor& a, float dt, Fx& fx);
    void spew(Actor& a, float how, Fx& fx);
    void podStatics();
    Thing* nestOf(const Actor& a);
    int podDoor_ = -1;
    // ---- bonds.cpp
    void bereave(Actor& dead, int killer);
    void grieve(Actor& a, float dt, Fx& fx);                  // what the loss makes of it
    void passing(Actor& a, float dt, Fx& fx);                 // bleeding to death: the last minute
    void closer(Actor& a, Actor& o, float by);                // friendship, both ways
    bool travel(Actor& a, vec3 goal, float reach, float dt, Fx& fx, float haste);
    void crawl(Actor& a, vec3 goal, float dt, float haste, Fx& fx);
    // ---- gait.cpp
    bool corner(const Actor& a, int side) const;             // that lower corner is still there
    int corners(const Actor& a) const;
    struct Pitfall { vec3 at; float r; };                    // where falling in is the end of somebody, and they know it
    int pitfalls(vec3 from, Pitfall* out) const;
    void mood(Actor& a, Anim::In& in);
    float vim(const Actor& a) const;                         // strength at this moment, about 1
    bool able(const Actor& a) const;                         // could stand
    vec3 carried(const Actor& a) const;
    float headroom(const Actor& a) const;
    bool open(const Actor& a, vec3 dir, float dist) const;
    vec3 steer(Actor& a, vec3 via, int target, float dt);          // game/way.cpp
    void stride(Actor& a, vec3 goal, float dt, float haste, Fx& fx, bool still);
    void leap(Actor& a, vec3 goal, float haste, float strong);
    void rise(Actor& a, Fx& fx);
    void lower(Actor& a);
    void roam(Actor& a, vec3 via, float haste, float dt, Fx& fx, int target);
    bool faces(Actor& a, vec3 p, float dt, Fx& fx);
    void gait(Actor& a, float dt, Fx& fx);
    void throes(Actor& a, float dt, Fx& fx);               // a body in unbearable pain
    void guided(Actor& a, float dt, Fx& fx);
    float might(const Actor& a) const;
    float chance(const Actor& a, const Actor& o) const;
    bool talk(Actor& a, Topic t, float force, Fx& fx, int to = -1);
    void act(Actor& a, Act k, vec3 at, float urge, float secs);
    bool strikes(Actor& a, Actor& foe, float dt, bool blade, Fx& fx);      // one more blow if it is time; true: it landed
    void yield(Actor& loser, Actor& winner, Fx& fx);
    bool beaten(const Actor& a) const;
    void bite(Actor& a, Crumbs& k, Fx& fx);
    void shaking(float dt, Fx& fx);
    void belongings(float dt);                // things and relics follow the hands that hold them
    int doorStatic_[2] = {-1, -1}, roofStatic_[2] = {-1, -1};
    std::vector<will::Offer> menu_;
    bool threat_ = false;                     // the hand means something: armed, lashing out, or it has just done harm
    float harm_ = 0;                          // how fresh its last cruelty is
    int culprit_ = -1;                        // which of them is wielding the blade; -1: the inspector
    Hand hand_;
    void perceive(Actor& a, float dt, const Hand& hand, Fx& fx);
    void bleeding(Actor& a, float dt, Fx& fx);
    void flyTick(Fly& f, float dt, const Hand& hand, Fx& fx);
    void addStatic(vec3 c, vec3 h, phys::Material m, int id, float yaw = 0);
    void transform(Actor& a);
    float nextFly_ = 6;
};
