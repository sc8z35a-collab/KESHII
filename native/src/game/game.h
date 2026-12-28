// The game: one inspector, a line, a pit, a flat with a tank. Rules live in rules.h, minds in sim/.
#pragma once
#include "game/icons.h"
#include "game/stage.h"

enum class Phase : uint8_t { Title, Work, Result, Phone, Home, Hospital };
enum class View : uint8_t { Inspect, Pack, Pit, Tank, Desk };
enum ToolId : int { T_HAND, T_SCISSORS, T_CLOTH, T_KNIFE };

struct Touch {
    enum Role : uint8_t { Idle, Button, Grab, Second, Look, Tool, Air };
    int id = -1;
    Role role = Idle;
    int button = 0;
    vec2 p, p0, last, v;           // in screen heights: y 0..1 downward, x 0..aspect
    float t = 0, travel = 0;
    bool fresh = false;
};

// Everything between the stand and the curtain.
struct Carton {
    float lid = 0;                 // 0 open .. 1 shut
    bool shutting = false;
    float tape = 0;                // 0..1 pulled across
    float label = 0;               // stamp animation, 0..1
    float slide = 0;               // new flat carton arriving, 1 -> 0
};
struct Parcel {
    std::vector<std::unique_ptr<Actor>> in;
    float s = 0;                   // way travelled: 0 stand, 1 on the rollers, 2 behind the curtain
    float wait = 6;                // seconds on the rollers
    float whole = 1;               // how much of the cardboard is still holding
    float bulge = 0, bulgeTo = 0, shake = 0, knock = 1;
    vec2 at;
    bool calm = false;
    float score = 0;
    bool bad = false;
    template <class A>
    void io(A& a) { a(in)(s)(wait)(whole)(score)(bad); }
};

struct Tally {                     // one day's books
    int boxes = 0, bad = 0, cruelty = 0, theft = 0, filth = 0, good = 0;
    int pay = 0, extra = 0, fines = 0, raise = 0;
    template <class A>
    void io(A& a) { a(boxes)(bad)(cruelty)(theft)(filth)(good)(pay)(extra)(fines)(raise); }
};

struct Held {
    int kind = 0;                  // Stage::Pick kinds, plus 5 white crumbs 6 black crumbs 7 noodles 8 drink 9 new sleeve
    int id = 0;
    int touch = -1, second = -1;
    float dist = 0.4f, t = 0, yaw = 0, roll = 0;
    vec3 grip, at, vel;
    // two fingers
    vec2 a0, b0;
    float gap0 = 0, force = 0, pullT = 0, peak = 0, creak = 0;
    bool coat = false, low = false;
    float rub = 0, edge = 0;
    int pattern = -1;
    float ml = 0;
};

struct Quad;

class Game {
  public:
    // ---- platform side
    void init(class Renderer* r);
    void resize(float w, float h) { pw = w, ph = h; }
    void touch(int id, int phase, float x, float y);       // phase 0 down 1 move 2 up 3 cancel; pixels
    void frame(float dt, SceneView& v, Fx& fx, const std::function<float(int)>& voiceLevel);
    void back();                                           // system gesture
    void pause();                                          // leaving the foreground: everything is stored
    bool save();
    bool load();
    void newGame();

    float loops[int(Loop::Count)] = {};
    vec3 ear, earRight{1, 0, 0};
    bool soundOn = true, buzzOn = true;

    // ---- stored
    int money = rules::START_MONEY, day = 0, wage = rules::PAY_START, extraTally = 0;
    float food = 70, drink = 70;
    int house = 0;
    bool feeder = false;
    float feederWhite = 0, feederBlack = 0, jarWhite = 0, jarBlack = 0;
    int noodles = 0, drinks = 0;
    std::vector<int> coats;                                // sleeves bought, by pattern
    std::vector<std::unique_ptr<Actor>> pocket, back_;     // stolen today; on their way back from the pit
    std::vector<Parcel> parcels;
    Tally tally;
    float suspicion = 0;
    uint32_t taught = 0;                                   // gestures already learned
    Phase phase = Phase::Title, resume = Phase::Work;
    int nextId = 1;
    float clock = 0;                                       // seconds into the shift
    Stage factory, pit, home;
    Rng rng;

    // ---- the moment
    float pw = 2772, ph = 1280;
    View view = View::Inspect;
    Camera cam;
    TilePool tiles;
    std::vector<Touch> touches;
    int tool = T_HAND;
    Held held;
    Carton carton;
    float phaseT = 0, viewT = 0, fade = 1, fadeTo = 0;
    bool paused = false;
    Renderer* R = nullptr;

