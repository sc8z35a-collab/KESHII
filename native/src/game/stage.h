// A place where erasers live: the factory line, the disposal pit, the tank at home.
// Owns the bodies, the liquids, the flies and everything that happens among the residents.
#pragma once
#include <functional>
#include <map>
#include <memory>

#include "audio/bank.h"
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
struct Tale { mind::Stim what = mind::S_NONE; int about = -1; float charge = 0; int hops = 0; };      // hearsay; about -1: the inspector

struct Actor {
    Eraser e;
    Anim a;
    mind::Place place = mind::AT_BELT;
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
    float squash = 0;              // under the press, 0..1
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
    Tale tale;
    int item = -1;                 // what it holds in its hand (Thing::id)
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
    void io(A& s) { s(e)(place)(slot)(visits)(passed)(escapee)(homeOwned)(will)(tale)(item)(gang)(purse)(relic)(bolted)(pinned)(reunion)(step)(wise)(restP)(restQ); }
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
    enum Kind : uint8_t { Ball, Block, Needle, Blade } kind = Ball;
    int id = 0, body = -1;
    int holder = -1, side = 0;     // an eraser's hand
    bool held = false;             // the inspector's
    float seed = 0, blood = 0;
    vec3 restP; quat restQ;
    bool sharp() const { return kind >= Needle; }
    template <class A>
    void io(A& a) { a(kind)(id)(holder)(side)(seed)(blood)(restP)(restQ); }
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
};
struct Crumbs { vec3 p; float ml = 0; bool black = false; int food = 0; };      // food 0 crumbs, 1 noodles, 2 drink

// What one frame produces for the eyes, the ears and the hand.
struct Fx {
    std::vector<SoundReq> sounds;
    float buzz = 0;                // haptic strength wanted this frame
    int buzzKind = 0;              // 0 tick, 1 thud, 2 heavy
    std::vector<int> clearTiles;
    void play(Snd s, vec3 at, float gain = 1, float pitch = 1) { sounds.push_back({s, -1, at, gain, pitch, -1, 0, 0}); }
    void haptic(float s, int kind = 0) { if (s > buzz) buzz = s, buzzKind = kind; }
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

class Stage {
  public:
    int site = FACTORY;
    std::vector<std::unique_ptr<Actor>> actors;
    std::vector<Bit> bits;
    std::vector<Loose> loose;
    std::vector<Fly> flies;
    std::vector<Crumbs> crumbs;
    std::vector<Thing> things;
    Cage cages[2];
    Cage& cage = cages[0];         // the big house
    Feeder feeders[2];
    Feeder& feeder = feeders[0];
    TankPlan second{};             // the small one beside it; w = 0: there is none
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
    Actor* find(int id);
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
    // Words and wordless sounds. `to`: whom it speaks to, who may answer. Returns the length in seconds.
    float say(Actor& a, Topic t, float force, Fx& fx, int to = -1);
    float cry(Actor& a, Voice v, float force, Fx& fx);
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
    const TankPlan& planAt(vec3 p) const { return plan(houseOf(p) == 1); }
    Cage& cageAt(vec3 p) { return cages[houseOf(p) == 1]; }
    const Cage& cageAt(vec3 p) const { return cages[houseOf(p) == 1]; }
    Feeder& feederAt(vec3 p) { return feeders[houseOf(p) == 1]; }
    int storeyOf(vec3 p) const;               // -1: outside, on the desk
    float way(vec3 a, vec3 b) const;          // metres to crawl and climb; 9: no way there
    void openDoor(bool open, Fx& fx, int h = 0);
    void openWindow(bool open, Fx& fx, int h = 0);
    void cover(bool on, Fx& fx, int h = 0);
    void tapGlass(vec3 at, float force, Fx& fx);
    vec3 swayed(vec3 p) const { return p + shakeP * (site == HOME && plan().inside(p, 0.02f) ? 1.f : 0.f); }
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
    int deaths = 0;                           // since somebody last counted
    int counts[will::DEED_COUNT] = {}, came[will::DEED_COUNT][2] = {};        // begun; ended badly, ended well (for the tests)

    // Nearest thing under a ray; kinds: 1 eraser, 2 piece, 3 sleeve, 4 fly, 10 toy or weapon
    struct Pick { int kind = 0, id = 0; float t = 1e9f; vec3 p; };
    Pick pick(vec3 o, vec3 d, float slack, const std::function<bool(vec3)>& ok = {}) const;      // ok: whether a point can be reached at all
    Bit* bit(int id);
    Loose* looseSleeve(int id);

    template <class A>
    void io(A& a) { a(site)(actors)(bits)(loose)(crumbs)(things)(cages[0])(cages[1])(age)(day)(rng)(fluids.patches); }

    std::map<int, float> eatenWhite, eatenBlack;      // ml today, by id

  private:
    struct Later { float t; int to; mind::Event ev; };
    std::vector<Later> later_;
    struct Answer { float t; int who, to; Topic topic; float force; };
    std::vector<Answer> answers_;
    float lately_[size_t(Topic::Count)] = {};         // seconds for which nobody else brings this up again
    float voicesUp_ = 0;                              // how many are speaking, smoothed
    bool mayTalk(const Actor& a, Topic t, float force);
    void voice(Actor& a, int clip, float gain, Fx& fx);
    std::vector<Target> targets_;
    void impacts(Fx& fx);
    // ---- society.cpp
    void society(Actor& a, float dt, Fx& fx);
    void offers(Actor& a, std::vector<will::Offer>& out);
    void pursue(Actor& a, float dt, Fx& fx);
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
    vec3 around(const Actor& a, vec3 via, int target) const;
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
    int culprit_ = -1;                        // which of them is wielding the blade; -1: the inspector
    Hand hand_;
    void perceive(Actor& a, float dt, const Hand& hand, Fx& fx);
    void bleeding(Actor& a, float dt, Fx& fx);
    void flyTick(Fly& f, float dt, const Hand& hand, Fx& fx);
    void addStatic(vec3 c, vec3 h, phys::Material m, int id, float yaw = 0);
    void transform(Actor& a);
    float nextFly_ = 6;
};
