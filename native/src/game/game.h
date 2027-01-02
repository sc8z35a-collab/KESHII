// The game: one inspector, a line, a pit, a room with a tank. Rules live in rules.h, minds in sim/.
#pragma once
#include "audio/mixer.h"
#include "audio/takes.h"
#include "game/icons.h"
#include "game/place.h"
#include "game/stage.h"

namespace arc { struct Reader; }
namespace carry { struct People; }

enum class Phase : uint8_t { Work, Result, Phone, Home, Hospital, Sum, Chair, Leave };
// Places he can be taken to at once instead of walking there. Watch: the room at home through a small camera.
enum class View : uint8_t { Bench, Pit, Tank, Desk, Watch, Room, Street, Gate };
enum ToolId : int { T_HAND, T_SCISSORS, T_CLOTH, T_KNIFE, T_PISTOL, T_MOP, T_SPRAY };
enum Btn : int {
    B_NONE, B_RESTART = 2, B_PAUSE, B_RESUME, B_SOUND, B_BUZZ, B_BELOW = 9, B_SCISSORS, B_CLOTH, B_KNIFE, B_POCKET, B_FINISH, B_NEXT,
    B_BUY, B_EAT, B_SIP, B_SLEEP, B_SHOP, B_DESK, B_COATS, B_JAR_WHITE, B_JAR_BLACK,
    B_DOOR, B_WINDOW, B_COVER, B_MIX_MORE, B_MIX_LESS, B_WATCH, B_NEEDLE, B_BLADE, B_GUN, B_SWEEP, B_BIN, B_SHELF, B_WORK, B_LEAVE, B_SQUEEZE = 39, B_PLUS = 40, B_MINUS = 200, B_PICK = 80, B_HOUSE = 91, B_BALE = 94, B_MIKAN, B_SPECTATE, B_LIFE, B_REPLAY = 100, B_PLUG,  B_LEAD = 92, B_PUTTY = 93, B_WASH = 90,
    B_TAKE = 300, B_BACK = 340, B_PAY = 370,           // the shop in the street: off the shelf, back again, pay
    B_LEAP = 102, B_STOOP, B_LESS, B_MORE, B_WALK, B_BAGS, B_HOME, B_MOP, B_GPS, B_MAP, B_SPRAY, B_GAUGE
};
// Where the finger points while something is held.
enum Zone : int { Z_AIR, Z_TABLE, Z_TRAY, Z_CHUTE, Z_SCRAP, Z_CARTON, Z_PRESS, Z_LIFT, Z_TANK, Z_PAPER, Z_FEEDER, Z_JAR, Z_POCKET, Z_GLASS, Z_BOARD, Z_HEATER, Z_POD };
// Things that react to a finger without being picked up.
enum Spot : int { P_NONE, P_LID, P_TAPE, P_RAM, P_PARCEL, P_LIFT, P_TAP };

constexpr int PARKED = -7;          // Touch::id of a hand that still holds something while no finger is on the glass
struct Touch {
    enum Role : uint8_t { Idle, Button, Grab, Second, Look, Tool, Part, Glass, Pod, Heat, Cord, Stick };
    int id = -1;
    Role role = Idle;
    int button = 0, part = 0;
    vec2 p, p0, last, v;           // in screen heights: y 0..1 downward, x 0..aspect
    float t = 0, travel = 0;
    bool fresh = true, up = false, lost = false, lifted = false;
    int kind = 0, target = 0;      // what it came down on (Stage::Pick)
    vec3 hit;
};

struct Viewpoint {                       // where the inspector stands in the world, and where he looks: yaw 0 is north
    vec3 p;
    float yaw = 0, pitch = 0;
    template <class A> void io(A& a) { a(p)(yaw)(pitch); }
};
const vec2 STICK{0.195f, 0.795f};  // the ring to walk with, in screen heights
constexpr float STICK_R = 0.105f;
struct Snip {                      // scissors or knife laid on somebody
    int id = 0;                    // on whom; 0: nobody
    int arm = -1;                  // 0, 1: through an arm, at this fraction; -1: through the body
    float at = 0;
    vec3 n, f, u, spot;            // rest space: beyond dot(n,p) > d everything goes; the side it lies on; the way in; the point chosen (mm)
    float d = 0, half = 8;         // half the thickness between the blades
    float from = 0, need = 1;      // the edge enters here, measured along u from the spot; mm to get through
    float deep = 0, bite = 0;      // mm so far, and with this closing of the handles
    float grip = 0, press = 0, feelT = 0, turn = 0;
    bool pinned = false;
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
    int paid = 0;
    float seed = 0;
    template <class A> void io(A& a) { a(in)(s)(wait)(whole)(wild)(counted)(bad)(paid)(seed); }
};
struct Tally {                     // one day's books
    int boxes = 0, bad = 0, recycled = 0, returned = 0;
    int pay = 0, extra = 0, fineBox = 0, fineCruelty = 0, fineTheft = 0, fineFilth = 0, raise = 0, rent = 0, audit = 0;
    float worth = 0;               // of all those packed, added up
    bool promoted = false;
    int fines() const { return fineBox + fineCruelty + fineTheft + fineFilth - audit; }      // what the visitor thought of him goes either way
};

