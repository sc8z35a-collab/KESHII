// Airborne liquid and debris, and the stains they leave.
#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <vector>

#include "render/renderer.h"
#include "sim/nature.h"
#include "sim/physics.h"

// A flat piece of scenery the rules keep an eye on: where they stand and live. Everything else can be stained as well.
struct Patch {
    vec3 o, u, v, n;               // corner, unit axes, normal
    float w, h;                    // metres
    int anchor = 0;                // 1, 2: a floor of a glass house
    // What the rules know about the stains, coarse: the picture itself lives on the GPU.
    static constexpr int GX = 24, GY = 16;
    float wet[GY][GX] = {}, dried[GY][GX] = {}, grime[GY][GX] = {};
    bool at(vec3 p, float reach, vec2& uv) const {
        vec3 d = p - o;
        uv = {dot(d, u) / w, dot(d, v) / h};
        return std::fabs(dot(d, n)) < reach && uv.x > 0 && uv.x < 1 && uv.y > 0 && uv.y < 1;
    }
    vec3 point(vec2 uv) const { return o + u * (uv.x * w) + v * (uv.y * h); }
    float soiled(vec2 uv) const;       // 0..1 around one spot
    float wetAt(vec2 uv) const { return wet[std::clamp(int(uv.y * GY), 0, GY - 1)][std::clamp(int(uv.x * GX), 0, GX - 1)]; }
    float bloody() const;              // share of the area with blood on it
    float dirty() const;
    template <class A>
    void io(A& a) { a(wet)(dried)(grime); }
};

struct Drop {
    vec3 p, v;
    float r;                       // metres
    float age = 0;
    uint8_t kind = 0;              // 0 blood 1 clear 2 white crumb 3 graphite crumb
    int link = -1;                 // the drop shed just before it: a thread of liquid joins them
    int owner = -1;                // does not land on this eraser at first
    float seed = 0;
    int stream = -1;               // the jet it belongs to: its landings join up into a line
    float neck = 0;                // how far the thread to the one before has been pinched off already, 1: through
};

// An eraser as seen by falling drops.
struct Target {
    int id, tile;
    phys::Box box;                 // around the rest-space block
    vec3 lo;                       // rest-space corner, mm
    const struct Eraser* e = nullptr;
};
// What is left of a block that has been cut and bitten: liquid runs over its real faces, not over the box around it.
struct Form {
    const struct Wound* wound = nullptr;   // four
    const struct Nick* nick = nullptr;     // six
    vec3 lo;                               // rest-space corner of the box around it, mm
    vec3 half;                             // and half of that box
    // Brings a point that has been moved along the surface back onto it, over an edge or into a hollow if need be. off: how far it was out, mm.
    bool onto(vec3& p, vec3& n, float& off) const;
};
struct Wetting { float adv, rec; };   // contact angles of liquid that comes on and that draws back, radians

// Something hanging in the air: it is carried along, slows down to the speed of the air, spreads out and thins.
struct Puff {
    enum Kind : uint8_t { Steam, Gas, Dust, Smoke, Breath } kind = Steam;
    vec3 p, v;
    float r = 0.004f, t = 0, life = 1.5f, dens = 0.3f, seed = 0;
    int8_t room = -2;              // behind which panes it hangs; -1 none, -2 nobody has looked yet
    float share = 1;               // how much of it is still what it was: the rest is air it has drawn in
};

class Fluids {
  public:
    std::vector<Drop> drops;
    std::vector<Puff> puffs;
    void puff(Puff::Kind k, vec3 p, vec3 v, float r, float life, float dens);
    void clouds(std::vector<Strand>& out) const;
    std::vector<Patch> patches;
    std::vector<Splat> splats;     // this frame's: onto the skins
    std::vector<Lay> lays;         // and onto the world, in its coordinates
    vec3 origin;                   // where in the world the stage stands
    vec3 stand[4];                 // and where its glass houses do (Lay::anchor): their stains stay with them
    vec3 pull[4] = {{0, -9.81f, 0}, {0, -9.81f, 0}, {0, -9.81f, 0}, {0, -9.81f, 0}};      // what liquid on them is drawn by: weight, and the jerks of a vessel
    // A place on a part of the scenery as it is remembered: in the world, or in the vessel that part belongs to.
    vec3 still(const phys::Static& s, vec3 p) const { return s.rides >= 0 ? s.c1 + s.r.tmul(p - s.c) : p + origin - stand[s.anchor]; }
    struct Landing { int patch, target; vec3 p; float r; uint8_t kind; int owner; };
    std::vector<Landing> landed;   // this frame's, for sounds and feelings
    Rng rng{77};

