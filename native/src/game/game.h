// The game: one inspector, a line, a pit, a room with a tank. Rules live in rules.h, minds in sim/.
#pragma once
#include "audio/mixer.h"
#include "game/icons.h"
#include "game/stage.h"

enum class Phase : uint8_t { Work, Result, Phone, Home, Hospital };
enum class View : uint8_t { Inspect, Pack, Pit, Tank, Desk };
enum ToolId : int { T_HAND, T_SCISSORS, T_CLOTH, T_KNIFE };
enum Btn : int {
    B_NONE, B_RESTART = 2, B_PAUSE, B_RESUME, B_SOUND, B_BUZZ, B_INSPECT, B_PACK, B_BELOW, B_SCISSORS, B_CLOTH, B_KNIFE, B_POCKET, B_FINISH, B_NEXT,
    B_BUY, B_EAT, B_SIP, B_SLEEP, B_SHOP, B_DESK, B_COATS, B_JAR_WHITE, B_JAR_BLACK, B_PLUS = 40, B_MINUS = 60
};
// Where the finger points while something is held.
enum Zone : int { Z_AIR, Z_TABLE, Z_TRAY, Z_CHUTE, Z_SCRAP, Z_CARTON, Z_PRESS, Z_LIFT, Z_TANK, Z_PAPER, Z_FEEDER, Z_JAR, Z_POCKET };
// Things that react to a finger without being picked up.
enum Spot : int { P_NONE, P_LID, P_TAPE, P_RAM, P_PARCEL };

struct Touch {
    enum Role : uint8_t { Idle, Button, Grab, Second, Look, Tool, Part };
    int id = -1;
    Role role = Idle;
    int button = 0, part = 0;
    vec2 p, p0, last, v;           // in screen heights: y 0..1 downward, x 0..aspect
    float t = 0, travel = 0;
    bool fresh = true, up = false, lost = false, lifted = false;
    int kind = 0, target = 0;      // what it came down on (Stage::Pick)
    vec3 hit;
};

struct Carton {                    // the open one on the stand
    float lid = 0, tape = 0, label = 0;
    float arrive = 1;              // a new flat one slides in, 0..1
    bool shut = false, sealed = false;
    template <class A> void io(A& a) { a(lid)(tape)(label)(shut)(sealed); }
};
struct Parcel {                    // sealed, on its way out
    std::vector<std::unique_ptr<Actor>> in;
    float s = 0;                   // way travelled: 0 stand, 1 on the rollers, 2 behind the curtain
    float wait = 6;                // seconds it stands on the rollers
    float whole = 1;               // how much of the cardboard is still holding
    float bulge = 0, bulgeTo = 0, shake = 0, knock = 2;
    vec2 at;
    bool wild = false, counted = false, bad = false;
    float seed = 0;
    template <class A> void io(A& a) { a(in)(s)(wait)(whole)(wild)(counted)(bad)(seed); }
};
struct Tally {                     // one day's books
    int boxes = 0, bad = 0, recycled = 0, returned = 0;
    int pay = 0, extra = 0, fineBox = 0, fineCruelty = 0, fineTheft = 0, fineFilth = 0, raise = 0;
    int fines() const { return fineBox + fineCruelty + fineTheft + fineFilth; }
};

struct Held {
    enum Mode : uint8_t { None, Coat, Pull, Arm, Stroke };
    int kind = 0;                  // Stage::Pick kinds, then 5 white crumbs 6 black crumbs 7 noodles 8 drink 9 new sleeve
    int id = 0, finger = -1, second = -1;
    int zone = 0, pattern = -1;
    float dist = 0.3f, t = 0, ml = 0;
    vec3 at, vel, grip;
    quat q;
    float close = 0;               // 0 carried .. 1 examined with both hands
    float raise = 0;               // held above the heads of those below
    // the other hand
    Mode mode = None;
    int side = 0;
    vec2 b0, axis;
    float gap0 = 0, gap = 0, force = 0, holdT = 0, breakT = 0, creakT = 0, feelT = 0, jerk = 0;
    // scrubbing back and forth
    float rub = 0, turnT = 0, shakeT = 0;
    vec2 dir;
    int turns = 0;
};