// What today's customer insists on; an icon beside the boxes says so.
enum Wish : uint8_t { W_ANY, W_SHAPE, W_TOUGH, W_PULL, W_WHOLE, W_CLEAN, W_COAT, WISHES };
struct Career {                    // what becomes of the inspector
    float merit = 10, pace = 5;    // merit 0..99 and never more; how many boxes a day the firm has got used to
    float boom = 0, boomTo = 0;    // -1 nobody wants an eraser .. 1 everybody does
    int boomDays = 5;
    int rank = 0, deputy = 0;      // 0 on the line 1 team leader 2 trainer 3 deputy manager; days since then
    int rents = 0;                 // paid so far
    uint8_t chair = 0;             // 0 not yet, 1 tomorrow morning, 2 seen: it went to somebody else
    uint8_t wish = W_ANY;
    bool off = false;              // it is a free day and he is at home
    bool extra = false;            // ... or he went to work all the same
    int month = 0;                 // boxes since the first of it
    int boxes = 0, shipped = 0, pitted = 0, recycled = 0, died = 0, days = 0;      // since the first morning
    template <class A> void io(A& a) { a(merit)(pace)(boom)(boomTo)(boomDays)(rank)(deputy)(rents)(chair)(wish)(off)(extra)(month)(boxes)(shipped)(pitted)(recycled)(died)(days); }
};
struct Abroad {                    // one of his own, out in the world
    std::unique_ptr<Actor> a;
    int left = 0, back = 0;        // the day it was shipped; the day it lands in the pit, unsold; 0: it does not
    float joy = 0;                 // how glad it was to go
    bool best = false;             // among the three gladdest of this month
    template <class A> void io(A& s) { s(a)(left)(back)(joy)(best); }
};
struct Listing {                   // on offer today
    uint64_t seed = 0;
    int pattern = 0, price = 0, own = 0;      // own: the id of one of his
    float quality = 0.7f, age = 60;
    bool gone = false, sale = false;
    template <class A> void io(A& a) { a(seed)(pattern)(price)(own)(quality)(age)(gone)(sale); }
};

struct Note {                      // what the small camera saw at night: who, when, where to, and whether it came back by itself
    enum Goal : uint8_t { Food, Bed, House, Warm, Lost, Away, GOALS };
    int id = 0, pattern = -1;
    uint8_t goal = Lost, hour = 0, minute = 0;
    bool back = false;
    template <class A> void io(A& a) { a(id)(pattern)(goal)(hour)(minute)(back); }
};

struct Held {
    enum Mode : uint8_t { None, Coat, Pull, Arm, Stroke };
    int kind = 0;                  // Stage::Pick kinds (10: thing), then 5 white crumbs 6 black crumbs 7 noodles 8 drink 9 new sleeve 11 needle 12 blade 13 kneaded eraser 14 lead 18 the little room
    int id = 0, finger = -1, second = -1;
    int zone = 0, pattern = -1;
    float dist = 0.3f, reach = 0.6f, t = 0, ml = 0;      // reach: how far away it may be held
    vec3 at, vel, grip, aside;
    quat q;
    float stuck = 0;               // how long it has hung on something while the finger went on
    float close = 0;               // 0 carried .. 1 examined with both hands
    float hope = 0;                // how sure it was of being shipped: held over the carton, or taken out of it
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
    quat q0;                       // the little room: how it stood when it was taken hold of
    float roll = 0, pitch = 0;     // and how far the other hand has turned it since
};

// What he does with them, in whatever order he likes; the queue is watching.
enum Step : uint8_t { G_NONE, G_TABLE, G_THROW, G_STRIP, G_PULL, G_PIN, G_TRAY, G_BOX, G_PIT, STEPS };

enum MeshId : int {
    M_CARTON, M_LID, M_TAPE, M_LABEL, M_SCISSOR_A, M_SCISSOR_B, M_KNIFE_, M_CLOTH, M_RAM, M_CAGE, M_FLY, M_WING, M_BIN, M_SHEET, M_HEAP, M_NOODLE, M_FEEDER, M_HOPPER, M_JAR, M_CAMERA, M_LED,
    M_CAMARM, M_ROD, M_SLAB, M_BLOCK,
    M_LADDER, M_BALL, M_TOYBLOCK, M_NEEDLE, M_BLADE_, M_CLASP, M_CATCH, M_LEVER, M_KNOB, M_DRAPE, M_PISTOL, M_GUNSLIDE, M_BOARD, M_NOZZLE, M_HOSE, M_EYEBALL, M_PUTTY, M_LEADGUN, M_LEAD, M_BALE, M_MIKAN, M_HEATER, M_HEATBAR, M_ROPE, M_CUP, M_CARVAN, M_CARHATCH, M_WHEEL, M_BLOB, MESHES
};
enum ShopItem : int { I_NOODLE, I_DRINK, I_ERASER, I_SLEEVE, I_HOUSE, I_FEEDER, I_NEEDLES, I_BLADE, I_COVER, I_PELLETS, I_CAMERA, I_ANNEX, I_PUTTY, I_LEADS, I_BALE, I_MIKAN, I_POD, I_HEATER, I_MOP, I_SOAP, I_GPS };      // I_CLEAN + 0 room 1 factory 2 pit 3 glass houses
constexpr int ITEMS = 21;
inline int priceOf(int item, int house) {
    using namespace rules;
    const int P[ITEMS] = {NOODLE_PRICE, DRINK_PRICE, ERASER_PRICE, SLEEVE_PRICE, HOUSE_PRICE[std::min(house + 1, 3)], DISPENSER_PRICE, NEEDLE_PRICE, BLADE_PRICE, COVER_PRICE, PELLET_PRICE, CAMERA_PRICE, ANNEX_PRICE, PUTTY_PRICE, LEAD_PRICE, BALE_PRICE, MIKAN_PRICE, POD_PRICE, HEATER_PRICE, MOP_PRICE, SOAP_PRICE, GPS_PRICE};
    return P[item];
}