    // Blood is somebody's, and there is only so much of it. Asks its owner for so many ml and says how many it got.
    std::function<float(int owner, float ml)> vein;
    float drawn_ = 0;              // ml that have left anybody so far
    float ask(int owner, float ml) { const float k = owner < 0 || !vein ? ml : vein(owner, ml); drawn_ += k; return k; }
    void emit(vec3 p, vec3 v, float r, int kind, int owner = -1, int link = -1, int stream = -1);
    // Blood that keeps arriving at one spot makes a pool, and the pool grows by every drop. cc: millilitres.
    void pour(int patch, vec2 uv, float cc, float water = 0);
    void pourOn(int solid, vec3 p, vec3 n, float cc, float water = 0);       // the same on any other level surface
    // A burst: n drops in a cone.
    void spray(vec3 p, vec3 dir, float speed, float spread, int n, float r, int kind, int owner = -1);
    void advance(float dt, const std::vector<Target>& targets);
    void bursts(size_t drop, const nature::Crown& c, vec3 at, vec3 n);
    void threads(std::vector<Strand>& out) const;

    void stain(int patch, vec2 uv, float radius, int kind, vec4 amount, float rot = 0, float aspect = 1);
    // Onto the side n of a fixed part of the scenery.
    void paint(int solid, vec3 p, vec3 n, vec3 along, float radius, int kind, vec4 amount, float aspect = 1);
    // Onto whatever surface is there, if there is one that faces about that way: a floor, a wall, a pane, the ground outside.
    bool soil(vec3 p, vec3 n, float reach, float radius, int kind, vec4 amount, float rot = 0, float aspect = 1);
    // What the rules know of the stains everywhere else, coarse: by cells of three centimetres and the side they face.
    struct Spot { vec3 p, n; float wet = 0, dried = 0, grime = 0; float blood() const { return wet + dried; } };
    std::map<uint64_t, Spot> spots;                       // (in order, so that it is the same after it has been read back)
    float soiledAt(vec3 p, vec3 n) const;  // 0..1, there and right beside it
    nature::Wet film(vec3 p) const;        // what stands on a floor there, for whoever steps on it
    // Something soft rubbed from a to b over the side n of a fixed part; returns how much came off.
    float rub(int solid, vec3 a, vec3 b, vec3 n, float radius, float clean, float soap = 0);      // soap: 1 takes off what has dried on as well
    void veil(int patch, float dirt);      // an even layer of dust over all of it
    // Rubbing with something soft; returns how much came off. clean: 1 fresh cloth .. 0 useless.
    float wipe(int patch, vec2 a, vec2 b, float radius, float clean, float soap = 0);
    float soak(vec3 a, vec3 b, vec3 n, float radius);      // what runs or stands there goes into the cloth, mm^3
    // ---- clean.cpp: water out of a spray bottle, and what is left to be cleaned
    static constexpr int JET = -7;                         // whose drops they are
    float scour(int patch, int solid, vec3 p, vec3 n, float radius);      // a drop of it strikes: loosens what lies there; 0..1, how red it runs off
    float rinse(int body, vec3 p, float radius, float how);               // the same on a thing that lies about, or a cloth on it; how much came off
    float scoured_ = 0;
    float bloodArea() const;                               // cm^2 with blood on them
    void bloodSpots(std::vector<std::pair<vec3, float>>& out) const;      // where, and how much of it (cm^2)
    // Onto the skin of an eraser: rest-space point (mm) and the normal of the side it is on.
    void onBody(int tile, vec3 rest, vec3 restN, float radiusMm, int kind, vec4 amount, float rot = 0, float aspect = 1);
    // The same for blood that has just come out of it: as much of it as there still is.
    void ooze(int owner, int tile, vec3 rest, vec3 restN, float radiusMm, int kind, vec4 amount, float rot = 0, float aspect = 1);
    // And what somebody leaves behind where it sits, falls or is dragged.
    bool shed(int owner, vec3 p, vec3 n, float reach, float radius, int kind, vec4 amount, float rot = 0, float aspect = 1);
    void night(float fade);        // wet blood dries
    // ---- rivulet.cpp: what runs
    struct Rill {                  // a running bead of liquid
        enum On : uint8_t { Patch, Body, Solid, Thing } on = Patch;
        int which = -1;            // the board, the eraser, the wall, the body it is on
        vec2 uv;
        vec3 p, n, rest, rn;       // in the world; and on an eraser (mm) or a thing
        float V = 0, water = 0;    // mm^3; share of it that is clear
        float U = 0, age = 0, still = 0, way = 0, turned = 0, trail = 0, owed = 0, seed = 0;
        bool rim = false, amber = false;       // hangs from an edge
        vec3 last{1e9f, 0, 0}, lastR;          // lastR: on a wall that moves, in the wall
        float radius() const;
    };
    struct Streak { int body = -1; vec3 a, b, n; float r = 0, t = 0, water = 0, seed = 0; };       // on things without a film of their own
    static constexpr size_t RILLS = 260, STREAKS = 480;
    std::vector<Rill> rills;
    std::vector<Streak> streaks;
    vec4 ring{0, 0, 0, 9};         // where the last drop fell on something level, and how long ago
    const phys::World* world = nullptr;
    std::function<vec3(vec3)> wind;                          // how the air moves there, m/s; none: it stands still
    vec3 windAt(vec3 p) const { return wind ? wind(p) : vec3{}; }
    phys::Material stuff(vec3 p) const;                      // what the surface there is made of
    std::function<bool(int body, Form&)> form;               // the shape of a severed part; false: a plain box
    std::function<vec3(int, vec3, vec3&)> skin;              // where a place on an eraser is just now, bent and breathing as it is
    void seep(Rill q);
    void fall(const Rill& q, float mm3, int owner);          // it lets go: a drop, or several
    void well(const Target& t, vec3 rest, vec3 n, float mm3, float water = 0);       // blood out of a wound
    void run(float dt);
    float moving() const;          // mm^3 on its way at this moment
    float laid_ = 0, shed_ = 0;    // left behind on surfaces, and fallen from edges, so far
    void beads(std::vector<Strand>& out) const;
    int hovering() const;          // beads that touch nothing: there must never be one
    void look(const std::vector<Target>& t) { now_ = &t; }
    struct Pool { int patch; vec2 uv; float cc, t; int solid = -1; vec3 p; };
    struct Trace { int stream, patch; vec2 uv; float t; };
    static constexpr int MOST = 1500;      // drops in the air
  private:
    const std::vector<Target>* now_ = nullptr;
    void place(Rill& q, const Target& t) const;
    void settle(const Rill& q);
    int tileOf(int id) const;
    void streak(const Rill& q, vec3 a, vec3 b, float r);
    vec4 reach(vec3 p, vec3 n, const phys::Static& s) const;
    vec3 drawn(const Rill& q) const;
    const Wetting& wetting(const Rill& q) const;
    bool ground(vec3 p, vec3 n, float reach, Rill& q, int notBody) const;
    void overEdge(Rill& q, vec3 dir);
    void mark(Rill& q, vec3 from);
    std::vector<Pool> pools_;
    std::vector<Trace> traces_;
  public:
    void clearFrame() { splats.clear(), lays.clear(), landed.clear(); }
};
namespace fluid {                  // the laws it runs by, SI units
float density(float water), tension(float water), viscosity(float water, float rate, float age), footprint(float V, float th), grip(float V, const Wetting& w, float water), hang(float r, float water);
}
vec2 bodyUv(vec3 p, vec3 n);       // mirror of filmUv() in eraser.glsl
