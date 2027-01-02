// A place where erasers live: the factory line, the disposal pit, the tank at home.
// Owns the bodies, the liquids, the flies and everything that happens among the residents.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <set>

#include "audio/bank.h"
#include "audio/takes.h"
#include "audio/mixer.h"
#include "audio/moves.h"
#include "audio/sounds.h"
#include "audio/words.h"
#include "game/band.h"
#include "game/tank.h"
#include "game/heart.h"
#include "game/phrase.h"
#include "game/marks.h"
#include "game/regard.h"
#include "game/life.h"
#include "sim/anim.h"
#include "sim/fluids.h"
#include "sim/stride.h"
#include "sim/will.h"
#include "voice/speaker.h"

enum Site : int { FACTORY = 0, PIT = 1, HOME = 2 };
enum StaticId : int { ST_FLOOR = 1, ST_WALL, ST_BELT, ST_TABLE, ST_THROW_FLOOR, ST_THROW_WALL, ST_TRAY, ST_BIN, ST_PRESS, ST_LIFT, ST_DESK, ST_PAPER, ST_FEEDER, ST_GLASS, ST_STOREY };

// Moved by its own arms or by somebody else's, not free: on a ladder, being pulled upright, letting itself through a hole.
struct Guide {
    enum Kind : uint8_t { None, Ladder, Raise, Over, Scale, Slip } kind = None;      // Over: across somebody who lies in the way; Scale, Slip: see wild.cpp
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
    vec3 lead;                     // how far the ground will have carried that point by the next step
    quat from, to;
    float fast = 0, high = 0;
    float swing = 0;               // -1..1, for the arms
    float press = 0, spring = 0, springV = 0;      // drawn together (+) or stretched (-), wanted and actual
    float down = 0, rest = 0, daze = 0, off = 0, turned = 0;      // seconds: lying, not trying, not keeping its balance, without ground or room, turning
    float fit = 0, sink = 0;       // seconds to the next convulsion; how long it has been sagging
    int roll = 1, throe = -1, throeWas = -1, again = 0;      // how it writhes at the moment, and before that; how many more times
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
    std::array<int, 4> too{-1, -1, -1, -1};      // who else must know it, as it looks to this one: they stood by and watched, or it has told them
    uint8_t tooAt = 0;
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
// A sentence may have up to five parts: what it hangs on, whose it is, where, what, and what follows from it (words.cpp).
struct Line {
    Move move = Move::Count; int arg = 0, about = -1; Topic topic = Topic::Count;
    int8_t link = -1, subj = -1, spot = -1, so = -1;       // says::Link, Who, At, So
    int whom = -1;                 // whom it is really about, named or not
    template <class A> void io(A& a) { a(move)(arg)(about)(topic)(link)(subj)(spot)(so)(whom); }
};
struct Choice { Line l; float w = 0; };
// Two of them talking; see dialogue.cpp.
enum class Ringing : uint8_t { Huddle, Roll, Song, Wave, Story, PassOn, Hands, Comfort, Guess, Meet, Squabble, Farewell, Wishes, Hush, Shake, Nap, Swap, Where, Count };      // scenes in the carton

// What the hand does for one of them, see care.cpp.
enum class Care : uint8_t { Stroke, Feed, Dress, Wipe, Gentle, Bandage, Free, Count };
// What it can make out around itself, see aware.cpp. The first ones cannot wait.
enum class Notice : uint8_t { Blade, Gun, Cloth, Kindly, Watched, AtFriend, Coming, Bang, Death, Fall, Vomit, Bless, Corpse, Sleeper, Crying, Eating, Brawl, Armed, Reunion, Enemy, NewSleeve, Puddle, Rolling, Weapon, Toy, Edge, Window, Hungry, Heat, Cold, Dark, Crowd, Count };
struct Happening {                 // something everybody near notices
    enum Kind : uint8_t { Fart, Pee, Cough, Death, Bang, Vomit, Fall, KINDS } kind = Fart;
    int who = -1; vec3 at; float t = 0;
};
// "I will never do it again", said to the human in its need. See plea.cpp.
struct Oath {
    enum What : int { Flee = 1, Harm = 2, Steal = 4 };
    int what = 0;
    float firm = 0, left = 0, quiet = 0;       // how much it means it; seconds it holds; until it says so again
    template <class A>
    void io(A& a) { a(what)(firm)(left); }
};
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
    uint32_t noted = 0;            // what they have already remarked on
    float lull = 0, chimed = 0;
    int teller = -1, facts = 0, asked = 0;      // whose it is; what has been said of it: place, end, feeling, who
    bool carry = false;            // keeps the word after a small sound
    bool bye = false, over = false, leaves = false;        // leaves: has said that it has something to see to
    int from = 0;                  // the turn at which they took it up again
    int called = 0;                // bit per side: it is wanted elsewhere, and goes as soon as it has said so
    float stalled = 0;             // so long they have been waiting for the others to be quiet
    // ---- what they are on: its subject, so that one thing leads to the next; and the piece of news that is between them
    int themeWho = -1, themeSpot = -1, known = 0;          // known: 1 he knew it 2 he knows it otherwise
    char themeTone = 'n';
    int matter = 0, spoken = -1, since = 0;                // what that was about (Stage::matter); the third one who was named last, and how many lines ago
    // ---- what they owe each other, see duty.cpp
    Line query;                    // the question that is open, and who asked it
    int asker = -1, due = 0, thanked = 0;                  // due: a bit for whoever still has to give his name
    Line reply;                    // the question that is being answered in this turn; answering: how many of its lines the answer takes
    int answering = 0;
    bool ready = false;            // its lines are in order
    uint32_t quizzed = 0;          // what has been asked or answered about that piece of news
    life::Tiding tiding;
    void put(const Line& l) { if (n < 4) line[n++] = l; }
    int side(int id) const { return who[1] == id; }
    template <class A> void io(A& a) {
        a(who[0])(who[1])(turn)(line[0])(line[1])(line[2])(line[3])(n)(at)(open)(turns)(budget)(done)(aim)(last)(plan)(person)(thing)(price)(crime)(news)(seek)(spot)(named)(view)(lied)(told)(going)(urged)(agreed)(struck)(sour)(rob)(blamed);
        a(telling)(noted)(teller)(facts)(asked)(carry)(themeWho)(themeSpot)(known)(themeTone)(quizzed)(tiding)(matter)(spoken)(since)(query)(asker)(due)(thanked)(reply)(answering);
    }
};

enum Aim { AIM_NAME, AIM_STATE, AIM_PAST, AIM_NEWS, AIM_PLAN, AIM_ITEM, AIM_WHERE, AIM_WARN, AIM_ACCUSE, AIM_REMIND, AIM_TEASE, AIM_PRAISE, AIM_VIEW, AIM_TALE, AIM_DOING, AIM_GO, AIM_PROMISE, AIM_PAY, AIM_RECALL,
           AIM_TIDE, AIM_INTRO, AIM_SWAP, AIM_SECRET, AIM_INVITE, AIM_MOURN, AIM_ODD, AIM_QUARREL, AIM_HUMAN, AIMS };

// Something it will never forget: a second or two of its life, as it moved. Whoever was near is kept as what is different from a
// portrait of that one, every further picture as what is different from the one before: a whole scene takes about two kilobytes.
struct Moment {
    enum Kind : uint8_t { First, Glad, Afraid, Sad, Furious, Ashamed, Hurt, KINDS };
    enum With : uint8_t { Alone, Friend, Foe, TheHand };
    struct Pose { int id = 0; bool naked = false, has[2] = {}; EraserGpu g{}; FaceGpu face{}; ArmGpu arm[2]; BoxGpu box; };
    struct Cast { int32_t id; uint16_t portrait, pad; };
    static constexpr float STEP = 0.12f;      // seconds between two pictures of it
    static constexpr int BEFORE = 6, FRAMES = 22;      // it begins a little before it went deep: what happened is in the picture, not only how it looked afterwards
    uint8_t kind = 0, site = 0, place = 255, with = Alone, frames = 0;      // place: as in mind::Trace
    int other = -1;                // the one it is about
    uint32_t at = 0;               // thousandths of a day
    float weight = 0, pitch = 1;
    vec3 org;                      // everything is measured from here
    std::string says;              // what it was saying
    std::vector<Cast> cast;        // itself first
    Bytes film;
    bool wound = false;            // the roll is finished and wound up
    int tells = -1;                // says::Past: what happened, and who did it; -1: nothing that has a name
    bool bites = false;            // it was standing up to him
    float light() const;           // how it felt: above nothing is good
    template <class A> void io(A& s) { s(wound)(kind)(site)(place)(with)(frames)(other)(at)(weight)(pitch)(org)(cast)(film)(tells)(bites); }
};
struct Murmur { std::string text; int clip = -1; float sec = 0; };
struct Murmurs { std::array<Murmur, 3> of; };
struct Portrait { int32_t id = 0; Bytes film; template <class A> void io(A& s) { s(id)(film); } };
using Slots = std::vector<uint16_t>;          // one Pose, rounded
namespace film {
Slots slots(const Moment::Pose& p, vec3 org);
void write(Bytes& out, const Slots& now, const Slots& was);
void change(Bytes& out, Slots& now, const Slots& was);             // the same with what nobody would see left out
bool read(const uint8_t*& p, const uint8_t* end, Slots& io);       // io: the one before
Bytes wind(const Bytes& in);
Bytes unwind(const Bytes& in);
// All pictures of a scene, one list of numbers for each frame and each of those in it.
bool open(const Moment& m, const std::vector<Portrait>& album, std::vector<std::vector<Slots>>& out);
Moment::Pose between(const std::vector<std::vector<Slots>>& f, size_t who, float t, vec3 org);      // t in frames
}  // namespace film
// What of a life passes by, how it is looked at and what is said to it: reel.cpp.
struct ReelPlan {
    enum Theme : uint8_t { Whole, Dear, Quarrels, His, Joys, Losses, Wounds, Flight, Shame, THEMES };
    enum Lens : uint8_t { Orbit, Push, Pull, Crane, Low, Shoulder, Above, Track, Tilt, Hand, Close, Pair, LENSES };
    enum Cut : uint8_t { Light, Dark, Burn, Blink, Melt, CUTS };
    enum Tone : uint8_t { Sepia, Gold, Silver, Rose, Faint, Vivid, TONES };
    enum Pace : uint8_t { Steady, Faster, Slower, Beats, Last, PACES };
    enum Door : uint8_t { White, Pulse, Eye, Hush, DOORS };
    struct Shot { int scene = 0; Lens lens = Orbit, turn = Close; Cut cut = Light; float sec = 3, side = 1; std::array<std::array<int16_t, 2>, 3> say{}; int says = 0; };
    Theme theme = Whole;
    Tone tone = Sepia;
    Pace pace = Steady;
    Door door = White, close = White;
    std::vector<Shot> shots;
};
struct Actor;

