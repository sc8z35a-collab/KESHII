// Rigid bodies: boxes against boxes and against the fixed parts of a scene.
// Fixed 240 Hz steps, sequential impulses with warm starting, Coulomb friction, sleeping.
#pragma once
#include <deque>
#include <unordered_map>
#include <vector>

#include "core/math.h"

namespace phys {
enum Material : uint8_t { M_RUBBER, M_METAL, M_CONCRETE, M_MAT, M_PLASTIC, M_CARD, M_WOOD, M_FLESH, M_COUNT };

constexpr float AIR = 1.2f;            // kg/m^3
constexpr float KINETIC = 0.82f;       // sliding friction, as a share of what holds a thing at rest

struct Body {
    bool on = false;
    vec3 p;            // centre of the box
    quat q;
    vec3 v, w;
    vec3 h{0.015f, 0.035f, 0.008f};
    float invM = 0;
    vec3 invI;
    float friction = 0.75f, restitution = 0.28f;       // against what is usual for its material (these two numbers)
    float slick = 1;                                   // what is left of its hold on this ground: wet, bloody, dusty
    Material ground = M_METAL;                         // what it stood on last
    float linDamp = 0, angDamp = 0.35f;
    float gravity = 1;
    Material mat = M_RUBBER;
    uint32_t mask = 1, layer = 1;  // collide when a.mask & b.layer and the reverse
    int user = -1;
    float idle = 0;
    bool asleep = false;
    bool ball = false; // a sphere of radius h.x
    // A vessel: a hollow thing with others inside. It meets the scenery as the solid box it is from outside; bodies meet its
    // walls one by one (Static::rides). `rail`: moved by a mechanism that nothing inside can hold back: springs to `target`.
    bool hollow = false, rail = false;
    float railK = 900, railC = 34, railMax = 42;
    // soft drive toward a target (the player's fingers, a mechanism)
    bool held = false;
    bool through = true;   // while held it passes whatever is `open`
    bool lifted = false;   // while held it passes everything it cannot stand on: a hand goes over a jar, not against it
    vec3 grip;         // local, m
    vec3 target;
    quat targetQ;
    float holdForce = 3.f, holdTorque = 0.12f, holdRate = 26, holdRateQ = 14;
    vec3 p0;           // where it was one step ago
    quat q0;
    void mass(float m);
    void wake() { asleep = false, idle = 0; }
    vec3 point(vec3 local) const { return p + rotate(q, local); }
    vec3 local(vec3 world) const { return rotate(conj(q), world - p); }
    vec3 velAt(vec3 world) const { return v + cross(w, world - p); }
    void impulse(vec3 j, vec3 at) {
        wake();
        v += j * invM;
        w += angular(cross(at - p, j));
    }
    vec3 angular(vec3 t) const {
        vec3 l = rotate(conj(q), t);
        return rotate(q, vec3{l.x * invI.x, l.y * invI.y, l.z * invI.z});
    }
};
struct Static {
    vec3 c;
    mat3 r{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    vec3 h;
    Material mat = M_METAL;
    int id = 0;             // meaning given by the scene
    float friction = 0.7f, restitution = 0.25f;
    bool disc = false;      // vertical cylinder: h.x radius, h.y half height
    bool on = true;
    bool open = false;      // whatever is held (and `through`) passes it
    bool ground = false;    // nothing passes it, whatever holds it
    uint8_t anchor = 0;     // 1, 2: part of a glass house, which can be pushed about with the stains on it
    vec3 surfaceVel;        // conveyors
    float spin = 0;         // turntable, rad/s about y
    // A wall of a vessel: it goes where that body goes. c0, r0: where in the body; out: which way is outside, in the body
    // (nothing gets through a wall that knows its outside, however thin it is); jut: sticks out of the box, an open door.
    int rides = -1;
    vec3 c0, out;
    vec3 c1;                // c0 while everything is shut: what sticks to it is remembered there
    mat3 r0{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    bool jut = false;
};
struct Hit {
    int a, b;               // body index; b: other body, or ~static
    int part = -1;          // b is a vessel: which of its walls it was
    vec3 p, n;              // n points from b toward a
    float speed;            // closing speed along the normal, m/s
    float impulse;          // N s
};

// Manifold between two boxes; returns the number of points. n points from B to A.
struct Box { vec3 c; mat3 r; vec3 h; };
int boxBox(const Box& a, const Box& b, float margin, vec3& n, vec3* pts, float* depth);
// Ray against a box, returns distance or -1.
float rayBox(vec3 o, vec3 d, const Box& b, vec3* n = nullptr);

// The six walls of a box-shaped vessel: floor, left, right, back, lid, door. h: from its centre to the middle of a wall; t: half as thick as one.
enum Wall : int { W_FLOOR, W_LEFT, W_RIGHT, W_BACK, W_LID, W_DOOR, WALLS };
void shell(std::vector<Static>& to, int body, vec3 h, float t);
// Where the door (hinged at the left) or the lid (hinged at the back) stands when it has turned by that angle.
void swing(Static& s, Wall which, vec3 h, float t, float angle);

class World {
  public:
    std::deque<Body> bodies;       // not a vector: whoever works on one of them may well add another
    std::vector<Static> statics;
    std::vector<Hit> hits;  // of the last advance()
    vec3 gravity{0, -9.81f, 0};
    bool airless = false;
    vec3 (*wind)(const void* who, vec3 p) = nullptr;       // how the air moves there; none: it stands still
    const void* windy = nullptr;

    int add(const Body& b);
    void remove(int i);
    void clear();                 // bodies only; the scenery stays
    void advance(float dt);
    void carry();                  // the walls of the vessels to where their vessels are now
    Body seen(const Body& b) const;
    // The scenery is large: only what stands near a place is looked at. f(index) for every fixed part whose bounds come within r of p.
    template <class F>
    void near(vec3 p, float r, F&& f) const {
        if (ix_.box.size() != statics.size()) index();
        ix_.stamp++;
        auto by = [&](int i) {
            const Index::Bound& b = ix_.box[size_t(i)];
            if (p.x + r < b.lo.x || p.x - r > b.hi.x || p.y + r < b.lo.y || p.y - r > b.hi.y || p.z + r < b.lo.z || p.z - r > b.hi.z) return;
            f(i);
        };
        for (int i : ix_.big) by(i);
        for (int i : ix_.rides) { const Static& s = statics[size_t(i)]; const float e = r + length(s.h); if (len2(s.c - p) < e * e) f(i); }
        const int x0 = int(std::floor((p.x - r) / CELL)), x1 = int(std::floor((p.x + r) / CELL)), z0 = int(std::floor((p.z - r) / CELL)), z1 = int(std::floor((p.z + r) / CELL));
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++) {
                const auto c = ix_.cell.find(at(x, z));
                if (c == ix_.cell.end()) continue;
                for (int i : c->second) if (ix_.seen[size_t(i)] != ix_.stamp) ix_.seen[size_t(i)] = ix_.stamp, by(i);
            }
    }
    // The first fixed part a ray meets within `far`; f(index) says whether it counts. -1: none.
    template <class F>
    float cast(vec3 o, vec3 d, float far, F&& f, vec3* n = nullptr, int* which = nullptr) const {
        constexpr float L = 0.4f;                          // piece by piece: only what stands along the way is looked at
        float best = far;
        bool hit = false;
        for (float s = 0; s < best; s += L)
            near(o + d * (s + L / 2), L / 2 + 0.002f, [&](int i) {
                const Static& b = statics[size_t(i)];
                if (!b.on || !f(i)) return;
                vec3 m;
                const float t = rayBox(o, d, {b.c, b.r, b.disc ? vec3{b.h.x, b.h.y, b.h.x} : b.h}, &m);
                if (t < 0 || t >= best) return;
                best = t, hit = true;
                if (n) *n = m;
                if (which) *which = i;
            });
        return hit ? best : -1;
    }
    void index() const;
    // Touching pairs of the last step (bodies only), for social behaviour and support queries.
    struct Touch { int a, b; vec3 n; };
    std::vector<Touch> touches;
    int within(int i) const { return i < int(in_.size()) ? in_[size_t(i)] : -1; }       // the vessel it is in; -1: none
    bool supported(int i) const { return i < int(support_.size()) && support_[size_t(i)]; }
    std::vector<float> had_, may_;           // energy before a step, and the most a body may have after it

  private:
    static constexpr float CELL = 0.5f;
    static uint64_t at(int x, int z) { return uint64_t(uint32_t(x)) << 32 | uint32_t(z); }
    struct Index {
        struct Bound { vec3 lo, hi; };
        std::vector<Bound> box;
        std::vector<int> big, rides;
        std::vector<uint32_t> seen;
        std::unordered_map<uint64_t, std::vector<int>> cell;
        uint32_t stamp = 0;
        double sum = 0;
    };
    mutable Index ix_;
    double sum() const;            // changes when anything has been moved
    struct Contact {
        vec3 p, ra, rb;
        float depth = 0, pn = 0, pt1 = 0, pt2 = 0, mn = 0, mt1 = 0, mt2 = 0, bias = 0, vn0 = 0, top = 0;
    };
    struct Manifold {
        int a, b, part = -1;
        vec3 n, t1, t2;
        int count = 0;
        Contact c[8];
        float fric, rest;
        Material of[2] = {M_RUBBER, M_METAL};
        vec3 surf;
    };
    void collide();
    void keep();
    std::vector<int> in_;          // which vessel a body is in
    void step(float h);
    void prepare(Manifold& m, float h);
    void warmStart(Manifold& m);
    void solve(Manifold& m, bool relax);
    std::vector<Manifold> man_, old_;
    std::vector<uint8_t> support_;
    float acc_ = 0;
};

}  // namespace phys
