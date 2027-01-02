// One eraser: what it was made as, what has been done to it, and how it lives on.
#pragma once
#include <array>

#include "game/rules.h"
#include "sim/anatomy.h"
#include "sim/plague.h"
#include "sim/body.h"
#include "sim/mind.h"

struct Wound {                 // a flat cut or tear: everything beyond dot(n,p) > d is gone
    vec3 n{0, 1, 0};
    float d = 1000;            // >900: unused
    float full = 0;            // where the plane would touch nothing; regrowth ends just short of it
    float depth = 0;           // how deep it was when fresh, mm
    float jag = 0, healed = 0, grey = 0, fresh = 1, bleed = 0;
    float days = 60;           // time to regrow on a good diet
    bool on() const { return d < 900; }
};
struct Nick {                  // a round loss: moulding chip, peck, shaving, bite
    vec3 c;
    float r = 0;               // 0: unused
    float r0 = 0;              // size when fresh
    float raw = 1, healed = 0, grey = 0, fresh = 1, bleed = 0;
};
struct Hole {                  // a pellet or a needle went in: next to nothing is missing, but it bleeds
    vec3 at, n{0, 0, 1};
    float bleed = 0, healed = 0;
};
struct Dent {                  // where it was hit: rubber gives, springs back a little at once and the rest over days
    vec3 c, n{0, 0, -1};       // where, and which way it was driven in
    float r = 0, depth = 0;    // mm; r 0: unused
    float set = 0;             // the part of the depth that only healing takes back
};
struct Gash {                  // laid open by an edge without losing anything: the deeper, the wider it gapes
    vec3 c, t{0, 1, 0}, n{0, 0, 1};       // middle, along, outward
    float half = 0, depth = 0;            // half its length, how deep, mm; half 0: unused
    float healed = 0, fresh = 1, bleed = 0;
    float gape() const { return std::min(0.22f + 0.17f * depth, 1.9f) * (1 - 0.85f * healed); }      // half the width, mm
};
// What it dies of, one bit each. Usually there is more than one.
enum Cause : uint16_t { C_BLOOD = 1, C_LOSS = 2, C_AGE = 4, C_SPENT = 8, C_GRIEF = 16, C_DAZE = 32, C_BRAIN = 64, C_FOLLY = 128, C_SEPSIS = 256, C_WORN = 512, C_CRUSH = 1024,
                        C_HEART = 2048, C_BREATH = 4096, C_POISON = 8192 };
struct Toll {                  // what adds up, see fate.cpp
    float brain = 0;           // lasting harm to the head; 1 is the end
    float daze = 0;            // concussion: wears off within minutes, unless there is another blow
    float late = 0;            // harm done inside that has not shown yet
    float worn = 0;            // and what has shown
    float strain = 0;          // weeks of dread, past what a trauma is; the body falls ill with it
    float vigor = 1;           // strength left; only the sick and the wounded can run out of it
    float folly = 0;           // how much of all this it has only itself to thank for
    float untended = 0;        // days an infection has been left alone
    uint16_t cause = 0;        // of its death, or of what is killing it
};
struct Limb {
    float cut = 1;             // severed at this fraction; 1 whole
    float stump = 1;           // where it was severed; it regrows from there
    float healed = 0, grey = 0, fresh = 1, bleed = 0, days = 90;
    float len = 1;
    float dirt = 0, blood = 0, dried = 0, sore = 0;
    float harm = 0;            // done to the arm itself by a pellet or a blade
    float nerve = 1;           // how much of what it is told gets there, see Eraser::innards
    bool usable() const { return cut > 0.999f && nerve > 0.3f; }
    bool whole() const { return cut > 0.999f; }
};
struct Sleeve {
    int pattern = -1;          // -1: naked
    float wear = 0, dirt = 0, wet = 0, torn = 0, crumple = 0;
    float shift = 0;           // mm along the body, negative: slipping off
    float loose = 0.15f;
    float lost = 0;            // mm torn off its upper edge, for bandages or by somebody else
    std::array<float, 6> germs{};       // plague::Germ: what sticks in the cloth
    int holes = 0;             // where something went through it
    std::array<vec4, 6> hole{};         // rest space, mm; w: radius
    void pierce(vec3 at, float r);
};
struct Band {                  // a strip of somebody's sleeve tied round a wound
    float y = 0, h = 0, tilt = 0;       // middle and height, mm; how much it climbs from side to side
    float soak = 0, days = 0;           // blood that came through; how long it has been on
    int pattern = 0;
    bool on() const { return h > 0; }
    bool over(vec3 p, float slack = 1.5f) const { return h > 0 && std::fabs(p.y - y - tilt * p.x) < h * 0.5f + slack; }
};
struct Eye { bool gone = false; float bleed = 0, healed = 0, hurt = 0; };      // hurt: hit, swollen, bloodshot
struct Look {                  // the face it was born with
    vec3 iris{0.13f, 0.065f, 0.03f};
    float spacing = 6.2f, eye = 1, mouthY = -6.5f, faceY = 0, nose = 0.8f, lips = 0.5f, lids = 0.3f, brow = 0.7f;
    vec3 tint{1, 1, 1};
    float voice = 1;           // pitch
    int throat = 0;            // whose voice (0 to 3, see voice::VOICES), and how small the chest is that it comes out of (the bits above)
    int voiceOf() const { return throat & 3; }
    float rasp = 0.3f;
};