struct Bit {                       // a severed part
    Severed s;
    int body = -1, tile = -1, id = 0;
    float days = 0, wet = 1;
    bool held = false;
    int keeper = -1;               // somebody carries it with it, for good
    vec3 restP; quat restQ;
    template <class A>
    void io(A& a) { a(s)(id)(days)(keeper)(restP)(restQ); }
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
struct Actor {
    Eraser e;
    Anim a;
    std::array<Glimpse, 14> regard_{};                 // what it makes of those round it
    std::array<Reads, 8> reads_{};                     // ... and what it takes a few of them, and the inspector, to be after
    struct Gasp { int who = -1; bool good = false; float t = 0; } gasp;      // somebody has turned out to be another than it thought
    Ways ways;                                         // what its own ways have made of it: marks.cpp
    float gaspT = 0;                                   // until it finds words for such a thing again
    float lookT = 0;
    const Glimpse* regards(int id) const;
    Glimpse& regardOf(int id);
    heart::Heart heart;            // what it feels just now, about whom; everything it shows and does agrees with that
    mind::Place place = mind::AT_BELT;
    float spotT = 0, museT = 3;    // until it looks round where it is; until something may remind it of something
    uint8_t spotNow = 255;         // Trace::place
    std::array<uint32_t, 24> recounted{};      // what it has told lately
    int recountedAt = 0;
    struct Voiced { uint32_t what = 0; int to = -1; uint32_t at = 0; int about = -1; };
    std::vector<Voiced> voiced, heardLog;      // every word it has said and to whom, and every word it has heard and from whom
    std::vector<life::Tiding> tidings;         // what it knows of what has happened
    int body = -1;
    int slot = -1;                 // tray or carton position
    int tile = -1;                 // liquid film on its skin
    bool held = false, lying = false, air = false;
    float airT = 0, groundT = 0;
    Order order;
    float think = 0;               // seconds until it reconsiders what to do
    int foe = -1;                  // whom it is dealing with
    float busy = 0;
    float tearT = 0, peckT = 0, splashed = -9;
    float flow[3] = {};            // ml of its blood that are out and have not been seen yet: in jets, down its skin, below it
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
    float jolt = 0, under = 0;     // g its body is thrown about with; how much of its mouth is in a liquid
    vec3 was_;                     // its speed a moment ago
    // ---- what it said last: the sentence it was built round (audio::Bank), the words themselves, and how they came out
    int clip = -1;
    float pitch = 1, lasting = 0, loudness = 0;
    std::string words;
    uint32_t take = 0;             // how many sentences it has said
    bool made = false;             // this one is not recorded but made on the spot
    Topic said = Topic::Count;
    Voice sound = Voice::None;     // or the cry it is uttering
    int talking = -1;              // the other one in a conversation
    uint64_t talked = 0;           // what has been spoken about today, one bit for each kind of purpose
    int lastTalk = -1;
    int jaws = -1;                 // the beast that has got it (pinned, bind 3)
    float venom = 0, bellyT = 0, pleaT = 0, standT = 0, perilT = 0, tugT = 0;   // poison in it; s until a meal of a beast comes up again
    int fled = -1, shouted = -1;   // the beast it has run away from; whom it still has something to shout at
    bool tied() const { return pinned && bind != 3; }
    struct Was { bool on = false, ill = false, hungry = false, dozes = false, board = false, shut = false, hidden = false; int met = 0; float stared = 0; } was;      // a second ago
    int refusedBy = -1;            // who has just told it that he does not want to talk
    float refusedT = 0;            // s it lets him be
    bool excused = false;          // no: it has told him itself that it has to go, and goes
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
    int rag = -1, ragOf = -1;      // a strip of cloth in its hands: the pattern, and whom it was taken from
    uint32_t lore = 0;
    int leads = 0, ammo = 0, loaded = 0;      // pencil leads; bullets broken from them; in the gun
    int wants = 0;                 // leads it is asking the inspector for
    uint32_t gifts = 0;            // kinds of things the inspector has given it, one bit each
    int gifted = -1;               // the thing it will not let go of
    std::vector<Moment> past;      // the lantern: every scene that has stayed with it
    std::vector<Portrait> album;   // those who appear in it
    std::vector<Slots> last_;      // the last picture of the one that is still going on
    struct Still { Slots s; vec3 org; };
    std::vector<Still> strip_;     // how it looked just now, the oldest first
    struct Stir { uint8_t what = 0; int by = -1; float force = 0, at = -99; };
    std::array<Stir, 8> stirs_{};  // what has just moved it
    int stirAt_ = 0;
    float lantern = 0;             // seconds since its life began to pass before its eyes
    float since = 0;               // seconds without anything to remember
    float memT = 1.5f;             // until it looks again
    int shoot = -1;                // the moment that is still going on
    float dying = 0;               // seconds left once the blood has run out
    double fading = -1e3;          // when that was last seen to (Stage::passing)
    bool farewell = false;         // has said what it had to say
    int lastFoe = -1;              // whom it was fighting a moment ago
    float foeT = 0;
    float vainT = 0;               // how long it has been looking round for one that is not where it was
    int marks = 0;                 // how often it has done something of that kind today: moves to a new place
    float span = 0;                // how long this step is meant to take
    float wayT = 0;                // seconds the way it has found still holds
    vec3 wayTo, wayAt;             // where it wants to be; the next corner on the way there
    struct Path { vec3 from, to; int who = -1; float far = 0, t = -9; };
    std::array<Path, 12> paths;    // ways it has just looked along, and how long they are
    struct Did { Act act = Act::Count; double at = -1e3; };
    struct Sight { int id = -1; double at = -1e3; };
    struct Been { vec3 p; double at = 0; };
    struct Spoke { Topic t = Topic::Count; double at = 0; };
    std::array<Did, 10> did;       // its last gestures, what it has looked at, where it has been, what it has said
    std::array<Sight, 6> sights;
    std::array<Been, 5> been;
    std::array<Spoke, 8> spoke;
    struct Mouthed { uint32_t key = 0; double at = -1e4; };      // its last sentences, word for word: nobody says the very same thing over and over
    std::array<Mouthed, 40> mouthed;
    double fought = -1e3, argued = -1e3;
    float beat[2] = {};            // where the noise of its present gesture is in its course
    Act beatOf = Act::Count;
    double shifted = 0;            // when it last moved its weight
    float idle = 1;                // seconds to the next small movement
    int rank = 0;                  // of what it is saying now
    float cutT = 0, cried = -99, ached = -99;                // seconds before a scream may break off its own words again
    float breath = 0;              // seconds before it says the next thing
    float mute = 0;                // has nothing more to say of its own accord
    // ---- what it has to say to him: speak.cpp
    int8_t addr = -1, wishes = -1; // the feeling it is speaking to him from; what it would like of him
    float hopeT = 0, sayT = 0;     // for so long it waits for his answer; how much has piled up
    uint8_t unheard = 0, stole = 0;                  // how often he did nothing; 1: has eaten of his food, 2: has been away without a word
    std::array<uint32_t, 55> toldHim{};              // when it last told him which reason (says::HuWhy)
    float turnT = 0;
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
    vec3 nail[2];                  // where its hands are nailed down
    float nailed[2] = {};          // and how far they are: 1 for good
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
    float gas = 0, gasMax = 0.8f;  // what is brewing in there; when it will out
    float windT = 0, windP = 0, windAt = 0;      // it is coming out: seconds left, how strongly, how long altogether
    uint8_t windK = 0;             // 0 plain 1 long 2 squeaking 3 silent
    float clench = 0, unclench = 0;              // holds it in for so long; has held it in for so long
    float blush = 0; int8_t airs = -1;           // until it has something to say to that; how it takes it
    float brim = 0, fright = 0;                  // how long it has been full to the brim; how much terror has loosened it
    float dousedT = 0;             // drops of water until it minds again
    float leak = 0, urge = 0, runs = 0;          // it could not hold its water; how badly it needs to; the stream it has running
    float illWas = 0, sickSay = 0, shunT = 0;    // how ill it was when it last spoke of it; until it thinks again of keeping away
    // ---- what they get up to: outlaws.cpp
    float outcast = 0;                           // the others have turned it out; seconds
    float cheatT = 0, oddT = 3, webT = 0, bodyT = 0, makeT = 0, tattle = 0, spare_ = 0;
    int cheat = -1;                              // whom it has taken crumbs from for a way out that it is going to give away; or who has taken them from it
    int payback = -1; float paybackT = 0;        // who told on it, and when it will see to that
    bool carriesFly = false;
    std::vector<int> wowed;                      // the strange ones it has already gaped at
    int fused = -1;                              // whom it has grown together with, and whose legs decide at the moment
    bool fuseLead = false;
    float fuseT = 0, strain = 0, nearT = 0;
    float missT = 0;                             // so long the other one has been nowhere to be seen
    bool climbs = false;           // held up by its own hands
    bool loud = true, pocketAsk = false;         // calls for help, or would rather not be found; which of two gestures is next
    bool lodger = false, stray = false;          // lives behind the crates in the factory; did not find its way back last night
    bool paired = false;
    struct Spin { uint8_t deed = 255; int who = -1; float t = -9; int n = 0; vec3 at; } spin;      // what it was last told to do, see Stage::queue
    float yearnT = 6, paneT = 0;                 // when it next goes to look for a friend in the other house; so long with its hands on the glass
    float outT = 0, signT = 0, begT = 4;         // so long out of the glass house by its own will; making signs; asking to be taken along
    vec3 fuseAt; quat fuseQ;                     // where it hangs on the other one, in his frame
    // ---- in company: band.cpp, ground.cpp, rescue.cpp
    uint8_t crewKind_ = 255, crewRank = 0;       // which sort of group; 1 one of them, 2 has made a name for itself, 3 at the head
    float merit = 0, drill = 0;                  // what it has done for the others lately; how well it has learned to work with them, 0..1
    int warnWho = -1, warnStep = 0, greeted = -1;
    float warnT = 0, turfT = 5, dressT = 3;
    struct Lost { bool on = false; vec3 at; int by = -1; float t = 0; } lost;            // ground that was taken from it
    struct Fetch { int id = -1, whom = -1; float t = 0; } fetch;                          // the cloth it is on its way to
    struct Rescue { int id = -1, how = 0, rounds = 0, leaps = 0, t0 = 0; float t = 0, wait = 0, love = 0; bool back = false, freed = false; vec3 last; } saves;
    std::array<float, size_t(Notice::Count)> notedT{};      // what it has just reacted to
    float awareT = 0, caredT = 0, wellT = 0;
    float sated[size_t(Care::Count)] = {};       // the same kindness over and over
    double satedAt[size_t(Care::Count)] = {};
    int toolSeen = 0;
    std::vector<std::pair<int, double>> met;     // when it was last near somebody
    double metAt(int id) const { for (auto& k : met) if (k.first == id) return k.second; return 1e18; }        // never: that is no reunion
    void meet(int id, double at) { for (auto& k : met) if (k.first == id) { k.second = at; return; } if (met.size() < 40) met.push_back({id, at}); }
    // How it bears pain and fear at the moment, see agony.cpp
    struct Agony { int by = -3; float byHand = 0, thrash = 0; int pleas = 0; Topic said = Topic::Count; Act acts[3] = {Act::Count, Act::Count, Act::Count}; float hit = 0, wait = 0, level = 0, after = 0, hoarse = 0, strain = 0, choke = 0, air = 1, force = 0, fear = 0, dreadT = 0, last = 0; int kind = 0, step = 0, stage = 0, peak = 0; mind::Part part = mind::P_CHEST; bool froze = false; } agony;
    // Without its sleeve, see shame.cpp: who did it, how long it wails and hides, how deep it goes; and what it makes of others who are in that state
    struct Bare { int by = -2, n = 0, used = 0, by2 = -1, of = -1; float deep = 0, fit = 0, hide = 0, word = 0, gest = 0, found = 0, look = 0, tell = 0; double jeerAt = -1e3, again = -1e3; bool away = false, hates = false, swore = false; } bare;
    Oath oath;                     // what it has sworn to the human
    // ---- its life beyond the moment, see life.h
    life::Squalor squalor;         // how dirty it is where it stands, and why
    float gropeT = 0, trip = 0;    // in the dark: until it feels its way again; how near it is to falling
    int bites = 0;                 // how much it has eaten of the one before it
    life::Dear dear;
    life::Keep keep;
    life::Atlas atlas;
    life::Aims aims;
    life::Tour tour;               // on its own feet, far from home
    float penT = 0, freeT = 0;     // so long shut in or in his hand; so long out of it
    int doneSeen = 0;              // the last thing it did that the others have watched
    bool sold = false;             // has once been let go of by its owner
    int war = -1;                  // the community it is under arms for; which part it has, life::War::Role; who is getting it out of here
    uint8_t warRole = 0;
    int ledBy = -1;
    int warN = 0;                  // how often it has struck, or argued, in this undertaking
    float warT = 0;                // it has said no: nobody asks again so soon
    vec3 wedgeP;                   // has not got away from here for so long, and how often it has had to jump
    float wedgeT = 0;
    int wedged = 0, hushed = 0;
    uint8_t said_ = 0;             // which reasons have been put to it already
    uint8_t agreed = 0;            // life::Board::Plan it has given its word on, for so many seconds
    float agreedT = 0, seekT = 0, begT_ = 0, begW_ = 0;
    int seeks = -1, turnedDown = 0;        // the community that is to look it over; how often it has been sent away
    std::vector<int> nosed;        // whiffs it has already taken in
    bool rite = false;             // has been called to stand round a dead one
    bool keepsWith(int id) const { return keep.how != life::Keep::None && keep.who == id; }
    float burn = 0, burnT = 0, burnWay = 0;        // how scorched it is
    float grabT[2] = {};           // somebody has hold of that arm
    float wants_ = 0, spill = 0, kinT = 0;         // a fruit held out to it; a blow on a full belly; has just found a family
    uint8_t bind = 0;              // what keeps it where it is: 1 needles 2 ropes
    int gang = -1;                 // whom it follows; itself: the leader
    int ward = -1;                 // whom it protects for pay
    float wardT = 0;
    vec2 purse;                    // ml of white and black crumbs it carries
    int relic = 0;                 // a dead one's sleeve it keeps (Loose::id)
    std::vector<Bit> packBits;     // what it carries of somebody goes along from place to place
    std::vector<Loose> packLoose;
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
    void io(A& s) { s(e)(place)(slot)(visits)(passed)(escapee)(homeOwned)(will)(tale)(item)(gang)(crewKind_)(crewRank)(merit)(drill)(purse)(relic)(packBits)(packLoose)(bolted)(pinned)(reunion)(step)(wise)(restP)(restQ)(loss)(mate)(vow)(turf)(putty)(rag)(lore)(leads)(ammo)(loaded)(wants)(gifts)(gifted)(dying)(farewell)(belly)(bladder)(burn)(bind)(pacts)(ken)(past)(album)(voiced)(heardLog)(tidings)(cheat)(payback)(wowed)(fused)(fuseLead)(fuseAt)(fuseQ)(lodger)(stray)(loud)(oath)(dear)(keep)(atlas)(aims)(tour)(sold)(seeks)(turnedDown)(unheard)(stole)(toldHim)(ways); }
};
struct Thing {                     // toys and weapons
    enum Kind : uint8_t { Ball, Block, Eyeball, Putty, Gun, Needle, Blade, Lead, Bale, Mikan, Chip } kind = Ball;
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
// One blow, one white crumb. See server.cpp.
struct Server {
    struct Drop { vec3 p, v; float t = 0; int from = -1; };
    bool there = false;
    vec3 at;
    float push = 0, bossT = 0, said = 0;       // how far the knob is in
    int boss = -1;                 // keeps it for himself
    std::vector<int> line;         // in order; the first one stands at it
    std::vector<Drop> falling;
    int hits = 0, shared = 0, kept = 0, waited = 0, fights = 0, paid = 0;      // (counted for the tests)
};
// They sit in a ring and settle what is to be done. See commune.cpp.
struct Council {
    int step = -1;                 // -1 nobody is sitting 0 gathering 1 wishes 2 for and against 3 settled 4 off they go
    std::vector<int> ring;
    int turn = 0, lead = -1, speaker = -1, top = 0;
    vec3 at;
    float t = 0, wait = 25;
    bool said = false, settled = false;
    life::Board board;
};
struct Parley { int step = -1, commune = -1, a = -1, b = -1; float t = 0, wait = 0; };      // somebody asks to be let in
// Goes its round and sees nothing that small. See fauna.cpp.
struct Car {
    int round = 0;
    float s = 0, v = 0, wait = 0;  // how far round it is, in quarters of a metre
    uint8_t kind = 0, paint = 0;
    vec3 p;
    float h = 0, roll = 0, held = 0, noise = 0;
    float away = 0;                // it backs off so many metres still
    bool in = false;               // it has been let into the crossing
    float steer = 0, nod = 0;      // how far the front wheels are turned; how far it dips
    float blind = 0, hurt = 0;     // he looks at his telephone; it has been run into, or has run into somebody
};
namespace living { struct Figure; }
struct BoxGpu;
// Somebody on the way through the town. See folk.cpp.
struct Folk {
    int model = 0;
    float tall = 1.7f, pace = 1.3f;                 // metres; metres per second
    stride::Walk w;
    int from = 0, to = 1;                           // the two places it is between
    float along = 0, aside = 0;                     // metres from the first of them; how far it keeps from the middle
    float wait = 0, still = 0, look = 0, noise = 0;
    uint8_t mood = 0, seen = 0;                     // 0 on its way 1 waits at the kerb 2 crosses 3 stands and looks
    int id = 0, turn = 0;
    uint8_t job = 0, step = 0;                      // folk::Job; how far it has got with it
    float t = 0, tempo = 0;                         // since when; how fast
    vec3 goal;
    int with = -1;
};
// What happens in the street now and then (trouble.cpp): two cars that touch, somebody who falls, one who runs off with something, a quarrel.
struct Mishap { int kind = 0, step = 0, a = -1, b = -1; float t = 0, wait = 25; vec3 at; };
struct Ball { vec3 p, v; quat q; int to = 0; float rest = 0; };
extern const vec3 WEB_AT;           // the middle of the spider's web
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
    int germ = -1;                                 // plague::Germ on its feet
};
struct Crumbs { vec3 p; float ml = 0; bool black = false; int food = 0, owner = -1; bool rubbed = false; vec3 v; };      // food 0 crumbs, 1 noodles, 2 drink; owner: somebody's store; rubbed: off somebody, by the inspector

// What one frame produces for the eyes, the ears and the hand.
struct Fx {
    std::vector<SoundReq> sounds;
    float buzz = 0;                // haptic strength wanted this frame
    int buzzKind = 0;              // 0 tick, 1 thud, 2 heavy
    std::vector<int> clearTiles;
    void play(Snd s, vec3 at, float gain = 1, float pitch = 1, float reach = 0.55f) { sounds.push_back({s, -1, at, gain, pitch, -1, 0, 0}), sounds.back().reach = reach; }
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
// It is a thing with weight and walls: it can be lifted, tipped, shaken, dropped, and put down anywhere.
const vec3 POD_AT{0.135f, -0.125f, 0.162f}, POD_H{0.052f, 0.046f, 0.044f};      // where it stands when it is new; half its inside
constexpr float POD_T = 0.0015f, POD_MASS = 0.19f;
constexpr int POD_ID = -7, HOUSE_ID = -8;      // phys::Body::user of the two vessels
constexpr int JUICE = -9;          // owner of a drop that is neither blood nor plain water

// One head for all of them: so many units of thought a second. See heads.cpp.
struct Heads {
    static constexpr float LOOK = 4, WAY = 2;      // what one look at everything that can be done costs; what looking for a way costs
    float rate = 2400;             // units a second
    float power = 1;               // more when the machine has time to spare, less when it runs hot
    float reach = 1;               // how far plans are thought ahead, on top of that (tests)
    long deep = 0;                 // thoughts that went into plans
    float pool = 200, claimed = 0, next = 0;
    static constexpr int DEEP = 60;               // so many think things through at a time; the others go on with their lives on less
    std::vector<std::pair<int, float>> heard;     // who has asked for how much in this round
    float bar = 0, round = 0.7f;                  // below that much need only one look at a time
    float spent = 0, perSecond = 0, unused = 0, second = 1;
    long looks = 0, through = 0;   // so many times one of them has thought; so many possibilities thought through
    void fill(float dt);
};
class Stage {
  public:
    double unseen_ = 0;            // seconds it has gone on by itself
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
    bool podThere = false, podOpen = false;      // a clear little room for two; whether it is unlocked
    float podDoorA = 0, podLid = 0, podLidA = 0; // how far its door is open; seconds the lid is still held open; how far that is
    vec3 podP = POD_AT + vec3{0, POD_H.y + POD_T, 0}, podA;      // its middle; how it is being jerked about
    quat podQ;
    int podBody = -1;
    float podRough = 0;                          // how wild it is in there, 0..1
    int podAt_ = -1, houseBody_ = -1, shellN_ = 0;           // the first of its walls; the big glass house, and how many walls and floors that has
    vec3 shakeTo, shakeP, shakeV, shakeA;        // the whole glass house, shoved about on its stand
    phys::World phys;
    Fluids fluids;
    std::vector<Misdeed> misdeeds;
    TilePool* tiles = nullptr;
    Heads ownHeads;                // when it stands alone
    Heads* heads = &ownHeads;
    Rng rng;
    Reason why;                    // for what happens to nobody in particular
    float age = 0;                 // 0 pristine .. 1 ruined
    float dark = 0;
    float time = 0;
    int day = 0;
    vec3 eye;
    int* nextId = nullptr;
    const audio::Bank* bank = nullptr;           // what they can say; without it they only move their lips
    const audio::Takes* takes = nullptr;         // the recordings of it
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
    static bool rings(const Moment& m);
    Line captionOf(const Actor& a, const Moment& m) const;
    ReelPlan planReel(const Actor& a) const;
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
    float stale(const Actor& a, int to, int move, int arg) const;
    bool remark(Convo& c, Actor& me, Actor& you, Line& out);
    void overheard(Convo& c, Actor& by, Actor& to, const Line& l, Fx& fx);
    void happen(Happening::Kind k, int who, vec3 at);
    std::vector<Happening> events_;
    // ---- gut.cpp: wind and water
    struct Whiff { vec3 p; float s, t; int from, id; bool loud; };       // s: strength; spreads as gases do
    std::vector<Whiff> whiffs_;
    int whiffId_ = 0, winds[4] = {}, puddles = 0, denied = 0, noses = 0;      // (counted for the tests)
    float smellAt(const Whiff& w, vec3 p) const;
    void gut(Actor& a, float dt, Fx& fx);
    void breakWind(Actor& a, float force, Fx& fx);
    void airs(float dt, Fx& fx);
    void makeWater(Actor& a, float flow, float dt, Fx& fx);
    bool among(const Actor& a, float r, Actor** near = nullptr);          // is anybody there who would notice?
    // ---- needs.cpp
    std::vector<life::Wet> wets;                                          // where somebody has made water
    int falls_ = 0, outbursts_ = 0, feasted_ = 0;                         // (counted for the tests)
    void squalor(Actor& a);
    void puddle(vec3 p, float ml, int from);
    void drying(float dt);
    float famished(const Actor& a) const;                                 // so hungry that it has no friends any more: from about 0.9 on
    void regrow(Actor& a, float ml, Fx& fx);
    void needs(Actor& a, float dt, Fx& fx);
    vec3 abroadFrom(const Actor& a, vec3 from) const;
    bool dislikes(const Actor& a, const Actor& o) const;
    bool sensed(const Actor& a, vec3 p, int who) const;
    void needsNight();
    // ---- aims.cpp: what it is after, where it has been, and what it learns from watching
    int freed_ = 0, copied_ = 0;                                          // (counted for the tests)
    bool visit(Actor& a, life::Spot s, int poi, vec3 p, float weight);
    void takeIn(Actor& a, int which, Fx& fx);
    void remarks(Actor& a, float dt, Fx& fx);
    void freedom(Actor& a, float dt, Fx& fx);
    void aiming(Actor& a, float dt);
    void station(const Actor& a, will::Wants& w) const;       // what counts where it lives
    void character(Actor& a);
    int faded_[will::DEED_COUNT] = {};                        // left off because it no longer felt like it
    bool menacedOrSeen(const Actor& a) const;
    void aimTalk(Actor& a, float dt, Fx& fx);
    int dreamt(const Actor& a, const Actor* to) const;
    void imitate(Actor& a, will::Deed d, float outcome);
    void hearsayNight();
    // ---- what it lives for: dreams.cpp
    void dreamAims(Actor& a) const;
    uint32_t grasps(const Actor& a, const will::Yearning& w) const;
    void kindle(Actor& a, const mind::Trace& t);
    void greatens(Actor& a, will::Yearning& x);
    void conceive(Actor& a, will::Dream d, int who, int thing, float force, const mind::Trace* why);
    float supposed(const Actor& a, const Actor& o, mind::Trait t) const;
    void reckon(Actor& a, const will::Yearning& w, std::vector<float>& cost);
    void devises(Actor& a, will::Yearning& w);
    void thwarted(Actor& a, will::Yearning& w, bool tried);
    void renounce(Actor& a, will::Yearning& w);
    void fulfilled(Actor& a, will::Yearning& w, Fx& fx);
    void steps(Actor& a, will::Deed d, int who, float outcome);
    bool suits(const Actor& a, const will::Yearning& w, const will::Means& y, int who) const;
    const will::Yearning* behind(const Actor& a, const will::Offer& o) const;
    float longs(const Actor& a, const will::Offer& o) const;
    void seekOffers(Actor& a, std::vector<will::Offer>& out);
    void broods(Actor& a, float dt, Fx& fx);
    void ponders(Actor& a);
    struct Dreams {                // what has become of all these wishes
        int born = 0, big = 0, clash = 0, plans = 0, steps = 0, blank = 0, taken = 0, changed = 0, given = 0, turned = 0, faded = 0, done = 0, nights = 0, said = 0;
        std::array<int, size_t(will::DREAMS)> of{};
        std::array<int, size_t(will::Insight::KINDS)> kinds{};
    } dreams_;
    // ---- commune.cpp: meetings, and those who belong together
    Council council;
    Parley parley;
    std::vector<life::Board::Task> plans;                                 // settled, and waiting for an open door
    std::vector<life::Commune> communes;
    int communeId_ = 0;
    float communeT_ = 0, foundT_ = 12, agreed_ = 0;
    // (counted for the tests)
    int councils_ = 0, broken_ = 0, wishes_ = 0, settled_ = 0, parties_ = 0, together_ = 0, ayes_[3] = {}, promises_ = 0;
    int begun_ = 0, asked_ = 0, toldOf_ = 0, admitted_ = 0, refused_ = 0, thrownOut_ = 0, outcasts_ = 0, meetings_ = 0, missedIt_ = 0, successions_ = 0, dissolved_ = 0, spread_ = 0, pleads_ = 0, takenBack_ = 0;
    float wants(const Actor& a, life::Board::Plan p) const;
    bool able(const Actor& a, life::Board::Plan p) const;
    int placeFor(life::Board::Plan p, const std::vector<Actor*>& who);
    bool maySit(const Actor& a) const;
    void councilOffers(Actor& a, std::vector<will::Offer>& out);
    void councilOpen(Actor& lead, const std::vector<int>* only, Fx& fx);
    bool sits(Actor& a, float dt, Fx& fx);
    void counselling(float dt, Fx& fx);
    void carryOut(life::Board& b, Actor& lead, Fx& fx);
    float promised(const Actor& a, will::Deed d) const;
    void plansWait(Fx& fx);
    bool calledUp(const Actor& a) const;
    life::Commune* communeOf(int id, int scale = -1);
    const life::Commune* communeOf(int id, int scale = -1) const { return const_cast<Stage*>(this)->communeOf(id, scale); }
    life::Commune::Scale scaleFor(const Actor& a) const;
    void founds(life::Commune::Scale s, Fx& fx);
    int deputy(const life::Commune& c);
    int meetsAt(const life::Commune& c);
    float examined(const life::Commune& c, const Actor& a);
    void admit(life::Commune& c, Actor& a, Actor& by, Fx& fx);
    void minutes(life::Commune& c, const std::vector<Actor*>& in, Fx& fx);
    void approaches(float dt, Fx& fx);
    void homeless(Actor& a, Fx& fx);
    void expel(life::Commune& c, int id, Fx& fx);
    void community(float dt, Fx& fx);
    void met(life::Commune& c, Fx& fx);
    bool begsHome(Actor& a, float dt, Fx& fx);
    void takenBack(Actor& a, float dt, Fx& fx);
    void settle(std::unique_ptr<Actor> up, int den);
    // ---- wild.cpp, fauna.cpp: the world beyond the table
    std::vector<std::unique_ptr<Actor>> rovers;                           // on their way, too far off to be seen: points on the net of ways
    vec3 watcher{0, 0.3f, 1};                                             // where the one who looks on is, in the world
    std::vector<Car> cars;
    std::vector<Folk> folk, players, keepers;      // on their way through the town; those who are in the park; and in the shop
    float sellT = 0;                                                      // the one at the till is busy so many seconds still
    Mishap mishap;
    Ball ball;
    float sunHour = 12;                                                   // the hour out of doors
    vec3 gaze{0, 0, -1};                                                  // where he who looks on is looking, level
    float lights = 0;                               // the clock of the traffic lights, that of the picture
    std::vector<life::Beast> beasts;
    int beastId_ = 0, beastTurn_ = 0;
    // (counted for the tests)
    int trips_ = 0, solo_ = 0, detours_ = 0, lostHold_ = 0, homecomings_ = 0, reached_ = 0, strayed_ = 0, drains_ = 0, climbed_ = 0, scaled_ = 0;
    int fallen_ = 0, run_ = 0, hunted_ = 0, starved_ = 0, born_ = 0, repelled_ = 0, bitten_ = 0, ticks_ = 0, grabbed_ = 0, survived_ = 0;
    std::array<int, 64> attacks_{};
    static int crossing(vec3 p);                                          // the nearest node of the net
    static bool route(int from, int to, std::vector<uint16_t>& path);
    bool setOut(Actor& a, int goal, uint8_t plan, int party);
    void turnBack(Actor& a);
    int wish(Actor& a);
    bool mayLeave(const Actor& a) const;
    void journeyOffers(Actor& a, std::vector<will::Offer>& out);
    bool journey(Actor& a, float dt, Fx& fx);
    void scale(Actor& a, vec3 to, bool slip);
    void scaling(Actor& a, float dt, Fx& fx);
    static uint8_t wayNext(const life::Tour& t);
    void sights(Actor& a, float dt, Fx& fx);
    void arrived(Actor& a, Fx& fx);
    std::vector<Actor*> party(const Actor& lead);                         // everybody who goes with it, itself too
    Actor* someone(int id);                                               // here or out there
    Actor& someoneOr(int id, Actor& a) { Actor* o = id >= 0 ? someone(id) : nullptr; return o ? *o : a; }
    void outOfSight(int id);
    bool inSight(size_t i);
    void drift(Actor& a, float dt, Fx& fx);
    void fallsIn(Actor& a);
    void down(Actor& a, float dt, Fx& fx);
    void vagrant(Actor& a, float dt, Fx& fx);
    void perish(Actor& a, int by, Fx& fx);
    void roam(float dt, Fx& fx);
    void roamNight(Fx& fx);
    void traffic(float dt, Fx& fx);
    void people(float dt, Fx& fx);
    void tend(float dt, Fx& fx);                                          // the shop: play.cpp
    void play(float dt, Fx& fx);                                          // the park: play.cpp
    void trouble(Folk& f, float dt, Fx& fx);                              // somebody something is the matter with: trouble.cpp
    void mishaps(float dt, Fx& fx);
    bool posture(const Folk& f, stride::Shape& s) const;                  // whoever does not walk or stand
    bool gesture(const Folk& f, stride::Grasp& h) const;                  // what the hands are at while he does
    void drawPlay(std::vector<living::Figure>& out, vec3 eye) const;      // swings, balls, bags
    void drawFolk(std::vector<living::Figure>& out, vec3 eye) const;
    void shadeFolk(std::vector<BoxGpu>& out, vec3 eye) const;
    void fauna(float dt, Fx& fx);
    void faunaNight();
    void populate();
    static const char* beastName(int kind);
    static int beastKinds();
    vec3 lairOf(int kind, int family) const;
    void beastBorn(int kind, int family, vec3 at, float age);
    bool spies(life::Beast& b);
    void stalks(life::Beast& b, Fx& fx);
    void carries(life::Beast& b, float dt, Fx& fx);
    // ---- hunters.cpp: what comes into the works, and at home the spider
    enum : int { CAT = 10, RAT = 13, GIANT = 40, VENOM, WORM, HOUSE };
    bool predators = false;                    // the game lets them in
    std::vector<life::Beast> hunters;
    float hunterT_ = 0, uproar = 0;             // s for which they all shout at once
    int alarms_ = 0, stood_ = 0, abandoned_ = 0, pulled_ = 0, slain_ = 0, poisoned_ = 0, hunts_ = 0, shaken_ = 0, dragged_ = 0, eaten_ = 0, blows_ = 0, ate_ = 0, saved_ = 0;
    vec3 denOf(const life::Beast& b) const;
    life::Beast* hunter(int id);
    void huntersBorn();
    bool prowls(life::Beast& b, vec3 to, float speed, float dt);
    bool spots(const life::Beast& b, const Actor& a) const;
    float strengthOf(const life::Beast& b) const;
    static int beastWord(int kind);
    static float beastLen(const life::Beast& b);
    void takesStand(Actor& o, life::Beast& b, Actor* prey, Fx& fx);
    void raises(life::Beast& b, Actor* prey, Fx& fx);
    void grips(life::Beast& b, Actor& a, Fx& fx);
    void looses(Actor& a);
    void bites(life::Beast& b, Actor& a, float mm, Fx& fx);
    void beaten(life::Beast& b, Actor* prey, Fx& fx);
    void devours(Actor& a, const life::Beast& b, int rank, Fx& fx);
    void hunting(float dt, Fx& fx);
    void mouths(life::Beast& b, Actor& a, float dt);
    void pleads(life::Beast& b, Actor& a, float dt, Fx& fx);
    bool fends(Actor& a, float dt, Fx& fx);
    void preyOffers(Actor& a, std::vector<will::Offer>& out);
    static constexpr int SKINS = 48 * 16;
    static std::array<int, SKINS> skins;       // the meshes of the animals' pieces; none: they are put together from balls
    static std::string skinName(int i);
    void zoo(int first, int n, vec3 eye, float yaw, bool aloft);
    void drawWild(vec3 cam, float now, const std::function<void(int, const mat4&, vec4, float)>& put) const;      // 0 van 1 small car 2 wheel 3 ball; from 1000 on: a mesh by its number
    // ---- server.cpp
    Server server;
    // ---- what a community does to him, or against him, on this stage. See raids.cpp.
    struct Storm {
        bool on = false, back = false, done = false;
        uint8_t aim = 0;
        int commune = -1, lead = -1, hits = 0, freed = 0, men = 0, lost = 0;
        float t = 0, call = 0, jam = 0, wait = 0;      // jam: how far the drive has been wrecked, 0..1
        vec3 way, mark;            // where they came in; the thing they are after
        std::vector<int> out;      // gone out that way since the game last looked
        template <class A> void io(A& s) { s(on)(back)(done)(aim)(commune)(lead)(hits)(freed)(men)(lost)(t)(jam)(way)(mark)(out); }
    } storm;
    struct Held { int id; uint8_t site; float state; };      // somebody up there or down there, as far as it is known here
    std::vector<Held> held_;
    float stings = 0;                         // what his hand has been given since the game last looked
    int storms_ = 0, rescued_ = 0, argued_ = 0, refusedHelp_ = 0, coups_ = 0, conscripts_ = 0, applied_ = 0;
    void wronged(Actor& a, float how);        // he has laid hands on one of theirs
    bool willing(const life::Commune& c, const Actor& a) const;
    bool fit(const Actor& a) const;
    void regime(life::Commune& c, const std::vector<Actor*>& in, Fx& fx);
    void warCouncil(life::Commune& c, const std::vector<Actor*>& in, Fx& fx);
    bool marchTo(Actor& a, vec3 goal, int lead);
    void campaign(life::Commune& c, float h, Fx& fx);
    void storming(float dt, Fx& fx);
    void afar(float dt, Fx& fx);
    bool afar_ = false;                       // he is not at home
    bool raids(Actor& a, float dt, Fx& fx);
    bool saves(Actor& a, float dt, Fx& fx);
    bool withdraws(Actor& a, float dt, Fx& fx);
    void frees(Actor& a, float dt);
    bool besides(const Actor& o, vec3 from, vec3& at) const;
    Actor* captive(Actor& a);
    float persuaded(const Actor& o, const Actor& by) const;
    void familyNight();
    void cheer(const std::vector<Actor*>& in, const Actor& to, Move m, int arg, float after);
    float m_free_ = 0;
    bool penned(vec3 p) const;                                            // on the tray of the inspected ones
    vec3 inPen(vec3 p) const;
    bool rooted(const Actor& a) const { return site == FACTORY && a.place != mind::AT_LOOSE && a.place != mind::AT_TRAY; }      // stands where it has been put
    void serverBuild();
    void serverToys();
    vec3 serverPlace(int n) const;
    int serverTurn(int id) const;
    void serverTick(float dt, Fx& fx);
    void serverHit(Actor& a, Fx& fx);
    void serverOffers(Actor& a, std::vector<will::Offer>& out);
    bool atServer(Actor& a, float dt, Fx& fx);
    // ---- dear.cpp: what it loves, and the dead it goes on living with
    int takings_ = 0, returned_ = 0, guardedDead_ = 0, robbedDead_ = 0, kept_[4] = {}, tokens_ = 0, tookOf_[3] = {}, communions_ = 0, rites_ = 0;      // (counted for the tests)
    float hauled_ = 0;
    void dears(Actor& a, float dt, Fx& fx);
    void bereft(Actor& a, int what, int by, Fx& fx);
    void regained(Actor& a, int what, Fx& fx);
    void yieldDear(Actor& o, Actor& a, Fx& fx);
    void keeping(Actor& a, float dt, Fx& fx);
    bool memento(Actor& a, Actor& o, float urge, Fx& fx);         // takes something of the dead one along, if that is like it
    life::Keep::How keepsHow(const Actor& a, const Actor& o) const;
    void tug(Actor& o, vec3 want, float dt);
    bool dragDead(Actor& a, Actor& o, vec3 to, float reach, float dt, Fx& fx);
    bool cherished(Actor& a, Actor* o, vec3 at, float dt, Fx& fx);
    void dearNight();
    // ---- band.cpp
    std::vector<Crew> crews;
    std::vector<Team> teams;
    struct Cue_ { float wait; int id, crew, doing, beat, index; float late = 0; };
    std::vector<Cue_> crewDue_;
    std::vector<std::pair<int, int>> votes_;       // in which group, for whom
    float crewT_ = 0, teamT_ = 0;
    int founded_[Crew::KINDS] = {}, doings_[Crew::DOINGS] = {}, crewBeats_ = 0, crowns_ = 0, meals_ = 0, scolded_ = 0, offered_ = 0, extorted_ = 0, oaths_ = 0, honoured_ = 0, expelled_ = 0, joined_ = 0, marches_ = 0;
    int musters_ = 0, orders_[Team::TASKS] = {}, tasksDone_[Team::TASKS] = {}, refusals_ = 0, rescues_ = 0, failed_ = 0, called_ = 0;
    bool line() const { return site == FACTORY; }
    Crew* crewOf(const Actor& a);
    std::vector<Actor*> members(const Crew& c);
    Crew::Kind crewKind(const Actor& lead);
    void enthrone(Crew& c, Actor& next);
    void rollCall();
    bool spare(const Actor& a) const;
    static bool engaging(will::Deed d);
    bool rouses(const Actor& a) const;
    void aside(Actor& a);                          // breaks off the conversation it is in
    void crewOpen(Crew& c, Crew::Doing d, int subject);
    void crewDeed(Crew& c, Actor& a, int deed, int index, Fx& fx);
    void crewThink(Crew& c, Fx& fx);
    void crewing(float dt, Fx& fx);
    void assemble();
    void belong(Actor& a, float dt, Fx& fx);
    float plight(const Actor& v) const;
    void muster(float dt, Fx& fx);
    // ---- speak.cpp
    float addressT_ = 0, clockOf = 12;             // the hour on the wall
    int addressed_[8] = {}, reasonsTold_[55] = {}, answeredHim_ = 0;
    std::array<float, 55> reasons(const Actor& a) const;
    bool hears(const Actor& a, vec3& at) const;
    void address(float dt, Fx& fx);
    static heart::Mask keyOf(int k);
    bool moved0(const Actor& a, int k) const;
    bool speakTo(Actor& a, int what, Fx& fx);
    void heardBy(Actor& a, Care c, Fx& fx);
    bool onTable(vec3 p) const { return site != HOME || (std::fabs(p.x) < 0.76f && std::fabs(p.z) < 0.48f && p.y > lo.y - 0.05f && p.y < lo.y + 0.9f); }
    vec3 onFloor(vec3 p, vec3 from) const;         // the nearest place to p on the floor `from` is on
    // ---- ground.cpp
    struct Reply { float wait; int id, host, what; };
    std::vector<Reply> turfDue_;
    int lostTurf = 0, retakes_ = 0, won_ = 0, marked_ = 0, guests_ = 0, trespasses_ = 0, evictions_ = 0, presents_ = 0, left_ = 0;
    float prime(const Actor& a, vec3 p) const;
    void border(vec3 at, float how);
    float borderLeft(vec3 at) const;
    void ousted(Actor& a, Actor* by, Fx& fx);
    void ground(Actor& a, float dt, Fx& fx);
    void turfAnswers(float dt, Fx& fx);
    // ---- outlaws.cpp: a court of their own, a way out, a pet, a swindle, two grown together, what a body is good for
    float sentenceT_ = 0, mouldT_ = 0, dug_ = 0;
    float signWait_ = 0, signGone_ = 0; int signer_ = -1; bool signOn_ = false;
    int risings_ = 0, signals_ = 0, clears_ = 0, returns_ = 0, taught_[3] = {}, lores_[8] = {};
    void signals(float dt, Fx& fx);
    void lore(Actor& a, float dt, Fx& fx);
    bool homeward(Actor& a, float dt, Fx& fx);
    int trials_ = 0, verdicts_[2] = {}, wrongs_ = 0, informed_ = 0, paybacks_ = 0, swindles_ = 0, odd_ = 0, pets_ = 0, guarded_ = 0, fed_ = 0, snared_ = 0, shields_ = 0, steps_ = 0, pillows_ = 0, made_[2] = {}, fusions_ = 0, torn_ = 0, moulded_ = 0;
    void mischief(Actor& a, float dt, Fx& fx);
    void inform(Actor& a, Actor* v, Fx& fx);
    bool outlaw(Actor& a, Actor* o, float dt, Fx& fx);
    void courtOpen(Actor& accuser, Actor& accused, int crime, bool truly, Fx& fx);
    void courting(float dt, Fx& fx);
    void fuse(Actor& a, Actor& b);
    void unfuse(Actor& a, bool torn, Fx& fx);
    void joined(float dt, Fx& fx);
    void weave(float dt, Fx& fx);
    void outlaws(float dt, Fx& fx);
    // ---- care.cpp
    int cares_[size_t(Care::Count)] = {};
    void tended(Actor& a, Care c, float k, Fx& fx);
    bool feedBy(Actor& a, float ml, bool black, int food, Fx& fx);
    // ---- aware.cpp
    int notices[size_t(Notice::Count)] = {}, warned_ = 0, shared_ = 0;
    void aware(Actor& a, float dt, Fx& fx);
    // ---- agony.cpp
    int throes_[12] = {}, writhes_ = 0, spasms_ = 0, implored_ = 0, sworn_ = 0, oathKept_ = 0, oathBroken_ = 0, wailed_ = 0, jeered_ = 0, worried_ = 0, defended_ = 0, hated_ = 0, hid_ = 0, kindled_ = 0;
    int aches_[16] = {}, dreads_[8] = {}, froze_ = 0, broke_ = 0, ebbed_ = 0, swallowed_ = 0, hushed_ = 0;
    void ache(Actor& a, mind::Stim s, mind::Part p, float d);
    void wail(Actor& a, Move m, int arg, Voice v, float force, float words, Fx& fx);
    void agony(Actor& a, float dt, Fx& fx);
    // ---- soul.cpp: one heart for each of them, and what follows from it
    void heartbeat(Actor& a, float dt);
    bool moved(const Actor& a, heart::Mask m) const;          // is there one of these feelings in it, strongly enough to come out?
    float qualms(const Actor& a, will::Deed d, int who) const;// what has been between the two and stands against it
    bool consent(const Actor& a, will::Deed d, int who) const;// would it have anything to do with that at all?
    bool fancies(Actor& a, will::Deed d, int with);           // asked along: does it feel like it?
    bool heeds(Actor& a, will::Deed d, int who, vec3 at, float word);       // ... and leaves what it is at for it
    void weigh(Actor& a, will::Offer& o) const;               // what it thinks of the other one, how that has gone before, where and how it stands
    void ledger(Actor& a, mind::Stim s, float strength, int source);
    void amends(Actor& a, float dt);
    bool callous(const Actor& a) const { return a.e.mind.trait[mind::EMPATHY] < 0.35f || a.e.mind.trait[mind::CRUEL] > 0.55f; }
    Act anyOf(const Actor& a, std::initializer_list<Act> l) const;
    Mien anyOf(const Actor& a, std::initializer_list<Mien> l) const;
    Line answer(Actor& me, Actor& you, Topic t, int odd);     // what one says to that, having understood it
    Line instead(const Actor& a, Move was = Move::Count) const;
    // what the two of them owe each other: duty.cpp
    static bool asks(const Line& l);
    static bool answers(const Line& q, const Line& l);
    static int matter(const Line& l);
    static char toneOf(const Line& l);
    Line owed(Actor& me, const Actor& you, const Line& q);
    void settle(Convo& c, Actor& me, Actor& you);
    bool mouth(Actor& a, int to, float force, int rank);
    int voicing_ = -1, minded_ = 0, gagged_ = 0;     // whose turn is being spoken; questions that would have been passed over; words that did not belong there
    bool takeUp(Actor& me, Actor& you, Line l, Fx& fx);
    void expect(Actor& a, int to, Topic t, int clip, float after, float force);        // whoever is spoken to answers when that is out
    int taken_ = 0, spokenTo_ = 0;                            // remarks that became a conversation; remarks made to somebody
    void discord(Actor& a, float dt);                         // does all of it agree? counted, for the tests
    struct Slips { int face = 0, hand = 0, words = 0, deed = 0, ledger = 0, mixed = 0, apart = 0; int all() const { return face + hand + words + deed + ledger; } } slips;
    std::string slippage;                                     // the last of them, in words
    heart::Mask under(const Actor& a, will::Deed d) const;
    bool decent(const Actor& a, int to, bool kind) const;
    bool decent(const Actor& a, const Actor& to, const Line& l) const;
    void discrepancy();
    bool consentSlip(const Actor& by, const mind::Relation& r) const;
    void contort(Actor& a, float x);                       // what the arms do in the worst of it
    // ---- shame.cpp, plea.cpp
    int outcries_ = 0, fetched_ = 0, brought_ = 0, gossips_ = 0, picked_ = 0;
    vec3 lonely(const Actor& a);
    void stripped(Actor& a, int by);
    void gape(Actor& a, float dt, Fx& fx);
    void shame(Actor& a, float dt, Fx& fx);
    bool pleads(const Actor& a) const;
    bool implore(Actor& a, float x, bool strike, Fx& fx);
    void swear(Actor& a);
    bool holds(Actor& a, will::Deed d, int who);
    void minds(Actor& a, std::vector<will::Offer>& menu);
    void oaths(Actor& a, float dt, Fx& fx);
    // ---- rescue.cpp
    int saves_[5] = {}, tugs_ = 0, reunited_ = 0, overcame_ = 0, joinedIn_ = 0, ragsUsed_ = 0, padded_ = 0, swapped_ = 0, robbedFor_ = 0;
    float devotion(const Actor& a, const Actor& o) const;
    void rescue(Actor& a, float dt, Fx& fx);
    void fetchRag(Actor& a, int id, int whom);
    void raiment(Actor& a, float dt, Fx& fx);
    // ---- crate.cpp
    struct Ring {
        struct Due { float wait; int id, beat, index; };
        int kind = -1, beat = 0, round = 0, lead = -1, lastLead = -1, news = -1;
        int count = 0;
        float t = 0, wait = 2, lid = 0;
        std::vector<int> ids;                     // who joins in; the first one is the partner
        std::vector<Due> due;
        std::array<int, 3> lately{-1, -1, -1};
    } ring_;
    int rings_[size_t(Ringing::Count)] = {}, ringBeats_ = 0, named_ = 0, misread_ = 0;
    // ---- contagion.cpp: how illness travels
    struct Mist { vec3 p, v; float s, t; uint8_t germ; int from; };      // droplets in the air
    struct Taint { vec3 p; float s; uint8_t germ; };                      // on the floor
    std::vector<Mist> mists_;
    std::vector<Taint> taints_;
    float handGerm_[plague::GERMS] = {}, plagueT_ = 0;                   // what the inspector's fingers have picked up
    int sickest_ = 0, caught_[plague::GERMS] = {}, shuns_ = 0, avoided_ = 0, nursings_ = 0, washed_ = 0;      // (for the tests)
    float draught(vec3 p) const;
    float muzzle(const Actor& a) const;
    void foul(vec3 p, int germ, float s);
    void cleanse(vec3 p, float r, float how);
    void doused(Actor& a, const Fluids::Landing& l, Fx& fx);          // cleaning.cpp
    void dose(Actor& a, int g, float d);
    void coughs(Actor& a, bool sneeze, Fx& fx);
    void contagion(float dt, Fx& fx);
    void yearning(float dt, Fx& fx);             // friends in two houses: hands on the glass
    int gazes_ = 0, mutual_ = 0;
    void ail(Actor& a, float dt, Fx& fx);
    // ---- noise.cpp: what gestures and steps sound like
    Snd floorSnd(vec3 p) const;
    void step(vec3 p, float gain, float pitch, Fx& fx);
    void noises(Actor& a, float dt, Fx& fx);
    int happened[Happening::KINDS] = {}, listeners = 0, chimes = 0;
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
    void pass(int kind, int id, Stage& to, vec3 d);      // a part (2), a sleeve (3) or a thing (10) goes over into the neighbouring stage, d further on
    SoundReq inward(const Actor& a, const std::string& text, int clip) const;  // to itself, at the end of its life
    audio::Spot mouthOf(const Actor& a, vec3 ear) const;
    voice::State throat(const Actor& a) const;                             // what its heart and its body do to its voice
    SoundReq aloud(const Actor& a, float from) const;                         // what it is saying, from this second on
    float worn(const Actor& a, std::string_view text) const;      // 0..1: how lately it has said just that itself
    std::string words(int clip) const { return bank && clip >= 0 ? std::string(bank->text(clip)) : std::string(); }
    void tick(float dt, const Hand& hand, Fx& fx, const std::function<Mouth(int)>& voiceLevel);
    void draw(SceneView& v);
    void night(float whiteEach, float blackEach);