class Game {
  public:
    void startReel(Fx& fx);        // lantern.cpp
    vec3 struckAt() const { return streakB_; }      // where the last shot went
    Game();
    ~Game();
    // ---- platform side
    void aside();                  // aside.cpp: nobody needs the places until the next frame; the other core may go on with those he does not see
    void spare(float busy, float warm);                    // how much of the time for one picture is used, how warm the machine is (1: too warm)
    float sideMs() const { return sideMs_; }
    void init(Renderer* r, uint64_t seed);
    void resize(float w, float h) { pw = w, ph = h; }
    void touch(int id, int phase, float x, float y);       // phase 0 down 1 move 2 up 3 cancel; pixels
    void frame(float dt, SceneView& v, Fx& fx, const std::function<Mouth(int)>& voiceLevel);
    bool back();                                           // system gesture; false: leave the app
    void suspend();                                        // leaving the foreground: everything is stored
    bool save();                                           // exactly as it is now, and beside it what a later version can still read
    void keepNow(bool all);                                // only the former; all: with the wet and dry stains, and waits until it is on the disk
    bool resume();                                         // exactly where it was cut off
    bool load();
    bool salvage(arc::Reader& r, int version);
    void settle(carry::People& f);                          // what can still be read of an older one
    void newGame();
    void begin();                                          // straight to where it was left, or to the first morning
    int souls() const;                                     // heads.cpp: everybody alive, wherever it is
    std::string filming() const { return std::to_string(int(reel_.on)) + ", scenes " + std::to_string(reel_.scenes.size()) + ", shots " + std::to_string(reel_.plan.shots.size()); }
    int inWorks() const;                                   // ... and in the works alone
    bool pitFull() const { return int(pit.actors.size()) >= rules::PIT_CAP; }
    bool roomToBeBorn(int n = 1) const { return inWorks() + n <= rules::WORKS_CAP; }
    Heads heads;                                           // one for the three places
    void rebuildTank();
    void furnish(int level, int residents);                // for the scripted runs: at home, with company

    float loops[int(Loop::Count)] = {};
    vec3 ear, earRight{1, 0, 0};
    float muffle = 0;                                      // 0 open air .. 1 behind walls
    audio::Bank bank;
    audio::Takes takes;                                    // sentences that have been recorded
    std::pair<const uint8_t*, size_t> net() const { size_t n = 0; const uint8_t* p = g_mapAsset ? g_mapAsset("voice.net", n) : nullptr; return {p, p ? n : 0}; }      // the voice that says all the others on the spot
    Bytes words;                                           // how everything is read, for the shapes of the mouths
    audio::Scene hearing() const;                          // what the mixer has to know about this moment
    bool soundOn = true, buzzOn = true;

    // ---- stored
    int money = rules::START_MONEY, day = 1, wage = rules::PAY_START, extraTally = 0;
    float food = 70, drink = 70;
    int house = 0;
    bool feeder = false;
    float feederWhite = 0, feederBlack = 0, jarWhite = 0, jarBlack = 0;
    int noodles = 0, drinks = 0;
    int putties = 0, leads = 0, bales = 0, mikans = 0, cupsN = 0, cupsD = 0;      // cups: what is left of an opened bowl, an opened bottle
    bool pod = false, heater = false, heatOn = false;
    bool plugged = false;                                  // the plug of the heater sits in the socket
    vec3 plugP_{};                                         // or lies here
    bool mop = false;                                      // for floors and walls
    float soap = 0;                                        // what is left of what he cleans with, ml
    int chips = 0;                                         // little transmitters, one for each of them
    bool map_ = false;                                     // the picture of where they are
    int needles = 0, blades = 0, pellets = rules::PELLETS_START;
    bool drape = false;                                    // owns the cloth for the glass house
    bool camera = false, annex = false;                    // the small camera at home; a second, smaller glass house
    float blend = 0.7f;                                    // share of white crumbs the feeder hands out
    std::vector<int> coats;                                // sleeves bought, by pattern
    std::vector<std::unique_ptr<Actor>> pocket, returning; // stolen today; on their way back from the pit
    std::vector<Parcel> parcels;
    Tally tally;
    Carton carton;
    Career career;
    float glove = 0;                                       // blood left on his hand
    float routine[STEPS][STEPS] = {};                      // what he usually does after what
    float auditIn = 24;                                    // days until somebody comes from head office
    std::vector<Abroad> abroad;
    std::vector<Listing> shelf;
    std::vector<std::unique_ptr<Actor>> lodgers;           // got away, and live behind the crates in the factory
    std::vector<Note> notes;                               // of last night
    float outAt = -1, larder = 0;                          // when the current will fail today, seconds into the shift; crumbs the lodgers have put by, ml
    bool hunt = false;                                     // morning, and somebody is missing
    float suspicion = 0, clock = 0;                        // clock: seconds into the shift
    Viewpoint eye_{{-90, -2.635f, -40.73f}, 0.14f, -0.23f};      // where he was left
    float sense = 1;                                       // how far a finger's way turns his head
    float hour_ = 8.5f;                                    // what the clock says outside the shift
    bool due_ = false;                                     // a morning at home, and work is waiting
    int nextId = 1;
    Stage factory, pit, home;
    Rng rng;                                               // the world outside: wares, weather, orders, how things scatter
    Reason why;                                            // and what is decided in the course of a day
    Phase phase = Phase::Work, saved = Phase::Work;
    bool started = false;                                  // there is a game to continue