struct Eraser {
    int id = 0;
    uint64_t seed = 0;
    mind::Mind mind;
    // ---- as made, 0..1; the player only learns them by testing
    float shape = 0.7f, tough = 0.7f, pull = 0.7f, pure = 0.8f;
    vec4 mouldDef;             // warp mm, taper x, taper z, slanted top mm
    Look look;
    // ---- injuries
    std::array<Wound, 4> wound;
    std::array<Nick, 6> nick;
    std::vector<Hole> hole;
    int hits = 0;              // pellets it has taken in the test
    std::array<Limb, 2> arm;   // 0: x>0 (its left), 1: x<0
    std::array<Eye, 2> eye;    // 0: x>0
    std::array<Band, 3> band;
    std::array<Dent, 6> dent;
    std::array<Gash, 6> gash;
    Toll toll;
    float germs = 0;           // what has got into its wounds, 0..1; past 1 the blood is full of it
    float virus = 0;           // brought by a fly, 0..1
    plague::Health health;     // everything else that can be caught
    float sealed = 0;          // kneaded eraser in its wounds: they close, and heal in days instead of months
    Sleeve sleeve;
    float dirt = 0, wear = 0, mould = 0, rot = 0, grey = 0, bruise = 0, crack = 0;
    float blood = 1;           // share left
    float inner = 0;           // bleeding inside, it has to come up some time
    float mouth = 0, eyes = 0; // blood running from there, 0..1
    anat::Body organs;         // what it has inside, and what of that still works
    float leak = 0;            // bleeding inside, out of what has been opened there
    float pool = 0;            // ml that have run out into belly and chest that way
    uint64_t struck = 0;       // organs that have been hurt since somebody last looked
    float volume = 1;          // share of the body left
    int breed = 0;             // 1 one of twins 2 see-through 3 two colours
    float fatalLoss = 0.3f;
    bool dead = false;
    float deadDays = 0;
    // ---- life
    float age = 0;             // days
    float life = rules::LIFE_BASE, healthy = rules::HEALTHY_BASE;
    float fedDays = 0;         // running average of proper meals, 0..1
    float black = 0;           // share of graphite in what it was fed lately
    float months = 0;          // spent in a group
    float ill = 0;             // chronic illness 0..1 (flies, human food)
    bool demented = false;
    int joined = 0;            // day it came to this place
    // ---- the inspector's record, shown only as numbers after a test
    float seenShape = -1, seenTough = -1, seenPull = -1;

    void birth(int id, uint64_t seed, int pattern, float quality);
    // Overall worth, 0..1; what the lift gate and the trade look at.
    float score() const;
    float damage() const { return 1 - volume; }
    bool naked() const { return sleeve.pattern < 0; }
    int hands() const { return int(arm[0].usable()) + int(arm[1].usable()); }
    int sees() const { return organs.works(anat::O_SIGHT) < 0.3f ? 0 : int(!eye[0].gone) + int(!eye[1].gone); }
    bool hears() const { return organs.hears() > 0.25f; }
    float speaks() const { return organs.speaks(); }
    float sick() const { return std::max({ill, virus, sat(1.4f * mind.phys[mind::INFECTION] - 0.2f), health.sickness()}); }
    // How well it can defend itself: fed, warm, rested, calm, whole, clean, young.
    float strength() const; // }
    bool old() const { return age > healthy; }
    // Lying about needs nothing; dying of old age ends everything.
    bool expired() const { return age >= life; }

    // Is this rest-space point still part of the body?
    bool holds(vec3 p) const;
    void measure();                                  // volume and bounding box after an injury
    vec3 lo{-15, 0, -8}, hi{15, 70, 8};              // remaining extent, mm
    vec3 centre() const { return (lo + hi) * 0.5f; }
    vec3 half() const { return (hi - lo) * 0.5f; }