enum MeshId : int {
    M_CARTON, M_LID, M_TAPE, M_LABEL, M_SCISSOR_A, M_SCISSOR_B, M_KNIFE_, M_CLOTH, M_RAM, M_CAGE, M_FLY, M_WING, M_BIN, M_SHEET, M_HEAP, M_NOODLE, M_FEEDER, M_HOPPER, M_JAR, M_CAMERA, M_LED,
    M_CAMARM, M_ROD, M_SLAB, M_BLOCK, MESHES
};
enum ShopItem : int { I_NOODLE, I_DRINK, I_ERASER, I_SLEEVE, I_HOUSE, I_FEEDER };
constexpr int ITEMS = 6;

class Game {
  public:
    // ---- platform side
    void init(Renderer* r, uint64_t seed);
    void resize(float w, float h) { pw = w, ph = h; }
    void touch(int id, int phase, float x, float y);       // phase 0 down 1 move 2 up 3 cancel; pixels
    void frame(float dt, SceneView& v, Fx& fx, const std::function<float(int)>& voiceLevel);
    bool back();                                           // system gesture; false: leave the app
    void suspend();                                        // leaving the foreground: everything is stored
    bool save();
    bool load();
    void newGame();
    void begin();                                          // straight to where it was left, or to the first morning

    float loops[int(Loop::Count)] = {};
    vec3 ear, earRight{1, 0, 0};
    float muffle = 0;                                      // 0 open air .. 1 behind walls
    audio::Bank bank;
    audio::Scene hearing() const;                          // what the mixer has to know about this moment
    bool soundOn = true, buzzOn = true;

    // ---- stored
    int money = rules::START_MONEY, day = 1, wage = rules::PAY_START, extraTally = 0;
    float food = 70, drink = 70;
    int house = 0;
    bool feeder = false;
    float feederWhite = 0, feederBlack = 0, jarWhite = 0, jarBlack = 0;
    int noodles = 0, drinks = 0;
    std::vector<int> coats;                                // sleeves bought, by pattern
    std::vector<std::unique_ptr<Actor>> pocket, returning; // stolen today; on their way back from the pit
    std::vector<Parcel> parcels;
    Tally tally;
    Carton carton;
    float suspicion = 0, clock = 0;                        // clock: seconds into the shift
    uint32_t taught = 0;                                   // gestures already learned
    int nextId = 1;
    Stage factory, pit, home;
    Rng rng;
    Phase phase = Phase::Work, saved = Phase::Work;
    bool started = false;                                  // there is a game to continue

    // ---- the moment
    float pw = 2772, ph = 1280;
    View view = View::Inspect;
    Camera cam;
    TilePool tiles;
    std::vector<Touch> touches;
    int tool = T_HAND;
    Held held;
    bool paused = false;
    struct { float fps = 0, gpu = 0, scale = 1; } speed;   // measured by the platform, shown small on the pause screen
    Renderer* R = nullptr;

    Stage& stage() { return view == View::Pit ? pit : view == View::Tank || view == View::Desk ? home : factory; }
    const Stage& stage() const { return const_cast<Game*>(this)->stage(); }
    float aspect() const { return pw / ph; }
    void ray(vec2 p, vec3& o, vec3& d) const;
    bool project(vec3 w, vec2& p) const;                   // screen heights
    Touch* finger(int id);
    int packed() const;
    int trayCount() const;
    bool settled() const { return !fading_ && fade_ < 0.05f; }
    vec3 trayFoot(int i) const;
    void boxSlot(int i, vec3& foot, quat& q) const;
    vec3 tankSize() const;
    vec2 buttonPos(int id) const;                          // screen heights, for hints and the bot; x < 0: not on screen
    int homeCount() const { return int(home.actors.size()); }
    std::string inside() const;                            // machine states, for the log

