// Airborne liquid and debris, and the stains they leave.
#pragma once
#include <algorithm>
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
};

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
    struct Pool { int patch; vec2 uv; float cc, t; };
    struct Trace { int stream, patch; vec2 uv; float t; };
    static constexpr int MOST = 1500;      // drops in the air
  private:
    std::vector<Pool> pools_;
    std::vector<Trace> traces_;
  public:
    void clearFrame() { splats.clear(), landed.clear(); }
};
vec2 bodyUv(vec3 p, vec3 n);       // mirror of filmUv() in eraser.glsl