    // Cuts along a plane; the part without the face is removed. `piece` receives the severed part. False: nothing hit.
    bool cut(vec3 n, float d, float jag, struct Severed& piece);
    bool severArm(int side, float at, struct Severed& piece);
    bool gouge(vec3 at, float r, bool raw);          // a bite or a shaving
    // A hole too small to change its shape. way: where it goes on inside, how deep, how thick; whatever lies there is hurt.
    bool pierce(vec3 at, vec3 n, float bleed, vec3 way = {}, float depth = 0, float radius = 0);
    float injure(const anat::Hit& h, bool inside);   // what comes of it; returns how much more it bleeds
    void innards(float dt);                          // heart, breath, nerves: once per tick, after the mind
    void slash(vec3 at, vec3 n, vec3 along, float half, float depth);
    // A blow with so much energy (joules) by something of that radius (mm): returns how deep it went in, mm.
    float batter(vec3 at, vec3 in, float joule, float radius);
    // ---- fate.cpp
    void shock(vec3 at, float force, bool own);      // what a blow does inside
    void toil(float dt, float stress, float effort); // once per tick
    void toilNight(float calm, bool nursed);
    float doom(uint16_t* why = nullptr, float bloodThen = -1) const;       // 1: this is the end. All of it together, not only the worst
    float abrade(float mm);                          // the base wears away on paper; returns ml of solid rubber
    float share(vec3 n, float d) const;              // how much lies beyond a plane, 0..1 of the whole body
    void shave(vec3 n, float d);                     // a slice so thin that only skin is lost
    float bleeding() const;
    // Open and uncovered flesh, about 1 for one bad wound: what germs get in through.
    float exposed() const;
    int openWounds() const;                          // wounds a strip of cloth would still help
    bool dressed(vec3 p) const { for (const Band& b : band) if (b.over(p)) return true; return false; }
    // First aid: a strip round the body at that height. Eight tenths of the bleeding stop there, and nothing gets in any more.
    bool bind(vec3 at, int pattern, float height);
    void seal();                                     // kneaded eraser, rubbed in
    void fester(float dt, float filth);              // once per tick
    bool blind(int side);                            // side 0/1; false: it was gone already
    float bleed(float dt);                           // clotting; returns the ml that its open wounds let go in this tick
    float veins() const { return blood * volume * rules::BLOOD_ML; }      // ml left in it
    float drain(float ml);                           // takes so much, if there is that much; returns what came

    // What the trade does before it sells anybody: filled up with white crumbs, scrubbed, dressed anew.
    void restore();
    // One day of life. `place`: mind::Place. meals in ml of white and black crumbs.
    void night(mind::Place place, float filth, float white, float black, int company);

    void toGpu(EraserGpu& g) const;                  // everything that does not move from frame to frame
    mind::Context context(mind::Place place) const;

    float cutInside_ = 0;                            // what the cut that is being made opens inside
    template <class A>
    void io(A& a) {
        a(id)(seed)(mind)(shape)(tough)(pull)(pure)(mouldDef)(look)(wound)(nick)(hole)(hits)(arm)(eye)(band)(dent)(gash)(toll)(germs)(virus)(health)(sealed)(sleeve)(dirt)(wear)(mould)(rot)(grey)(bruise)(crack)(blood)(inner)(mouth)(eyes)(volume)(fatalLoss)(dead)(deadDays);
        a(age)(life)(healthy)(fedDays)(black)(months)(ill)(demented)(joined)(seenShape)(seenTough)(seenPull)(lo)(hi)(breed)(organs)(leak)(pool);
    }
};

// What comes off.
struct Severed {
    int kind = 0;              // 0 body part, 1 arm
    int owner = -1;
    uint64_t seed = 0;
    std::array<Wound, 4> wound;
    std::array<Nick, 6> nick;
    std::array<Dent, 6> dent;
    std::array<Gash, 6> gash;
    vec4 mouldDef;
    float seedF = 0;
    int side = 1;
    float from = 0, armLen = 1;       // arm pieces
    float grey = 0, dirt = 0, rot = 0;
    vec3 tint{1, 1, 1};
    vec3 lo, hi;
    float volume = 0;
    int pattern = -1;                 // sleeve scrap still around it
    Sleeve sleeve;
    template <class A>
    void io(A& a) { a(kind)(owner)(seed)(wound)(nick)(dent)(gash)(mouldDef)(seedF)(side)(from)(armLen)(grey)(dirt)(rot)(tint)(lo)(hi)(volume)(pattern)(sleeve); }
};
float seedFloat(uint64_t seed);
void severedToGpu(const Severed& p, EraserGpu& g);
