// A place where erasers live: the factory line, the disposal pit, the tank at home.
// Owns the bodies, the liquids, the flies and everything that happens among the residents.
#pragma once
#include <functional>
#include <map>
#include <memory>

#include "audio/bank.h"
#include "audio/sounds.h"
#include "sim/anim.h"
#include "sim/fluids.h"

enum Site : int { FACTORY = 0, PIT = 1, HOME = 2 };
enum StaticId : int { ST_FLOOR = 1, ST_WALL, ST_BELT, ST_TABLE, ST_THROW_FLOOR, ST_THROW_WALL, ST_TRAY, ST_BIN, ST_PRESS, ST_LIFT, ST_DESK, ST_PAPER, ST_FEEDER };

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
    vec3 restP;                    // saved pose
    quat restQ;
    // this frame's picture
    EraserGpu g{};
    ArmGpu arms[2];
    vec3 upAxis{0, 1, 0};

    template <class A>
    void io(A& s) { s(e)(place)(slot)(visits)(passed)(escapee)(homeOwned)(restP)(restQ); }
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
    uint64_t seed = 0;
    bool held = false;
    vec3 restP; quat restQ;
    template <class A>
    void io(A& a) { a(s)(id)(owner)(seed)(restP)(restQ); }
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
    void buildHome(int level);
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
    vec3 restToWorld(const Actor& a, vec3 mm) const;
    vec3 worldToRest(const Actor& a, vec3 w) const;
    phys::Box boxOf(const Actor& a) const;
    float filthAt(vec3 p) const;
    void settle();                 // stores poses before saving
    void restore();                // rebuilds bodies after loading
    void refit(Actor& a);          // body shape after a loss
    void repaint(Actor& a, Fx& fx);     // blood and dirt on a skin whose picture was lost

    // Nearest thing under a ray; kinds: 1 eraser, 2 piece, 3 sleeve, 4 fly
    struct Pick { int kind = 0, id = 0; float t = 1e9f; vec3 p; };
    Pick pick(vec3 o, vec3 d, float slack) const;
    Bit* bit(int id);
    Loose* looseSleeve(int id);

    template <class A>
    void io(A& a) { a(site)(actors)(bits)(loose)(crumbs)(age)(day)(rng)(fluids.patches); }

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
    void society(Actor& a, float dt, Fx& fx);
    void perceive(Actor& a, float dt, const Hand& hand, Fx& fx);
    void bleeding(Actor& a, float dt, Fx& fx);
    void flyTick(Fly& f, float dt, const Hand& hand, Fx& fx);
    void addStatic(vec3 c, vec3 h, phys::Material m, int id, float yaw = 0);
    void transform(Actor& a);
    float nextFly_ = 6;
};