    template <class A>
    void io(A& a) {
        a(money)(day)(wage)(extraTally)(food)(drink)(house)(feeder)(feederWhite)(feederBlack)(jarWhite)(jarBlack)(noodles)(drinks)(coats)(pocket)(returning)(parcels)(tally)(carton);
        a(suspicion)(clock)(taught)(nextId)(factory)(pit)(home)(rng)(saved)(soundOn)(buzzOn);
    }

  private:
    struct Region { int id; float x, y, w, h; };           // points: the screen is 1080 high
    struct Slide { int id; vec3 from, to; quat q0, q1; float t, dur; int then; };
    struct Next { bool on = false, phase = false; Phase p{}; View v{}; };

    // ---- flow.cpp
    void go(Phase p);
    void go(View v);
    void arrive();
    void press(int id, Fx& fx);
    void beginShift();
    void finishShift();
    void sleep();
    void populatePit();
    std::unique_ptr<Actor> make(float quality, float ageDays);
    void touchDown(Touch& t, Fx& fx);
    void touchMove(Touch& t, vec2 d, float dt, Fx& fx);
    void touchUp(Touch& t, Fx& fx);
    int buttonAt(vec2 p) const;
    void directCamera(float dt);
    void findHand(float dt);
    void compose(SceneView& v, float dt, Fx& fx);
    void mix(float dt);
    void storeFilms();
    // ---- shift.cpp
    void shift(float dt, Fx& fx);
    void line(float dt, Fx& fx);
    void turntable(float dt, Fx& fx);
    void packing(float dt, Fx& fx);
    void rollers(float dt, Fx& fx);
    void parcelPose(const Parcel& p, vec3& at, mat3& r) const;
    void burst(Parcel& p, Fx& fx);
    void watchers(float dt, Fx& fx);
    void squatters(float dt, Fx& fx);
    void pitWork(float dt, Fx& fx);
    void intoPit(std::unique_ptr<Actor> a, bool chute);
    // ---- hands.cpp
    int partAt(vec3 o, vec3 d, float before, int& index) const;
    void partMove(Touch& t, vec2 d, float dt, Fx& fx);
    void grab(Touch& t, Fx& fx);
    void takeOut(Touch& t, int kind, Fx& fx);
    void carry(float dt, Fx& fx);
    void secondHand(Touch& t, Fx& fx);
    void twoHands(float dt, Fx& fx);
    void tear(Actor& a, float violence, Fx& fx);
    void release(vec2 v, Fx& fx);
    void drop(vec3 vel, Fx& fx);                           // whatever is held is no longer held
    void putDown(Actor& a, vec3 foot, float yaw, float dur, int then);
    void slides(float dt, Fx& fx);
    void poke(Touch& t, Fx& fx);
    void useTool(Touch& t, float dt, Fx& fx);
    void endTool(Touch& t, Fx& fx);
    void cutAlong(int id, vec2 a, vec2 b, int kind, Fx& fx);
    void rubbing(Actor& a, float dt, Fx& fx);
    int zoneFor(vec3 o, vec3 d, float& t, vec3& foot) const;
    float floorAt(vec3 p) const;
    // ---- living.cpp
    void living(float dt, Fx& fx);
    void drawHome(SceneView& v);
    void moveIn(std::unique_ptr<Actor> a);
    void rebuildTank();
    // ---- hud.cpp
    void hud(SceneView& v, float dt);
    void results(SceneView& v, const Actor& a, vec2 at, float alpha);
    void hints(SceneView& v, float dt);
    void drawFactory(SceneView& v);
    void drawPit(SceneView& v);
    void drawTools(SceneView& v);
    void drawSwarm(SceneView& v, Stage& s);
    PropDraw& prop(SceneView& v, int mesh, const mat4& m);
    void quad(SceneView& v, int mode, float x, float y, float w, float h, vec4 col, vec4 par, uint32_t tex = 0, vec4 uv = {0, 0, 1, 1}, float rot = 0);
    void icon(SceneView& v, Icon i, float cx, float cy, float size, vec4 col, float rot = 0);
    void tag(SceneView& v, long n, float x, float y, float h, vec4 col, int align, int sign = 0);      // a number on a dark plate
    float number(SceneView& v, long n, float x, float y, float h, vec4 col, int align = 0, int sign = 0);     // sign: 1 yen 2 plus 4 minus 8 percent 16 times
    void button(SceneView& v, int id, Icon i, float cx, float cy, float size, bool on = false, float alpha = 1);
    void ringed(SceneView& v, Icon i, float cx, float cy, float size, float value, vec4 col, float alpha);
    void picture(SceneView& v, int item, float x, float y, float size, float alpha);