    // ---- the moment
    float pw = 2772, ph = 1280;
    int site_ = FACTORY;                                   // whose stage he stands on
    bool stood_ = false;                                   // saved by a version whose eye cannot get into walls (up to 0.6-dev3 it could)
    bool watch_ = false;                                   // he looks through the small camera at home instead
    Camera cam;                                            // in the coordinates of that stage
    Earth earth;
    TilePool tiles;
    std::vector<Touch> touches;
    int tool = T_HAND;
    Held held;
    Snip snip;
    bool paused = false;
    // What a picture costs, part by part, in hundredths (A-74: "a list of what causes the lag, in per cent"); asked for on the pause screen. The
    // platform draws pictures with one part left out (Renderer::without, in this order) between whole ones and hands in how long each took.
    struct Gauge {
        static constexpr int N = 8;              // town and works, erasers, their faces, things, sun, shade close by, glow, blood and water
        int run = 0, n[N + 1] = {};
        double ms[N + 1] = {};
        float share[N + 1] = {}, whole = 0, cpu = 0, voice = 0;      // the last share: what is left over
        void start() { *this = Gauge{}, run = 16 * (N + 1); }
        void end(float c, float v) {
            const auto mean = [&](int i) { return n[i] ? float(ms[i] / n[i]) : 0.f; };
            whole = mean(0), cpu = c, voice = v;
            float sum = 0;
            for (int i = 0; i < N; i++) share[i] = std::max(0.f, whole - mean(i + 1)), sum += share[i];
            share[N] = std::max(0.f, whole - sum);
            const float k = 100 / std::max(sum + share[N], 1e-3f);
            for (float& q : share) q *= k;
        }
    } gauge;
    struct { float fps = 0, gpu = 0, scale = 1, cpu = 0, worst = 0, heat = 0, mb = 0; int low[16] = {}; } speed;   // measured by the platform, shown small on the pause screen
    Renderer* R = nullptr;

    Stage& of(int site) { return site == PIT ? pit : site == HOME ? home : factory; }
    Stage& stage() { return watch_ ? home : of(site_); }
    View view() const { return watch_ ? View::Watch : site_ == PIT ? View::Pit : site_ == HOME ? View::Tank : View::Bench; }
    const Stage& stage() const { return const_cast<Game*>(this)->stage(); }
    float aspect() const { return pw / ph; }
    bool atHome() const { return site_ == HOME && !watch_; }
    bool nearHouse(float r = 1.6f) const { return atHome() && length(cam.pos) < r; }        // beside the table with the glass houses
    bool nearBench(float r = 2.4f) const { return site_ == FACTORY && !watch_ && length(cam.pos) < r; }
    float hour() const { return phase == Phase::Work || phase == Phase::Result ? 8.5f + std::min(clock / rules::HOUR, 12.f) : hour_; }
    Viewpoint pose(View v) const;
    // ---- his body (look.cpp)
    static constexpr int FREE = -2;                        // only in scripts: an eye without a body
    struct Hero {
        Earth::Stand s;                                    // his feet, in the world
        int at = -1;                                       // the piece of work he bends over (View); -1: he stands or walks
        float k = 1, hop = 0, dip = 0;                     // how far he has got up or down; what his eyes still owe a step; knees after a leap
        vec3 from, to;                                     // his feet on the way to it
    } hero_;
    vec3 footAt(View v) const;
    int workNear(float far) const;
    void settle(int to, bool now = false);
    void putHim(const Viewpoint& e);
    void stand(const Viewpoint& e) { eye_ = seen_ = e, aiming_ = false, zoom_ = 1, hero_ = {}, hero_.at = FREE, site_ = siteAt(e.p), watch_ = false; }      // for scripts: there, at once
    float depthAt(vec2 p) const;                           // how far away what lies under a point of the screen is
    vec2 stick() const;
    void ray(vec2 p, vec3& o, vec3& d) const;
    bool project(vec3 w, vec2& p) const;                   // screen heights
    Touch* finger(int id);
    int packed() const;
    int trayCount() const;
    bool settled() const { return !fading_ && fade_ < 0.05f; }
    vec3 trayFoot(int i) const;
    void boxSlot(int i, vec3& foot, quat& q) const;
    vec3 tankSize() const;
    vec2 buttonPos(int id) const;                          // screen heights, for the bot; x < 0: not on screen
    int buttonAt(vec2 p) const;
    bool board(const Stage& s, vec3& at, quat& q) const;    // where the mounting board stands
    vec3 bladeSpot_, bladeGrip_;                           // where the blades lie, where they are held
    int homeCount() const { return int(std::count_if(home.actors.begin(), home.actors.end(), [](auto& a) { return !a->e.dead; })); }      // the living
    std::string inside() const;                            // machine states, for the log

    template <class A>
    void io(A& a) {
        a(money)(day)(wage)(extraTally)(food)(drink)(house)(feeder)(feederWhite)(feederBlack)(jarWhite)(jarBlack)(noodles)(drinks)(needles)(chips)(blades)(putties)(leads)(bales)(mikans)(cupsN)(cupsD)(pod)(heater)(heatOn)(plugged)(plugP_)(mop)(soap)(pellets)(drape)(camera)(annex)(blend)(coats)(pocket)(returning)(parcels)(tally)(carton)(career)(abroad)(shelf)(glove)(routine)(auditIn);
        a(suspicion)(clock)(eye_)(sense)(hour_)(due_)(site_)(mount)(nextId)(factory)(pit)(home)(rng)(saved)(soundOn)(buzzOn);
        a(lodgers)(notes)(outAt)(larder)(hunt)(stood_);
    }

    void jump(Phase p) { go(p); }                          // for scripts
    void visit(View v) { go(v); }
    std::unique_ptr<Actor> make(float quality, float ageDays);