    // ---- things that can be done to an eraser
    void feel(Actor& a, mind::Stim s, float strength = 1, int source = -1, vec3 where = {}, mind::Part part = mind::P_CHEST);
    void tell(mind::Stim s, vec3 at, float radius, float strength, int except = -1, int source = -1);
    Loose* strip(Actor& a, Fx& fx, bool byForce, int by = -1);      // by: -1 the inspector, -2 nobody else had a hand in it
    void dress(Actor& a, const Sleeve& s, Fx& fx);
    // Rest-space plane (mm). kind: 0 torn by hand, 1 scissors, 2 knife.
    bool sever(Actor& a, vec3 n, float d, int kind, Fx& fx);
    bool severArm(Actor& a, int side, float at, int kind, Fx& fx);
    void opened(Actor& a);            // what it does when something inside is hurt
    void hurt(Actor& a, vec3 rest, float force, Fx& fx);      // a blow
    int press(vec3 at, vec2 half, float gap, float dt, Fx& fx);         // game/press.cpp
    std::vector<int> pressed;                                 // who is under it at the moment
    void stainAround(vec3 at, float r, int n, int owner);
    // ---- speech.cpp
    // Words and wordless sounds. `to`: whom it speaks to, who may answer. Returns the length in seconds.
    float say(Actor& a, Topic t, float force, Fx& fx, int to = -1, int rank = 1);
    float cry(Actor& a, Voice v, float force, Fx& fx);
    bool mayCry(const Actor& a, Voice v, float force) const;                  // sounds without words are few: at most one in some seconds in one place, unless it is a real blow
    double cryAt_ = 0;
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
    void reckon(Actor& a, int news, int who, int other);                  // a takes it that the other one knows that, too
    bool reckons(const Actor& a, int news, int who, int other) const;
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
    static size_t reelBytes(const Actor& a);
    int fresh(const Actor& a, int kind, int id, int to = -1);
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
    int houseOf(vec3 p) const { return site != HOME ? 0 : plan().inside(p - shakeP) ? 0 : second.w > 0 && second.inside(p) ? 1 : -1; }
    bool inPod(vec3 p, float slack = 0.004f) const;
    phys::Box podBox() const { return {podP, toMat(podQ), POD_H + vec3{POD_T, POD_T, POD_T}}; }
    vec3 podPoint(vec3 l) const { return podP + rotate(podQ, l); }           // from inside its walls to the world
    vec3 podLocal(vec3 p) const { return rotate(conj(podQ), p - podP); }
    bool podUpright() const { return rotate(podQ, {0, 1, 0}).y > 0.90f; }
    bool podShut() const { return podDoorA < 0.004f && !podOpen; }           // nobody gets in or out
    bool podGate() const;                                                    // its door is a way in and out just now
    phys::Box podLeaf() const;                                               // the door, wherever it stands
    void podBuild();                                                         // body and walls, as podThere says
    bool podFree(vec3 at) const;
    void podPass(Stage& to, vec3 d, int place);
    void podTick(float dt, Fx& fx);
    void vessels(float dt);                                                  // what lies loose in the vessels goes with them, or slides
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
    // They sit in judgement on one of their own; step -1: no court is sitting.
    struct Court { int step = -1, accused = -1, accuser = -1, judge = -1, crime = 0, speaker = 0, yes = 0, no = 0; bool truly = false, admits = false, guilty = false; vec3 at; float t = 0, wait = 10; std::vector<int> ring; } court;
    // The way out through the wall of the pit. state: 0 nothing 1 being dug 2 open 3 plugged by the inspector
    struct Den { int state = 0; vec3 at; float deep = 0; int days = 0; bool masked = false; float shown = 0; template <class A> void io(A& s) { s(state)(at)(deep)(days)(masked); } } den;
    std::vector<int> slipped;                 // gone through it since the game last looked
    // She has her web in the corner of the pit.
    struct Spider {
        struct Prey { vec3 p; float size = 1, left = 1; };
        bool there = false;
        vec3 p, to;
        float web = 0.7f, full = 0.3f, t = 0, scare = 0, call = 0, wait = 0, walk = 0;
        std::vector<int> friends;
        std::vector<Prey> caught;
        template <class A> void io(A& s) { s(there)(p)(web)(full)(friends); }
    } spider;
    float outage = 0;                         // the current is off: 0..1
    float heat_ = 0;                          // how hot the day is, 0..1: vinyl goes soft
    vec3 stoveP, stoveN{0, 0, 1};             // the heater, which way it faces, and how far it glows
    float stove = 0;
    float glow(vec3 p) const;                 // how much of its warmth arrives there, 0..1
    void outlawsNight();
    int rise(Fx& fx);                         // hatred and somebody to lead it: only then do they go for the hand, all at once
    void pair(Actor& a, Actor& b) { fuse(a, b); }
    int spins_ = 0;                                                            // orders refused because they came again and again
    int counts[will::DEED_COUNT] = {}, came[will::DEED_COUNT][2] = {};        // begun; ended badly, ended well (for the tests)

