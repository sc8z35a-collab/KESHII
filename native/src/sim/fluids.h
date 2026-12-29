// Airborne liquid and debris, and the stains they leave.
#pragma once
#include <algorithm>
#include <functional>
#include <vector>

#include "render/renderer.h"
#include "sim/physics.h"

// A flat piece of scenery that can be stained. Mirrors a film patch of the scene file.
struct Patch {
    vec3 o, u, v, n;               // corner, unit axes, normal
    float w, h;                    // metres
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
};

// An eraser as seen by falling drops.
struct Target {
    int id, tile;
    phys::Box box;                 // around the rest-space block
    vec3 lo;                       // rest-space corner, mm
    const struct Eraser* e = nullptr;
};
struct Wetting { float adv, rec; };   // contact angles of liquid that comes on and that draws back, radians

// Something hanging in the air: it is carried along, slows down to the speed of the air, spreads out and thins.
struct Puff {
    enum Kind : uint8_t { Steam, Gas, Dust, Smoke, Breath } kind = Steam;
    vec3 p, v;
    float r = 0.004f, t = 0, life = 1.5f, dens = 0.3f, seed = 0;
    int8_t room = -2;              // behind which panes it hangs; -1 none, -2 nobody has looked yet
};

class Fluids {
  public:
    std::vector<Drop> drops;
    std::vector<Puff> puffs;
    void puff(Puff::Kind k, vec3 p, vec3 v, float r, float life, float dens);
    void clouds(std::vector<Strand>& out) const;
    std::vector<Patch> patches;
    std::vector<Splat> splats;     // this frame's
    struct Landing { int patch, target; vec3 p; float r; uint8_t kind; int owner; };
    std::vector<Landing> landed;   // this frame's, for sounds and feelings
    Rng rng{77};

    void emit(vec3 p, vec3 v, float r, int kind, int owner = -1, int link = -1, int stream = -1);
    // Blood that keeps arriving at one spot makes a pool, and the pool grows by every drop. cc: millilitres.
    void pour(int patch, vec2 uv, float cc, float water = 0);
    // A burst: n drops in a cone.
    void spray(vec3 p, vec3 dir, float speed, float spread, int n, float r, int kind, int owner = -1);
    void advance(float dt, const std::vector<Target>& targets);
    void threads(std::vector<Strand>& out) const;

    void stain(int patch, vec2 uv, float radius, int kind, vec4 amount, float rot = 0, float aspect = 1);
    void veil(int patch, float dirt);      // an even layer of dust over all of it
    // Rubbing with something soft; returns how much came off. clean: 1 fresh cloth .. 0 useless.
    float wipe(int patch, vec2 a, vec2 b, float radius, float clean);
    // Onto the skin of an eraser: rest-space point (mm) and the normal of the side it is on.
    void onBody(int tile, vec3 rest, vec3 restN, float radiusMm, int kind, vec4 amount, float rot = 0, float aspect = 1);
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
        vec3 last{1e9f, 0, 0};
        float radius() const;
    };
    struct Streak { int body = -1; vec3 a, b, n; float r = 0, t = 0, water = 0, seed = 0; };       // on things without a film of their own
    static constexpr size_t RILLS = 260, STREAKS = 480;
    std::vector<Rill> rills;
    std::vector<Streak> streaks;
    const phys::World* world = nullptr;
    void seep(Rill q);
    void well(const Target& t, vec3 rest, vec3 n, float mm3, float water = 0);       // blood out of a wound
    void run(float dt);
    float moving() const;          // mm^3 on its way at this moment
    float laid_ = 0, shed_ = 0;    // left behind on surfaces, and fallen from edges, so far
    void beads(std::vector<Strand>& out, const std::function<vec3(int, vec3, vec3&)>& skin) const;
    void look(const std::vector<Target>& t) { now_ = &t; }
    struct Pool { int patch; vec2 uv; float cc, t; };
    struct Trace { int stream, patch; vec2 uv; float t; };
    static constexpr int MOST = 1500;      // drops in the air
  private:
    const std::vector<Target>* now_ = nullptr;
    void place(Rill& q, const Target& t) const;
    void settle(const Rill& q);
    int tileOf(int id) const;
    void streak(const Rill& q, vec3 a, vec3 b, float r);
    const Wetting& wetting(const Rill& q) const;
    bool ground(vec3 p, vec3 n, float reach, Rill& q, int notBody) const;
    void overEdge(Rill& q, vec3 dir);
    void mark(Rill& q, vec3 from);
    std::vector<Pool> pools_;
    std::vector<Trace> traces_;
  public:
    void clearFrame() { splats.clear(), landed.clear(); }
};
namespace fluid {                  // the laws it runs by, SI units
float density(float water), tension(float water), viscosity(float water, float rate, float age), footprint(float V, float th), grip(float V, const Wetting& w, float water), hang(float r, float water);
}
vec2 bodyUv(vec3 p, vec3 n);       // mirror of filmUv() in eraser.glsl