    std::function<float(int)> level_;
    Next next_;
    bool fading_ = false;
    float fade_ = 1, phaseT_ = 0, viewT_ = 0, shiftT_ = 0;
    Hand hand_;
    std::vector<Region> regions_;
    std::vector<Slide> slides_;
    std::vector<Splat> owed_[3];                           // stains made while a place was out of sight
    std::vector<int> owedClear_;
    Bytes films_[3];
    bool filmsWaiting_ = false;
    // camera
    vec3 pos_{0, 0.2f, 0.47f}, focusAt_;
    float yaw_ = 0, yawV_ = 0, pitch_ = 0, tan_ = 0.5f, shake_ = 0, focus_ = 0.5f, aperture_ = 0, edge_ = 0;
    float orbit_ = 0.45f, orbitV_ = 0, tilt_ = -0.30f, dist_ = 0.52f, pinch_ = 0;
    vec3 look_;
    // line
    float beltRun_ = 0, spawnT_ = 0, spun_ = 0, tableRest_ = 0, boxNudge_ = 0;
    int onTable_ = 0, tableStatic_ = -1, chuteLid_ = -1;
    int shown_ = 0;                                        // whose test results are beside it
    float shownT_ = 0, coinT_ = 0, glow_ = 0;
    int coin_ = 0;
    // machines in the pit
    float ram_ = 1, ramV_ = 0, lift_ = 0, liftT_ = 0, green_ = 0, red_ = 0, pitAwake_ = 0, scrape_ = 0;
    bool ramPull_ = false, crushed_ = false;
    int inPress_ = 0, inLift_ = 0, liftState_ = 0;
    // those who watch
    float bossWait_ = 100, bossT_ = -1, camYaw_ = 0, flicker_ = 1, flickT_ = 9, dread_ = 0, scoldT_ = 0, stepT_ = 0;
    int scold_ = 0;
    // tools
    vec3 toolAt_, toolN_{0, 1, 0}, wipeLast_;
    vec2 cutIn_, toolDir_{0, -1};
    float jaw_ = 0.6f, clothBlood_ = 0, clothDirt_ = 0, wipeT_ = 0;
    vec3 clothLag_;
    int cutId_ = 0, wipePatch_ = -1;
    bool toolOn_ = false;
    // screens
    int cart_[ITEMS] = {};
    float moneyShown_ = 0, hintT_ = 0, idle_ = 0, pocketFlash_ = 0, touchGlow_ = 0;
    int hint_ = 0;
    int mesh_[MESHES];
    uint32_t uiTex_ = 0, shopTex_ = 0;
};
constexpr float PACK_YAW = 0.68f, RESTART_HOLD = 1.8f;
const mat3 STAND{{{0.6947f, 0, 0.7193f}, {-0.4228f, 0.8090f, 0.4083f}, {-0.5819f, -0.5878f, 0.5620f}}};
const vec3 STAND_AT{0.49085f, 0.05759f, -0.00059f};        // floor of the carton
const vec3 BELT_END{-0.098f, 0.0402f, -0.074f}, BELT_DIR{0.8f, 0, 0.6f}, CHUTE{-0.232f, 0, -0.004f}, TRAY{0.222f, 0.007f, -0.082f};
const vec3 PRESS{-0.455f, 0.046f, -0.235f}, LIFT{0.470f, 0.009f, -0.300f};
constexpr float DESK_Y = -0.125f;
const vec3 SHEET{0.02f, DESK_Y, 0.275f}, JAR_WHITE{0.225f, DESK_Y, 0.215f}, JAR_BLACK{0.290f, DESK_Y, 0.235f}, HOME_BIN{-0.40f, DESK_Y, 0.06f};