    // Nearest thing under a ray; kinds: 1 eraser, 2 piece, 3 sleeve, 4 fly, 10 toy or weapon
    struct Pick { int kind = 0, id = 0; float t = 1e9f; vec3 p; };
    Pick pick(vec3 o, vec3 d, float slack, const std::function<bool(vec3)>& ok = {}) const;      // ok: whether a point can be reached at all
    Bit* bit(int id);
    Loose* looseSleeve(int id);

    template <class A>
    void io(A& a) { a(site)(actors)(bits)(loose)(crumbs)(things)(cages[0])(cages[1])(podThere)(podOpen)(podP)(podQ)(age)(day)(rng)(fluids.patches)(den)(spider)(heat_)(wets)(rovers)(beasts)(hunters)(beastId_)(communes)(communeId_)(plans)(threads); }

    void queue(Actor& a, will::Deed d, int who = -1, int thg = -1, bool first = false, vec3 at = {}, float reach = 1);
    bool seen(const Actor& by, vec3 p) const;                 // lies before its open eyes
    // ---- what they make of each other: regard.cpp
    bool clearView(vec3 from, vec3 to) const;                 // glass one can see through
    void looks(Actor& a, float dt);
    void impressed(Actor& a, const Actor& o, const Glimpse& r);
    void overhears(const Actor& by, Voice v, float force);
    void betrays(const Actor& by, int state, float far = 0.4f);        // says, or lets hear, how it is
    float strange(const Actor& a, int who) const;             // 1 never met .. 0 knows him well
    void approaches(Actor& a, Actor& o, const Glimpse& r, std::vector<will::Offer>& out);
    vec3 aside(const Actor& a, vec3 from) const;
    vec3 within(const Actor& a, vec3 p) const;
    bool regards(Actor& a, Actor& o, vec3 at, float dt, Fx& fx);
    static int sightOf(const Glimpse& r);
    static int looksLike(const Actor& me, const Actor& o);
    int impressions_ = 0, eyed_ = 0, askedAfter_ = 0, keptOff_ = 0, summoned_ = 0;
    std::map<int, float> eatenWhite, eatenBlack, eatenJunk;      // ml today, by id