   private:
    struct Region { int id; float x, y, w, h; };           // points: the screen is 1080 high
    struct Slide { int id; vec3 from, to; quat q0, q1; float t, dur; int then; vec3 via[2]; int vias = 0; };      // via: over the edge of the carton
    struct Next { bool on = false, phase = false, stay = false; Phase p{}; View v{}; };      // stay: only the hour changes, not the place

    // ---- flow.cpp
    void go(Phase p, bool stay = false);
    void go(View v);
    void places(float dt, Fx& fx);
    void hall(float dt, Fx& fx);
    bool inSight(int site) const;
    void atmosphere(SceneView& v);
    void paint(SceneView& v, Stage& s);
    void arrive();
    void press(int id, Fx& fx);
    void beginShift();
    void finishShift();
    void sleep();
    void populatePit();
    void touchDown(Touch& t, Fx& fx);
    void touchMove(Touch& t, vec2 d, float dt, Fx& fx);
    void touchUp(Touch& t, Fx& fx);
    // ---- look.cpp
    void directCamera(float dt, Fx& fx);
    void walk(float dt);
    void leap(Fx& fx);
    void aimAt(float yaw, float pitch, float zoom, float sec);      // his head and his attention, not his feet
    void moveOver(int to, Fx& fx);
    void turnEye(const Touch& t, float dt);
    void tapEye(vec2 p);
    void edgePan(vec2 p, float dt);
    float armsLength(float share) const;
    float restDist() const;
    void turnTo(int h, Fx& fx);
    // ---- blade.cpp
    bool aimBlade(vec2 p, int only, Snip& k) const;
    void bladeDown(Touch& t, Fx& fx);
    void bladeMove(Touch& t, vec2 d, Fx& fx);
    void blade(float dt, Fx& fx);
    void liftBlade(Fx& fx);
    void unpinBlade();
    void leanIn();
    void part(Actor& a, const Snip& k, Fx& fx);
    void drawBlade(SceneView& v);
    void bladeMarks(SceneView& v, float alpha);
    // ---- flow.cpp
    void findHand(float dt);
    void compose(SceneView& v, float dt, Fx& fx);
    void mix(float dt);
    void storeFilms();
    void park();                                           // the finger is gone, but the hand still holds what it held
    void putFilms(uint32_t stamp);
    uint32_t build() const { return stamp_; }              // changes with whatever would make an exact state meaningless
    // ---- shift.cpp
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
    void bringBack();
    // ---- hands.cpp
    int partAt(vec3 o, vec3 d, float before, int& index) const;
    void partMove(Touch& t, vec2 d, float dt, Fx& fx);
    void grab(Touch& t, Fx& fx);
    void takeOut(Touch& t, int kind, Fx& fx);
    void implant(int thing, Actor& w, Fx& fx);
    void radar(SceneView& v, float x, float y, float r, float alpha);
    void carry(float dt, Fx& fx);
    void secondHand(Touch& t, Fx& fx);
    void twoHands(float dt, Fx& fx);
    void tear(Actor& a, float violence, Fx& fx);
    void release(vec2 v, Fx& fx);
    void discard(Actor& a, Fx& fx);
    void drop(vec3 vel, Fx& fx);                           // whatever is held is no longer held
    void putDown(Actor& a, vec3 foot, float yaw, float dur, int then, Fx* fx = nullptr);
    void slides(float dt, Fx& fx);
    void poke(Touch& t, Fx& fx);
    void useTool(Touch& t, float dt, Fx& fx);
    void rubbing(Actor& a, float dt, Fx& fx);
    int zoneFor(vec3 o, vec3 d, float& t, vec3& foot) const;
    int houseZone(vec3 o, vec3 d, float& t, vec3& foot) const;
    bool reachable(vec3 p) const;                          // not behind closed glass
    Stage::Pick pickAt(vec3 o, vec3 d, float slack) const;
    void give(int thing, Actor& to, Fx& fx);
    bool wrest(Touch& t, Actor& w, Fx& fx);                // true once it has come out of that hand
    float floorAt(vec3 p) const;
    float overCarton(vec3 o, vec3 d) const;
    // ---- living.cpp
    void living(float dt, Fx& fx);
    void drawHome(SceneView& v);
    void moveIn(std::unique_ptr<Actor> a);
    void toys(int level);
    vec3 freeSpot(int storey, int except = 0, int h = 0) const;
    int roomFor() const { return rules::HOUSE_CAP[house] + (annex ? rules::ANNEX_CAP : 0); }
    int living(int h) const { return int(std::count_if(home.actors.begin(), home.actors.end(), [&](auto& a) { return !a->e.dead && !a->hidden && (a->held ? 0 : home.houseOf(home.foot(*a))) == h; })); }
    void doors(float dt, Fx& fx);
    void taps(float dt, Fx& fx);                                    // the water at home: kitchen, bath
    bool tapOn_[2] = {};
    void drawTaps(SceneView& v) const;                               // a rope of water, thinner the faster it falls
    float tapSpeed_[2] = {}, tapFrom_[2] = {}, tapTo_[2] = {};      // m/s at the mouth; how long ago what is on its way now has left it, at most and at least
    float tapOpen_[2] = {}, tapOwed_[2] = {}, tapT_ = 0;
    void dishes();
    void drawTank(SceneView& v, int which);
    bool noticed(Actor& a, int h, Fx& fx);
    // ---- career.cpp
    void charge(int yen);                                  // fines and refunds never push the purse below nothing
    int boxPay() const;
    float bar(int wish) const;
    float worth(const Eraser& e, int wish) const;          // how it does by that measure, 0..1
    bool fits(const Eraser& e) const;
    void assess();
    void payRent();
    void shipOut(std::unique_ptr<Actor> a);
    void monthEnd();
    void dawn();
    void townsfolk(int most);
    void market();
    void stock();
    int marketPrice() const;
    void buyShelf();
    bool inStore() const;          // store.cpp: the shop in the street
    int basketSum() const;
    void drawStore(SceneView& v, float up);
    bool pressStore(int b, Fx& fx);
    void leaveStore(Fx& fx);
    void stepAside();              // look.cpp: nobody walks through people or cars
    int shelfSum() const;
    void meet(Actor& a, Fx& fx);
    void drawSum(SceneView& v, float up);
    void drawChair(SceneView& v, float up);
    void drawLeave(SceneView& v, float up);
    void drawWatch(SceneView& v, float up);
    void leaving(float dt, Fx& fx);
    void drawShelf(SceneView& v, float sx, float sy, float sw, float sh, float up, int sum);
    // ---- pocket.cpp
    float unsteady() const;                                // hungry or thirsty hands
    void handState(float dt, Fx& fx);
    void stainFrom(Actor& a, float dt);
    void outOfPocket(Touch& t, Fx& fx);
    void intoPocket(Actor& a, Fx& fx);
    void pocketLife(float dt, Fx& fx);
  public:
    // ---- nights.cpp: no current; those behind the crates; the odd ones; who goes out at night, and the morning after
    struct Outage { float left = 0, k = 1, t = 0; bool risen = false; } dark_;
    void outage(float dt, Fx& fx);
    void failNow() { outAt = clock; }                      // for scripts
    void lodge();
    // ---- what they undertake together against him; see raids.cpp
    void campaigns(float dt, Fx& fx);
    void outside(Stage& s, int id, Fx& fx);
    void pullOut(Fx& fx);
    void drawWar(SceneView& v, float up);
    float jam_ = 0, sore_ = 0, numb_ = 0, raw_ = 0, heldT_ = 0, raidT_ = 0;      // s the belt stands; his hand: how sore it is, s it is of no use; ...
    int raidAt_ = 0;
    void lodgersNight();
    void lodgersDay(float dt, Fx& fx);
    void slipOut();
    void twins(std::unique_ptr<Actor> a, vec3 at, float yaw, Fx& fx);
    void oddOne(std::unique_ptr<Actor> a, vec3 at, float yaw, Fx& fx);
    bool nightOut();
    void missing(float dt, Fx& fx);
    void treadOn(Fx& fx);
    void plug(Fx& fx);
    void begs(float dt, Fx& fx);
    void drawDen(SceneView& v);
    void drawGap(SceneView& v);
    int freed_ = 0, asked_ = 0, cameBack_ = 0, found_ = 0, trodden_ = 0;
    void drawTrail(SceneView& v);
    void drawNotes(SceneView& v, float sx, float sy, float sw, float sh, float up);
    struct Trail { vec3 p; int who; };
    std::vector<Trail> trail_;
    float lodgeT_ = 40, lootT_ = 0, spareT_ = 0;
    int loot_[2] = {};                                     // what is missing this morning: pellets, needles
    bool replay_ = false;
    vec2 beam_{0.9f, 0.5f};                                // where the lamp of the phone points
  private:
    // ---- wiles.cpp
    void step(Actor& a, Step what, Fx& fx);
    Step expected(const Actor& a, float& sure) const;
    void wiles(float dt, Fx& fx);
    void unmask(Actor& a, Fx& fx);
    void audit(float dt, Fx& fx);
    // ---- range.cpp
    void boardStatics(Stage& s);
    Actor* onBoard(Stage& s) const;
    void pin(Actor& a, Fx& fx);
    void unpin(Actor& a, Fx& fx);
    void shoot(Fx& fx);
    vec3 clear(vec3 foot) const;
    float under(vec3 o, vec3 d, float far, vec3& n, int* which = nullptr) const;
    bool wipes(vec3 o, vec3 d, vec3& at, vec3& n, int& solid) const;
    float range(vec3 o, vec3 d) const;
    float reach_ = 0.75f;
    void range(float dt, Fx& fx);
    void drawRange(SceneView& v);
    void sweep(float dt, Fx& fx);
    void drawSweep(SceneView& v);
    // ---- hud.cpp
    void hud(SceneView& v, float dt);
    void results(SceneView& v, const Actor& a, vec2 at, float alpha);
    void steps(SceneView& v, const Actor& a, vec2 at, float alpha);      // how it stands with him: the meter over its head
    void hearts(SceneView& v, float alpha);                              // and at a glance for everybody near
    void drawFactory(SceneView& v);
    void drawBeasts(SceneView& v, const Stage& s);
    void drawPit(SceneView& v);
    void drawTools(SceneView& v);
    void drawSwarm(SceneView& v, Stage& s);
    PropDraw& prop(SceneView& v, int mesh, const mat4& m);
    void quad(SceneView& v, int mode, float x, float y, float w, float h, vec4 col, vec4 par, uint32_t tex = 0, vec4 uv = {0, 0, 1, 1}, float rot = 0);
    void icon(SceneView& v, Icon i, float cx, float cy, float size, vec4 col, float rot = 0);
    void tag(SceneView& v, long n, float x, float y, float h, vec4 col, int align, int sign = 0);      // a number on a dark plate
    float number(SceneView& v, long n, float x, float y, float h, vec4 col, int align = 0, int sign = 0);     // sign: 1 yen 2 plus 4 minus 8 percent 16 times
    void button(SceneView& v, int id, Icon i, float cx, float cy, float size, bool on = false, float alpha = 1, float rot = 0);
    void ringed(SceneView& v, Icon i, float cx, float cy, float size, float value, vec4 col, float alpha);
    void picture(SceneView& v, int item, float x, float y, float size, float alpha);