    Stage& stage() { return view == View::Pit ? pit : view == View::Tank || view == View::Desk ? home : factory; }
    void go(Phase p);
    void go(View v);
    void ray(vec2 p, vec3& o, vec3& d) const;
    bool project(vec3 w, vec2& p) const;                   // screen heights
    float aspect() const { return pw / ph; }
    vec3 slotFoot(int i) const;                            // pass tray
    vec3 boxSlot(int i, quat& q) const;                    // carton on the stand
    int packed() const;
    float standBox(vec3 local, vec3& w) const;

    template <class A>
    void io(A& a);

    struct Region { int id; float x, y, w, h; };           // active buttons, points (height 1080)
    std::vector<Region> regions;
    int buttonAt(vec2 p) const;

  private:
    // flow.cpp
    void press(int id);
    void enterWork(bool fresh);
    void finishShift();
    void closeBooks();
    void sleep();
    void arrivals();
    void directCamera(float dt);
    void gestures(float dt, Fx& fx);
    void compose(SceneView& v, float dt, Fx& fx);
    void mix(float dt);
    void films(bool store);
    // shift.cpp
    void shift(float dt, Fx& fx);
    void line(float dt, Fx& fx);
    void packing(float dt, Fx& fx);
    void rollers(float dt, Fx& fx);
    void watchers(float dt, Fx& fx);
    void squatters(float dt, Fx& fx);
    void pitWork(float dt, Fx& fx);
    void burst(Parcel& p, Fx& fx);
    void intoPit(std::unique_ptr<Actor> a, bool chute);
    // hands.cpp
    void grab(Touch& t, const Stage::Pick& k, Fx& fx);
    void carry(float dt, Fx& fx);
    void twoFingers(float dt, Fx& fx);
    void release(Touch& t, Fx& fx);
    void letGo(vec3 vel, Fx& fx);
    void useTool(Touch& t, float dt, Fx& fx);
    void rubbing(float dt, Fx& fx);
    void stroke(Touch& t, float dt, Fx& fx);
    float reachFor(vec2 p, float grip, int& zone) const;
    int zoneOf(vec3 w) const;
    // living.cpp
    void homeTick(float dt, Fx& fx);
    void drawHome(SceneView& v);
    // hud.cpp
    void hud(SceneView& v, float dt);
    void drawFactory(SceneView& v);
    void drawPit(SceneView& v);
    void drawTools(SceneView& v);
    void drawFlies(SceneView& v, Stage& s);
    void drawCrumbs(SceneView& v, Stage& s);
    PropDraw& prop(SceneView& v, int mesh, const mat4& m);

    std::vector<Touch> ended_;
    Hand hand_;
    vec3 handWas_;
    bool handThere_ = false;
    std::function<float(int)> level_;
    // camera
    float yaw_ = 0, pitch_ = 0, tan_ = 0.5f, orbit_ = 0.35f, tilt_ = -0.35f, dist_ = 0.62f, orbitV_ = 0, pan_ = 0, panY_ = 0, zoom_ = 1, focus_ = 0.5f, shake_ = 0;
    vec3 pos_{0, 0.2f, 0.47f};
    float pinch0_ = 0, zoom0_ = 1, edgeT_ = 0;
    // line
    float spawnT_ = 0, tableT_ = 0;
    int onTable_ = 0;
    float beltRun_ = 0;
    // machines in the pit
    float ram_ = 1, ramV_ = 0, press_ = 0, lift_ = 0, liftWait_ = 0;
    int inPress_ = 0, inLift_ = 0, liftState_ = 0;
    // watchers
    float bossWait_ = 90, bossT_ = -1, scold_ = 0, camYaw_ = 0, camPitch_ = 0.4f, flicker_ = 1, flickT_ = 8, hushT_ = 25, dread_ = 0;
    int scoldFine_ = 0, stepAt_ = 0;
    // tools
    vec3 toolAt_, toolDir_{0, 1, 0}, wipeLast_;
    float jaw_ = 0, clothWet_ = 0, clothBlood_ = 0, clothDirt_ = 0, toolShow_ = 0;
    bool cutting_ = false, wiping_ = false;
    int cutId_ = 0;
    vec2 cutIn_, cutOut_;
    // screens
    int cart_[6] = {};
    float moneyShown_ = 0, countT_ = 0, buyT_ = 0;
    int fineShown_ = 0;
    float hintT_ = 0, idleT_ = 0, hold_ = 0;
    int look_ = 0;                                         // eraser whose results are on show
    float lookT_ = 0;
    float eatT_ = 0;
    std::vector<Splat> owed_[3];                           // stains made while a place was out of sight
    bool filmReady_[3] = {};
    int meshes_[40];
    uint32_t uiTex_ = 0, pics_[8] = {};
    vec2 scrib_;
    struct Slide { int id; vec3 from, to; quat q0, q1; float t, dur; int then; };
    std::vector<Slide> slides_;
    void slideTo(Actor& a, vec3 foot, float yaw, float dur, int then);
    void slides(float dt, Fx& fx);
};