  private:
    struct Later { float t; int to; mind::Event ev; };
    std::vector<Later> later_;
    struct Answer { float t; int who, to; Topic topic; float force; float late = 0; int odd = -1; };      // odd >= 0: `topic` is what it has been told
    std::vector<Answer> answers_;
    float lately_[size_t(Topic::Count)] = {};         // seconds for which nobody else brings this up again
    float voicesUp_ = 0;                              // how many are speaking, smoothed
    float chatter_ = 1;                               // small talk the room can bear at the moment: one line, then a while of nothing
    float quiet_ = 0;                                 // seconds until somebody may bring up something new
    bool mayTalk(Actor& a, Topic t, float force);
    // One of them speaks at a time, and to the end. rank: 0 a noise, 1 words, 2 a cry, 3 a scream, 4 the last one
    bool turnIn(const Convo& c, const Actor& me) const;
    static bool awaited(const Actor& a);           // something it has meant to do is waiting for it
    bool excused(Actor& a);
    bool hasFloor(const Actor& a, int rank) const;
    void speech(Actor& a, float dt, Fx& fx);          // what it says keeps to what it does
    float cries(Actor& a, int clip, float gain, Fx& fx);                      // without words
    float utter(Actor& a, std::string text, int clip, float gain, Fx& fx);    // these words; clip: the sentence of the script at the heart of them, or -1; see utter.cpp
    std::shared_ptr<const voice::Line> recorded(const Actor& a, std::string text) const;       // null: nobody has recorded that in its voice
    float pitchOf(const Actor& a) const;
    bool hushed(const Actor& a) const;                                        // it does not want to be heard by everybody
    std::string calls(const Actor& a, int name) const;
    // ---- words of its own, see compose.cpp
    std::string compose(Actor& a, const Actor* to, const Convo* c, const Line& l, int way, int& says);
    std::string named(const Actor& a, int id, const Actor* to, int way) const;
    bool twice(const Actor& a, int to, const Line& l) const;
    bool recounts(const Actor& a, const mind::Trace& t, const Actor* to, int way, bool when, bool where, std::string& head, phrase::Said& s) const;
    bool deedWords(const Actor& a, will::Deed d, int who, const Actor* to, int way, std::string& head, phrase::Said& s) const;
    const mind::Trace* evidence(const Actor& a, int who, bool good, float days) const;
    std::string own_;                                         // the next words, if they are settled already
    std::string yearnWords(const Actor& a, const will::Yearning& y, const Actor* to, int way, uint32_t dice) const;
    std::string resolveWords(const Actor& a, const will::Insight& k, const Actor* to, int way, uint32_t dice) const;
    std::string because(const Actor& a, const will::Offer& o, const Actor* to, int way) const;
    std::string feltWords(Actor& a, int state, const Actor* to, int way, uint32_t dice);
    std::vector<Target> targets_;
    void impacts(Fx& fx);
    // One touch is one blow, however many corners and substeps it takes: who has been touching whom, how hard, and since when.
    struct Brush { int a, b; double at; float speed; };
    std::vector<Brush> brushes_;
    // ---- society.cpp
    // ---- dialogue.cpp
    std::vector<Convo> convos_;
  public:
    // ---- words.cpp: understanding
    struct Thread { uint32_t at = 0; Convo c; template <class A> void io(A& a) { a(at)(c); } };
    std::vector<Thread> threads;              // what was broken off, to be taken up again
    struct Repartee { float t = 0; int who = -1, to = -1; Line l; int tries = 3; float alone = 0; };      // alone: said into the room, how loud; nobody has to answer
    std::vector<Repartee> replies_;
    using Wanting = std::function<void(float, int, Line, int, int, int)>;
    // Something cleverer may decide what is said: it gets the one who speaks, the one who is spoken to and what there is to choose from.
    std::function<int(const Actor&, const Actor&, const std::vector<Choice>&)> brain;
    static int condition(const Actor& a);     // how it is, if it says the truth: says::State
    static const says::Word* word(Move m, int arg);
    void toneFace(Actor& a, char tone, vec3 at, float secs);
    float isSuch(char who, const Actor& me, const Actor& you) const;
    int ponder(const Actor& me, const Actor& you, const std::vector<Choice>& all) const;
    bool worded(const Actor& me, const Actor& you, const Line& l, Line& out) const;
    int spotAt(vec3 p) const;
    life::Tiding* knownTiding(Actor& a, int what, int about, float days) const;
    const life::Tiding* knownTiding(const Actor& a, int what, int about, float days) const { return knownTiding(const_cast<Actor&>(a), what, about, days); }
    void tide(Actor& a, int what, int about, vec3 at, float weight, const life::Tiding* told = nullptr);
    void befalls(Actor& a, int what, float weight, float seenFrom = 0.45f);
    void sighted(Actor& a, int what, vec3 at, float weight);
    int beastEvent(int kind, int how) const;  // how: 0 it went for one 1 it took one 2 it was seen
    static char beastSort(int kind);
    int sightEvent(life::Spot s) const;
    bool absorbed(const Actor& a) const;
    bool canWait(const Actor& a) const;                         // at something that it does not leave for a talk
    float urgeToTell(const Actor& a, const Actor& o) const;      // 0..1
    void tidingsTick(float dt);
    void turns(Actor& a);
    float turnT_ = 0, away_ = 0;               // s since his hand has been here
    float tideT_ = 0;
    static int eventOf(mind::Stim s, bool him, bool own);
    void chronicle(Actor& a, mind::Stim s, float strength, int source, vec3 at);
    int conclusion(const Actor& me, const Actor& you, const life::Tiding& t) const;
    Line telling(const Actor& me, const Actor& you, const life::Tiding& t) const;
    void tidingsFor(Actor& me, Actor& you, const Wanting& want);
    void informed(Convo& c, Actor& by, Actor& to, const Line& l);
    bool grasps(Convo& c, Actor& me, Actor& you, const Line& l);
    float comes(const Actor& me, const Actor& you, const life::Tiding& t, int so) const;
    bool explains(Convo& c, Actor& me, Actor& you, const Line& l);
    void agreeOn(Convo& c, Actor& me, Actor& you, const life::Tiding& t);
    int bridge(const Convo& c, const Actor& me, const Actor& you, const Line& l, int aim, int who, float w) const;
    float kinship(const Convo& c, const Line& l, int aim, int who) const;
    void shelve(const Convo& c);
    bool resume(Actor& a, Actor& b, Convo& out);
    void matters(Convo& c, Actor& me, Actor& you, const Wanting& want);
    bool informs(Convo& c, Actor& me, Actor& you, const Line& l);
    void colours(Actor& by, Actor& to, char tone);
    void lands(Convo* c, Actor& by, Actor& to, const Line& l, Fx& fx);
    void makesUp(Convo* c, Actor& by, Actor& to, int arg, Fx& fx);
    void stir(Actor& a, float k);
    bool grieved(const Actor& a) const;
    int manner(const Actor& a, int id) const;
    // ---- the others' minds, and what will come of it: minds.cpp
    static int aimOf(mind::Stim s);
    const Reads& mindOf(Actor& a, int who);
    void imagines(Actor& a, will::Offer& o);
    void misjudged(Actor& a, int who, int did, float x);
    void surprised(Actor& a, float dt, Fx& fx);
    void foresees(Actor& a, std::vector<will::Offer>& menu);
    // ---- the ways of its own: marks.cpp
    bool atEase(const Actor& a) const;
    bool watched(const Actor& a, int but) const;
    static Ways::Custom* customWith(Actor& a, int id);
    void quirks(Actor& a, std::vector<will::Offer>& menu);
    Mien publicFace(const Actor& a) const;
    void masks(Actor& a, float dt);
    void manners(Actor& a, float dt, Fx& fx);
    void excuses(Actor& a, Fx& fx);
    void corner_(Actor& a, float dt, Fx& fx);
    void vents(Actor& a, Actor* near, bool free, Fx& fx);
    void tests(Actor& a, bool free, Fx& fx);
    void testing(Actor& a, float dt, Fx& fx);
    void rumoured(Actor& hearer, int of, int by, int news);
    void renown(Actor& a, Actor& o, Fx& fx);
    void customs(Actor& a, Actor& o, Fx& fx);
    void forsook(Actor& a, const Actor& dead);
    void regretful(Actor& a, Actor* near, bool free, Fx& fx);
    void sitsWith(Actor& a, float dt);
    float lull(const Actor& a, const Line& heard) const;
    int hidden_ = 0, leaked_ = 0, mixed_ = 0, grave_ = 0, paid_ = 0, decided_ = 0, explained_ = 0, excused_ = 0, claimed_ = 0, unsettled_ = 0, vented_ = 0, rued_ = 0, tested_ = 0, failed_test_ = 0;
    int smeared_ = 0, passedOn_ = 0, denied_ = 0, askedWho_ = 0, greeted_ = 0, alone_ = 0, regretted_ = 0, confessed_ = 0, shunned_ = 0, silences_ = 0;      // (counted for the tests)
    int minded_too_ = 0, readRight_ = 0, readWrong_ = 0, astonished_ = 0, wonders_[4] = {};      // (counted for the tests)
    int piece(const Actor& a, Move m, int arg, int way, bool after = false);
    bool pronounce(Actor& a, const Line& l, float gain, Fx& fx, const Actor* to = nullptr, Convo* c = nullptr);
    bool speaks(Actor& a, Line l, int to, float force, Fx& fx);
    void repartee(float dt, Fx& fx);
    void remembers(Actor& a, int to, const Line& l);
    int tides_[128] = {}, grasped_[32] = {}, doubted_ = 0, passed_ = 0, farthest_ = 0, echoed_ = 0, joint_ = 0, instead_ = 0, unsaid_ = 0, shelved_ = 0, resumed_ = 0, parts_ = 0, peaces_ = 0, bridged_ = 0, composed_ = 0;
    float swayed_ = 0;
    std::set<uint64_t> kinds_;                // how many different things have been said so far
  private:
    float peace_ = 0;                         // seconds before anybody starts another conversation
    bool mayTalkTo(const Actor& a, const Actor& o, int aim) const;
    int unfit(const Actor& k, int with) const;
    bool converse(Actor& a, Actor& o, int aim, Fx& fx);
    void part(Convo& c, float outcome);
    void dialogue(float dt, Fx& fx);
    bool sayable(const Actor& by, const Line& l) const;
    int tale(const Actor& me, const Actor& you);
    std::vector<int> told_;                           // what they have gone over lately
    bool purpose(Convo& c, Actor& me, Actor& you, float least = 0.22f);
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
    float claims(const Actor& a) const;                       // heads.cpp
    float share(Actor& a, float& units);
    void thinks(Actor& a, std::vector<will::Offer>& menu, float units);
    static bool lifeSaving(will::Deed d);
    static bool toBeHad(will::Deed d, const Actor* o);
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
    std::vector<int> heard_;
    double lived_ = 1, truce_ = 0;                            // until then nobody begins another fight
    bool rested(const Actor& a) const;
    void part(Actor& a, Actor& o, Fx& fx);
    bool strikes(const Actor& a, const Actor& o);             // would it come to blows between these two, now?
    void fidget(Actor& a, Fx& fx);                            // nobody stands like a post
    vec3 spot(const Actor& a, float near, float far);         // somewhere it could go
    vec3 curio(const Actor& a, int& what);                    // something worth a closer look
    float bond(const Actor& a, int id) const;
    Actor* dearest(const Actor& a, float least);
    int following(const Actor& leader) const;
    Actor* victimOf(const Actor& a);                          // whom it is attacking right now
    void aftermath(Actor& winner, Actor& loser, Fx& fx);
    void eyeOut(Actor& a, Actor& by, int side, Fx& fx);
    bool aid(Actor& a, Actor& o, float dt, Fx& fx);           // the steps of tearing off a strip and tying it round; true: done
    void shoot(Actor& a, Actor& o, Fx& fx);
    // ---- comfort.cpp
    void sweets(Actor& a, std::vector<will::Offer>& out);
    void warmth(Actor& a, float dt);
    // ---- laws.cpp: the air that moves, and what water, cold and their own weight do to them
    struct Gust { vec3 p, n; float r = 0, v = 0; int of = 0; };
    static constexpr float SWIFT = 24;        // drying takes hours, and a day of theirs is short
    std::vector<Gust> gusts_;
    float swung_[2] = {-1, -1};
    int scabs_ = 0, lostSight_ = 0;
    vec3 airAt(vec3 p) const;
    void weather(float dt, Fx& fx);
    void laws(Actor& a, float dt, Fx& fx);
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
    // ---- crate.cpp: what those in the carton do together
    vec3 eyesOf(const Actor& a) const { return restToWorld(a, {0, 55, 8}); }
    void ringStart(Fx& fx);
    void ringOpen(Ringing kind, Actor& lead, Fx& fx);
    void ringing(float dt, Fx& fx);
    void ringPlay(Actor& a, int beat, int index, Fx& fx);
    bool treat(Actor& a, Actor* o, float dt, Fx& fx);         // true: the deed was one of these
    void cosy(Actor& a, float dt, Fx& fx);
    void spew(Actor& a, float how, Fx& fx);
    void podStatics();
    phys::Body houseShell() const;
    vec3 podWas_ = podP, podV_, shakeWas_, shakeWas2_;
    quat podWasQ_;
    float podJam_ = 0;                                      // how long something has been in the way of its door
    Thing* nestOf(const Actor& a);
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
    void wish(Actor& a, Anim::In& in);
    float vim(const Actor& a) const;                         // strength at this moment, about 1
    nature::Strength muscles(const Actor& a) const;          // ... in newtons
    float footing(const Actor& a) const;                     // friction under its feet
    void underfoot();                                        // what lies there makes the ground slippery
    void kick(Actor& a, vec3 dv);                            // off the ground by its own strength
    bool able(const Actor& a) const;                         // could stand
    vec3 carried(const Actor& a) const;                      // how fast what it stands on is moving
    void ride(Actor& a, float dt);                           // its feet go along with it
    bool unsteady(const Actor& a) const;                     // no foot holds on such a floor
    float headroom(const Actor& a) const;
    bool open(const Actor& a, vec3 dir, float dist) const;
    vec3 steer(Actor& a, vec3 via, int target, float dt, float* far = nullptr);       // far: only how long the way would be; > 6: there is none          // game/way.cpp
    void stride(Actor& a, vec3 goal, float dt, float haste, Fx& fx, bool still);
    void leap(Actor& a, vec3 goal, float haste, float strong);
    void rise(Actor& a, Fx& fx);
    void lower(Actor& a);
    void roam(Actor& a, vec3 via, float haste, float dt, Fx& fx, int target);
    bool faces(Actor& a, vec3 p, float dt, Fx& fx);
    void gait(Actor& a, float dt, Fx& fx);
    void throes(Actor& a, float dt, Fx& fx);               // a body in unbearable pain
    void writhe(Actor& a, float dt, Fx& fx);               // the same where it cannot get away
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
    // Whether this one is afraid of the hand as it is now: what it holds, how it moves, what it has just done, and what they are to each other.
    float fears(const Actor& a) const;
    bool menaced(const Actor& a) const { return threat_ && fears(a) > 0.3f; }
    bool threat_ = false;                     // the hand means something: armed, lashing out, or it has just done harm
    float din_ = 0;                           // how many blows have just been heard
    void thin(float dt, size_t from, Fx& fx);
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