    std::function<Mouth(int)> level_;
    Next next_;
    bool fading_ = false;
    float fade_ = 1, phaseT_ = 0, viewT_ = 0, shiftT_ = 0;
    Hand hand_;
    std::vector<Region> regions_;
    std::vector<Slide> slides_;
    bool beingPut(int id) const { for (const Slide& k : slides_) if (k.id == id) return true; return false; }      // on its way out of the hand to its place
    SoundGate gate_;
    std::vector<Splat> owed_;                              // on skins, made while nobody was looking
    std::vector<Lay> owedLays_;                            // on floors and walls
    void owe(Stage& s);
    std::vector<int> owedClear_;
    struct Side;
    std::unique_ptr<Side> aside_;
    float unseen_[3] = {}, sideMs_ = 0;                    // time that is owed to the places he does not see
    bool owedStep_ = false;
    Fx unheard_;
    std::vector<SoundReq> faint_;
    void meanwhile(float dt);
    void elsewhere();
    void together();
    Bytes blank_;                                          // how everything is before the first day
    bool resound_ = false;                                 // who was in the middle of a sentence goes on with it
    uint32_t stamp_ = 0, serial_ = 0;
    float autoT_ = 0;
    // camera
    vec3 safe_;                                             // the last place he stood on safely
    float safeT_ = 0, landed_ = 0, getUp_ = 0;
    stride::Walk me_;                                            // his own body, under his eyes
    vec3 vel_;
    bool body_ = false;                                          // he stands on his feet, so it can be seen
    void myself(float dt, Fx& fx);
    void drawMyself(SceneView& v);
    Viewpoint seen_, from_, back_;                               // where the picture is taken; before he bent down or got up; before a closer look
    Viewpoint lookFrom_, lookTo_;                                // turning his head by himself (p.x: how closely)
    float yawV_ = 0, pitchV_ = 0, shake_ = 0, focus_ = 0.5f, edge_ = 0, look_ = 0, lookFor_ = 1, since_ = 9, zoom_ = 1;
    float locked_ = 0;                         // the gate does not open to him yet
    bool aiming_ = false;
    bool lean_ = false;                                    // bent down over the blades
    vec2 tapP_;
    vec3 walkV_;
    float stride_ = 0, room_ = 0.4f;
    float doorA_[2] = {}, doorV_[2] = {};                  // the door of the flat, the shutter of the works: how far open
    bool doorWant_[2] = {};
    // ---- comfort.cpp
    float heatA_ = 0;              // how far it glows
    static constexpr int LINKS = 22;                       // the cord of the heater: a chain of points with weight, stiff enough not to kink
    vec3 cord_[LINKS], cordV_[LINKS];
    bool cordThere_ = false;
    float plugT_ = 0, plugAsk_ = 0;                        // on its way into the socket or out of it; somebody has asked where it goes
    void cord(float dt, Fx& fx);
    void plugIn(bool in, Fx& fx);
    bool overPlug(vec3 o, vec3 d, float* t = nullptr) const;
    // ---- cleaning.cpp
    bool cleaning() const;                                 // something to clean with is in his hand
    void sprays(float dt, Fx& fx);
    bool wipesThing(vec3 o, vec3 d, float best, float dt);
    void stainsLeft(float dt, Fx& fx);
    void stainMarks(SceneView& v, float up);
    void drawSpray(SceneView& v);
    vec3 sprayP_;
    quat sprayQ_;
    float sprayZ_ = 0.32f, sprayShow_ = 0, squirt_ = 0, sprayOwed_ = 0, hissT_ = 0;
    float bloodCm_ = 0, bloodWas_ = 0, bloodT_ = 0, spotless_ = 0, gaugeShow_ = 0;      // cm^2 of it that are left here
    std::vector<std::pair<vec3, float>> bloodAt_;
    float mopT_ = 0;
    vec3 mopWas_;
    void sweepAlong(vec3 at, vec3 n, vec3 v, float dt, Fx& fx);      // hands.cpp: what lies before the mop goes with it
    struct Reel {                                          // its life, as the player sees it
        bool on = false; int who = -1, k = 0; float t = 0, after = 0;
        ReelPlan plan;
        std::vector<Moment> scenes;                        // one for each shot
        std::vector<std::vector<std::vector<Slots>>> film;
        std::vector<Murmurs> words;                       // what it says to itself about each of them
        int said = 0; float hush = 0, pitch = 1;
    } reel_;
    Actor* lantern(vec2* at);
    void reel(float dt, Fx& fx);
    void project(SceneView& v);
    bool ghost_ = false;           // only to look on: nobody and nothing can be touched
    vec2 rim_{0, 1.24f};           // where at the edge of the basin he leans in, from its origin
    float ghostAsk_ = 0;           // somebody was touched all the same: said so for so long
    float handled_ = 0, rough_ = 0;// how long one of them has been in the hand, and how roughly
    Actor* onHeater() const;
    bool overHeater(vec3 o, vec3 d, float* t = nullptr) const;
    void tie(Actor& a, Fx& fx);
    void untie(Actor& a, Fx& fx);
    void hearth(float dt, Fx& fx);
    float overPod(vec3 o, vec3 d) const;                     // where the finger's ray meets the little room or its open door; -1: not at all
    void podTake(Touch& t, Fx& fx);
    void podCarry(float dt, Fx& fx);
    void podTap(vec3 at, Fx& fx);
    float podShown_ = 0;                                     // seconds for which its lock is still shown
    void drawHearth(SceneView& v);
    void drawPod(SceneView& v);
    void cup(SceneView& v, vec3 at, int food, float full);
    int here_ = 0;                 // which of the two houses he is busy with
    // line
    float beltRun_ = 0, spawnT_ = 0, spun_ = 0, tableRest_ = 0, boxNudge_ = 0;
    int onTable_ = 0, tableStatic_ = -1, chuteLid_ = -1;
    int shown_ = 0;                                        // whose test results are beside it
    float shownT_ = 0, coinT_ = 0, glow_ = 0;
    int coin_ = 0;
    // machines in the pit
    float ram_ = 1, ramV_ = 0, lift_ = 0, liftT_ = 0, green_ = 0, amber_ = 0, red_ = 0, pitAwake_ = 0, scrape_ = 0;
    bool ramPull_ = false, crushed_ = false;
    int inPress_ = 0, inLift_ = 0, liftFor_ = 0, liftState_ = 0;       // liftFor_: whom the inspector has put in the cage
    // those who watch
    float bossWait_ = 100, bossT_ = -1, camYaw_ = 0, flicker_ = 1, flickT_ = 9, dread_ = 0, scoldT_ = 0, stepT_ = 0;
    int scold_ = 0;
    // tools
    vec3 toolAt_, toolN_{0, 1, 0}, wipeLast_;
    float jaw_ = 0.3f, bladeShow_ = 0, bladeBlood_ = 0, clothBlood_ = 0, clothDirt_ = 0, wipeT_ = 0;
    vec2 bladeAim_;
    vec3 clothLag_, bladeP_;
    quat bladeQ_;
    float bladeK_ = 1;                                     // drawn at this size
    int wipePatch_ = -1;
    bool toolOn_ = false;
    // the pistol
    vec2 aim_{0.9f, 0.5f};
    vec3 aimAt_, streakA_, streakB_, gunP_;
    quat gunQ_;
    float shotWait_ = 0, gunKick_ = 0, gunKickV_ = 0, streak_ = 0, gunShow_ = 0, aimT_ = 0, triggerT_ = 0;
    bool trigger_ = false;
    // the hose that empties the pit
    struct { bool on = false; float t = 0, low = 0, idle = 0; vec3 at; int prey = 0, kind = 0; float stuck = 0; } sweep_;
    // the glass house
    float doorHint_ = 0, latchT_ = 0, autoRoof_ = 0;
    float hover_ = 0;                                      // how long something is carried over an icon
    bool latching_ = false;
    bool mount = false;                                    // the board to pin them to; it comes with the first needles
    float sheet_ = 0;                                      // the paper to rub them on lies there while he sits at it
    bool leap_ = false;                                    // he is somewhere else all at once, with what he holds
    bool bags_ = false;                                    // the supplies are laid out along the lower edge
    View view_ = View::Bench;                              // where he was before he looked through the camera
    float lampsHome_ = 0, lampsPlant_ = 1;
    // screens
    int cart_[ITEMS] = {}, basket_[ITEMS] = {};            // chosen on the telephone; in his hands in the shop
    float wrestT_ = 0, wrestCry_ = 0;
    bool pick_[rules::SHELF] = {};                         // chosen from today's shelf
    bool shelfOpen_ = false;
    float moneyShown_ = 0, pocketFlash_ = 0;
    // his own hand
    vec2 tremor_;
    float twitch_ = 0, twitchT_ = 3, washT_ = 0, stirT_ = 4, stir_ = 0, hushT_ = 0, gloveT_ = 0;
    // the visitor from head office
    float auditT_ = -1, auditAt_ = 0, blame_ = 0, praise_ = 0, tattleT_ = 6;
    int auditDone_ = 0, scoldYen_ = 0;
    int mesh_[MESHES];
    uint32_t uiTex_ = 0, shopTex_ = 0, goodsTex_ = 0, chairTex_ = 0, roadTex_ = 0;
};
constexpr float RESTART_HOLD = 1.8f, SWEEP_HOLD = 0.7f, LEAVE_HOLD = 1.8f;
constexpr float CRUMB_BULK = 8;                            // loose crumbs take this many times the room of solid rubber
const mat3 STAND{{{0.6947f, 0, 0.7193f}, {-0.4228f, 0.8090f, 0.4083f}, {-0.5819f, -0.5878f, 0.5620f}}};
const vec3 STAND_AT{0.49085f, 0.05759f, -0.00059f};        // floor of the carton
const vec3 BELT_END{-0.098f, 0.0402f, -0.074f}, BELT_DIR{0.8f, 0, 0.6f}, CHUTE{-0.232f, 0, -0.004f}, TRAY{0.222f, 0.007f, -0.082f};
constexpr float RAM_TRAVEL = 0.326f;
const vec3 PRESS{-0.455f, 0.046f, -0.235f}, LIFT{0.470f, 0.009f, -0.300f};
constexpr float DESK_Y = -0.125f;
const vec3 HEATER_AT{-0.225f, DESK_Y, 0.165f}, STRIP_AT{-0.425f, DESK_Y, 0.085f}, SOCKET{-0.425f, DESK_Y + 0.0165f, 0.100f};      // the socket strip on the table, and the free one of its two
const vec3 SHEET{0.02f, DESK_Y, 0.275f}, HOME_BIN{2.52f, -0.845f, -0.30f};      // the basket beside the cupboard
