// Liquid that runs: beads that slide down whatever they are on - walls, slopes, corners, the skin and the paper of an eraser, glass,
// things lying about - go round edges, join up, hang from a rim until their weight tears them off, and fall.
//
// Everything is worked out from the properties of the liquid itself, in SI units:
//   weight along the slope   F = rho g V sin(a)
//   what holds it back       H = gamma D (cos(receding) - cos(advancing))        contact angle hysteresis (Furmidge)
//   friction at its wedge    U = (F - H) / (mu D G)                              Huh & Scriven
//   what it leaves behind    h = 0.94 Lc Ca^(2/3)                                Landau, Levich & Derjaguin
//   when it lets go of a rim V = 2 pi r gamma f / (rho g)                        Tate
//   blood thins with shear   sqrt(tau) = sqrt(tau0) + sqrt(mu inf * rate)        Casson
// No volume is lost: what leaves the bead is on the surface, in another bead, or in the air.
#include "sim/eraser.h"
#include "sim/fluids.h"

namespace fluid {
float density(float water) { return lerp(1060.f, 1000.f, water); }
float tension(float water) { return lerp(0.056f, 0.071f, water); }
// Pa s, at a rate of shear per second, so many seconds after it left the body.
float viscosity(float water, float rate, float age) {
    const float casson = sq(std::sqrt(0.0050f / std::max(rate, 0.5f)) + std::sqrt(0.0035f)), clot = std::exp(std::min(age / 45.f, 5.f));
    return lerp(casson * clot, 0.0010f, water);
}
// Base diameter in metres of a bead of V m^3 that meets the surface at angle th: a cap cut off a sphere.
float footprint(float V, float th) {
    const float c = std::cos(th), s = std::sin(th);
    return 2 * std::cbrt(3 * V * s * s * s / (3.14159f * (2 - 3 * c + c * c * c)));
}
float grip(float V, const Wetting& w, float water) { return tension(water) * footprint(V, 0.5f * (w.adv + w.rec)) * (std::cos(w.rec) - std::cos(w.adv)); }
float hang(float r, float water) { return 2 * 3.14159f * r * tension(water) * 0.62f / (density(water) * 9.81f); }
}  // namespace fluid
using namespace fluid;

static const Wetting RUBBER{1.60f, 1.15f}, PAPER{1.15f, 0.35f}, PLATE{1.25f, 0.75f}, GLASS{0.95f, 0.55f};
constexpr float G = 9.81f, EDGE = 0.0005f;               // the rim a drop hangs from is this round
static const vec3 DOWN{0, -1, 0};

bool Form::onto(vec3& p, vec3& n, float& off) const {
    off = 0;
    // in a hollow it follows the hollow
    for (int i = 0; nick && i < 6; i++) if (nick[i].r > 0.8f) {
        const vec3 d = p - nick[i].c;
        const float l = std::max(length(d), 1e-3f), in = nick[i].r - l;
        if (in > 0.02f || (in > -0.6f && dot(n, d) < -0.6f * l)) off = std::max(off, std::fabs(in)), p = nick[i].c + d * (nick[i].r / l), n = d * (-1 / l);
    }
    static const vec3 M[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    static const float D[6] = {15, 15, 70, 0, 8, 8};
    bool turned = false;
    for (int turn = 0; turn < 4; turn++) {
        float worst = 0.012f;
        vec3 m;
        auto test = [&](vec3 q, float d) { if (const float v = dot(q, p) - d; v > worst) worst = v, m = q; };
        for (int i = 0; i < 6; i++) test(M[i], D[i]);
        for (int i = 0; wound && i < 4; i++) if (wound[i].on()) test(wound[i].n, wound[i].d);
        if (worst <= 0.012f) break;
        off = std::max(off, worst), p = p - m * worst, turned |= dot(m, n) < 0.98f, n = m;
    }
    return turned;
}
float Fluids::Rill::radius() const { return std::cbrt(V * 1e-9f * 3 / (4 * 3.14159f)); }

// A little liquid at a place on a surface: joins what is there already.
void Fluids::seep(Rill q) {
    if (q.V <= 0) return;
    for (Rill& o : rills)
        if (o.on == q.on && o.which == q.which && std::fabs(o.water - q.water) < 0.5f && len2(o.p - q.p) < sq(0.0016f + 0.5f * footprint((o.V + q.V) * 1e-9f, 1.2f)) && dot(o.n, q.n) > 0.5f) {
            const float k = q.V / (o.V + q.V);
            o.water = lerp(o.water, q.water, k), o.age *= 1 - k, o.rest = lerp(o.rest, q.rest, 0.4f * k), o.p = lerp(o.p, q.p, 0.4f * k), o.V += q.V, o.still = 0;
            return;
        }
    if (rills.size() >= RILLS) {                          // too many to follow: the smallest stays where it is
        size_t k = 0;
        for (size_t i = 1; i < rills.size(); i++) if (rills[i].V < rills[k].V) k = i;
        if (rills[k].V > q.V) { settle(q); return; }
        settle(rills[k]), rills[k] = rills.back(), rills.pop_back();
    }
    q.seed = rng.f(), rills.push_back(q);
}
void Fluids::well(const Target& t, vec3 rest, vec3 n, float mm3, float water) {
    Rill q;
    q.on = Rill::Body, q.which = t.id, q.rest = rest, q.rn = n, q.V = mm3, q.water = water;
    place(q, t), seep(q);
}
void Fluids::place(Rill& q, const Target& t) const {
    if (skin) { q.n = q.rn, q.p = skin(q.which, q.rest, q.n); if (len2(q.n) > 0.5f) return; }
    const vec3 l = (q.rest - t.lo) * 0.001f - t.box.h;
    q.p = t.box.c + t.box.r * l, q.n = t.box.r * q.rn;
}
// As many drops as so much liquid makes: one that hangs from an edge never gets heavier than its surface can carry.
void Fluids::fall(const Rill& q, float mm3, int owner) {
    const float one = hang(EDGE, q.water) * 1e9f;
    const int n = std::clamp(int(std::ceil(mm3 / one)), 1, 12);
    const float r = std::cbrt(mm3 / float(n) * 1e-9f * 3 / (4 * 3.14159f));
    for (int i = 0; i < n; i++) drops.push_back({q.p + DOWN * (0.001f + 0.0022f * float(i)), rng.dir() * 0.01f, r, 0, uint8_t(q.water > 0.5f), -1, owner, rng.f(), -1});
    shed_ += mm3;
}
// It has come to rest: what was a bead is a stain now, of the same volume.
void Fluids::settle(const Rill& q) {
    if (q.on == Rill::Solid && q.n.y > 0.975f) { pourOn(q.which, q.p, q.n, q.V * 0.001f, q.water); return; }
    const float a = 0.5f * footprint(q.V * 1e-9f, 0.5f), th = q.V / (3.1416f * sq(a * 1000) * 0.55f);
    const vec4 am{th * (1 - q.water), th * q.water, 0, 0};
    laid_ += q.V;
    if (q.on == Rill::Patch) stain(q.which, q.uv, a, 5, am, q.seed * 6.28f, 0.9f);
    else if (q.on == Rill::Body) onBody(tileOf(q.which), q.rest, q.rn, a * 1000, 5, am, q.seed * 6.28f, 0.9f);
    else if (q.on == Rill::Solid && world && q.which < int(world->statics.size())) paint(q.which, q.p, q.n, {}, a, 5, am, 0.9f);
    else streak(q, q.p, q.p + q.n * 1e-5f, a * 0.8f);
}
int Fluids::tileOf(int id) const { for (const Target& t : *now_) if (t.id == id) return t.tile; return -1; }
// Marks on things that have no skin of their own to be stained.
void Fluids::streak(const Rill& q, vec3 a, vec3 b, float r) {
    Streak s;
    s.body = q.on == Rill::Thing ? q.which : -1;
    if (s.body >= 0) { const phys::Body& k = world->bodies[size_t(s.body)]; s.a = k.local(a), s.b = k.local(b), s.n = rotate(conj(k.q), q.n); }
    else s.a = a, s.b = b, s.n = q.n;
    s.r = r, s.water = q.water, s.seed = q.seed;
    if (streaks.size() >= STREAKS) streaks.erase(streaks.begin(), streaks.begin() + STREAKS / 8);
    streaks.push_back(s);
}

const Wetting& Fluids::wetting(const Rill& q) const {
    if (q.on == Rill::Body) {
        for (const Target& t : *now_) if (t.id == q.which) return t.e && !t.e->naked() && q.rest.y > 3 + t.e->sleeve.shift && q.rest.y < 43 + t.e->sleeve.shift - t.e->sleeve.lost ? PAPER : RUBBER;
        return RUBBER;
    }
    if (q.on == Rill::Solid) { const auto& s = world->statics[size_t(q.which)]; return s.open ? GLASS : PLATE; }
    if (q.on == Rill::Thing) return world->bodies[size_t(q.which)].mat == phys::M_RUBBER ? RUBBER : PLATE;
    return PLATE;
}
static phys::Box boxOf(const phys::World& w, int on, int k) {
    if (on == Fluids::Rill::Solid) { const auto& s = w.statics[size_t(k)]; return {s.c, s.r, s.h}; }
    const auto& b = w.bodies[size_t(k)];
    return {b.p, toMat(b.q), b.ball ? vec3{b.h.x, b.h.x, b.h.x} * 0.85f : b.h};
}
// The surface that lies under a point just off an edge: another board, another side, somebody's head. Nothing: false.
bool Fluids::ground(vec3 p, vec3 n, float reach, Rill& q, int notBody) const {
    float best = reach;
    bool any = false;
    for (size_t k = 0; k < patches.size(); k++) {
        vec2 uv;
        const float d = std::fabs(dot(p - patches[k].o, patches[k].n));
        if (d < best && dot(patches[k].n, n) > -0.3f && patches[k].at(p, reach, uv)) best = d, any = true, q.on = Rill::Patch, q.which = int(k), q.uv = uv, q.n = patches[k].n, q.p = patches[k].point(uv);
    }
    if (any) return true;
    auto on = [&](const phys::Box& b, vec3& at, vec3& nn) {             // the nearest point of its hull
        const vec3 r = p - b.c, l{dot(r, b.r.c[0]), dot(r, b.r.c[1]), dot(r, b.r.c[2])};
        vec3 c = vmin(vmax(l, b.h * -1.f), b.h);
        if (len2(l - c) > sq(reach)) return false;
        int ax = 0;
        float gap = 1e9f;
        for (int i = 0; i < 3; i++) if (const float g = b.h[i] - std::fabs(l[i]); g < gap) gap = g, ax = i;
        vec3 u{};
        u[ax] = l[ax] < 0 ? -1.f : 1.f, c[ax] = u[ax] * b.h[ax];
        at = b.c + b.r * c, nn = b.r * u;
        return true;
    };
    for (const Target& t : *now_) {
        vec3 at, nn;
        if (t.id == notBody || len2(p - t.box.c) > sq(0.06f) || !on(t.box, at, nn)) continue;
        const vec3 r = at - t.box.c, l{dot(r, t.box.r.c[0]), dot(r, t.box.r.c[1]), dot(r, t.box.r.c[2])};
        q.on = Rill::Body, q.which = t.id, q.rest = t.lo + (l + t.box.h) * 1000.f, q.rn = {dot(nn, t.box.r.c[0]), dot(nn, t.box.r.c[1]), dot(nn, t.box.r.c[2])}, q.p = at, q.n = nn;
        return true;
    }
    if (!world) return false;
    bool found = false;
    world->near(p, reach, [&](int k) {
        const phys::Static& s = world->statics[size_t(k)];
        vec3 at, nn;
        if (found || !s.on || !on({s.c, s.r, s.h}, at, nn)) return;
        q.on = Rill::Solid, q.which = k, q.p = at, q.n = nn, found = true;
    });
    return found;
}
// Over the edge: round the corner, onto what is there, or to hang from it.
void Fluids::overEdge(Rill& q, vec3 dir) {
    Rill to = q;
    const int self = q.on == Rill::Body ? q.which : -1;
    if (ground(q.p + dir * 0.0014f - q.n * 0.0006f, q.n, 0.0022f, to, self) && !(to.on == q.on && to.which == q.which)) {
        to.U = q.U * 0.5f, to.turned = 0, q = to;
        if (q.on == Rill::Patch && q.n.y > 0.94f) { pour(q.which, q.uv, q.V * 0.001f, q.water), q.V = 0; }
        else if (q.on == Rill::Solid && q.n.y > 0.975f) { pourOn(q.which, q.p, q.n, q.V * 0.001f, q.water), q.V = 0; }
        return;
    }
    q.rim = true, q.U = 0;
}

// Which way it is drawn, and how strongly (m/s^2): down, and in a vessel that is jerked about the other way as well.
vec3 Fluids::drawn(const Rill& q) const {
    if (q.on == Rill::Solid && world && q.which >= 0 && q.which < int(world->statics.size())) if (const auto& s = world->statics[size_t(q.which)]; s.rides >= 0) return pull[s.anchor];
    return pull[0];
}
void Fluids::run(float dt) {
    for (size_t i = 0; i < streaks.size();) { Streak& s = streaks[i]; if ((s.t += dt * lerp(1.f, 4.f, s.water)) > 240 || (s.body >= 0 && (!world || s.body >= int(world->bodies.size()) || !world->bodies[size_t(s.body)].on))) streaks[i] = streaks.back(), streaks.pop_back(); else i++; }
    for (size_t i = 0; i < rills.size();) {
        Rill& q = rills[i];
        auto gone = [&] { rills[i] = rills.back(), rills.pop_back(); };
        q.age += dt, q.still += dt;
        // where it is now: the surface may have moved
        const Target* body = nullptr;
        if (q.on == Rill::Body) {
            for (const Target& t : *now_) if (t.id == q.which) body = &t;
            if (!body) { gone(); continue; }
            if (body->e) {                                 // where it was may have been cut away under it: then nothing holds it up
                const Form f{body->e->wound.data(), body->e->nick.data(), body->lo, body->box.h * 1000.f};
                vec3 r = q.rest, n = q.rn;
                float off;
                f.onto(r, n, off);
                if (off > 1.2f) { place(q, *body), fall(q, q.V, body->id), gone(); continue; }
                q.rest = r, q.rn = n;
            }
            place(q, *body);
        } else if (q.on == Rill::Thing) {
            if (!world || q.which >= int(world->bodies.size()) || !world->bodies[size_t(q.which)].on) { gone(); continue; }
            const phys::Body& k = world->bodies[size_t(q.which)];
            if (Form f; form && form(q.which, f)) {
                const vec3 mid = f.lo + f.half;
                vec3 r = q.rest * 1000.f + mid, n = q.rn;
                float off;
                f.onto(r, n, off);
                if (off > 1.2f) { fall(q, q.V, -1), gone(); continue; }
                q.rest = (r - mid) * 0.001f, q.rn = n;
            }
            q.p = k.point(q.rest), q.n = rotate(k.q, q.rn);
        } else if (q.on == Rill::Patch && q.which >= int(patches.size())) { gone(); continue; }
        else if (q.on == Rill::Solid && (!world || q.which >= int(world->statics.size()) || !world->statics[size_t(q.which)].on)) { drops.push_back({q.p, {}, q.radius(), 0, uint8_t(q.water > 0.5f), -1, -1, q.seed, -1}), gone(); continue; }
        else if (q.on == Rill::Solid) {
            const phys::Static& s = world->statics[size_t(q.which)];
            if (s.rides >= 0 && len2(q.rn) > 0.5f) { q.p = s.c + s.r * q.rest, q.n = s.r * q.rn; if (q.last.x < 1e8f) q.last = s.c + s.r * q.lastR; }
        }
        struct Keep {                                      // and where that is on the wall, once it has moved
            Rill& q; const phys::World* w; size_t n; const std::vector<Rill>& all;
            ~Keep() {
                if (all.size() != n || q.on != Rill::Solid || !w) return;
                const phys::Static& s = w->statics[size_t(q.which)];
                if (s.rides >= 0) q.rest = s.r.tmul(q.p - s.c), q.rn = s.r.tmul(q.n), q.lastR = s.r.tmul(q.last - s.c);
            }
        } keep{q, world, rills.size(), rills};
        const vec3 draw = drawn(q);
        const float G = length(draw);
        const vec3 DOWN = G > 0.5f ? draw / G : ::DOWN;
        const float V = q.V * 1e-9f, rho = density(q.water), gam = tension(q.water);
        const vec3 tang = DOWN - q.n * dot(DOWN, q.n);
        const float slope = length(tang);
        if (q.rim) {
            // It hangs. More arrives until it is too heavy; when the edge is no longer below, it runs on.
            const float most = hang(EDGE, q.water) * 1e9f;
            if (q.V >= most) {
                const float falls = 0.85f * q.V;           // some of it always stays behind
                fall(q, falls, body ? body->id : -1), q.V -= falls, q.still = 0;
            }
            if ((q.on == Rill::Body || q.on == Rill::Solid) && dot(q.n, DOWN) > 0.2f) q.rim = slope < 0.3f;
            if (q.still > 5) { settle(q), gone(); continue; }           // too little to fall: it is drawn back over the edge and dries there
            i++;
            continue;
        }
        const Wetting& w = wetting(q);
        const float D = footprint(V, 0.5f * (w.adv + w.rec)), F = rho * G * V * slope, H = gam * D * (std::cos(w.rec) - std::cos(w.adv)) * (q.U > 1e-4f ? 0.85f : 1.f);
        // friction in the wedge at its foot; how fast it shears depends on how fast it goes
        const float h0 = std::max(0.25f * D, 1e-5f), mu = viscosity(q.water, std::max(q.U, 0.002f) / h0, q.age), drag = mu * D * 48;
        const float want = F > H ? (F - H) / drag : 0;
        q.U += (want - q.U) * (1 - std::exp(-dt * drag / std::max(rho * V, 1e-12f))), q.U = std::min(q.U, 0.6f);
        if (q.U < 3e-4f) {
            if (q.still > 1.2f) { settle(q), gone(); continue; }
            i++;
            continue;
        }
        q.still = 0;
        // it follows the slope, and wanders a little: no surface is quite even, and it likes to go where it is wet
        const vec3 fall = tang * (1 / slope), side = cross(q.n, fall);
        q.turned = approach(q.turned, 0.55f * noise1(q.way * 0.16f, uint32_t(q.seed * 9999)) + 0.22f * noise1(q.way * 0.6f, uint32_t(q.seed * 9999) + 5), 9, dt);
        const vec3 dir = normalize(fall + side * q.turned);
        const float ds = q.U * dt;
        const vec3 from = q.p;
        q.way += ds * 1000;
        // the film it leaves on the way
        const float Lc = std::sqrt(gam / (rho * G)), Ca = mu * q.U / gam, film = std::min(0.94f * Lc * std::pow(Ca, 0.6667f), 1.2e-4f) * (w.rec < 0.5f ? 1.25f : 1.f);
        const float lose = std::min(film * 0.72f * D * ds * 1e9f, q.V);
        q.V -= lose, q.owed += lose, laid_ += lose, q.trail += ds;
        bool out = false;
        vec3 outDir = dir;
        if (q.on == Rill::Body) {
            const vec3 l{dot(dir, body->box.r.c[0]), dot(dir, body->box.r.c[1]), dot(dir, body->box.r.c[2])};
            q.rest += l * (ds * 1000);
            if (body->e) {
                const Form f{body->e->wound.data(), body->e->nick.data(), body->lo, body->box.h * 1000.f};
                const vec3 was = q.rn;
                float off;
                if (f.onto(q.rest, q.rn, off)) {
                    const vec3 world_ = body->box.r * q.rn, down = DOWN - world_ * dot(DOWN, world_);
                    const vec3 dl{dot(down, body->box.r.c[0]), dot(down, body->box.r.c[1]), dot(down, body->box.r.c[2])};
                    if (dot(world_, DOWN) < 0.30f && dot(dl, was) < 0.02f) { const vec3 nn = q.rn; q.rn = was, mark(q, from), q.rn = nn, q.U *= 0.7f; }     // round the corner and on
                    else out = true, outDir = world_, q.rn = was;
                }
            } else {
            const vec3 lo = body->lo, hi = body->lo + body->box.h * 2000.f;
            for (int k = 0; k < 3; k++) {
                if (std::fabs(q.rn[k]) > 0.5f || (q.rest[k] >= lo[k] && q.rest[k] <= hi[k])) continue;
                const float s = q.rest[k] > hi[k] ? 1.f : -1.f;
                vec3 nn{};
                nn[k] = s, q.rest[k] = s > 0 ? hi[k] : lo[k];
                const vec3 world_ = body->box.r * nn, down = DOWN - world_ * dot(DOWN, world_);
                vec3 dl{dot(down, body->box.r.c[0]), dot(down, body->box.r.c[1]), dot(down, body->box.r.c[2])};
                if (dot(world_, DOWN) < 0.30f && dot(dl, q.rn) < 0.02f) { mark(q, from), q.rn = nn, q.U *= 0.7f; }     // round the corner and on
                else out = true, outDir = world_;
                break;
            }
            }
            place(q, *body);
        } else if (q.on == Rill::Patch) {
            const ::Patch& s = patches[size_t(q.which)];
            q.p += dir * ds;
            out = !s.at(q.p, 1, q.uv);
            if (out) q.uv = {clampf(q.uv.x, 0.001f, 0.999f), clampf(q.uv.y, 0.001f, 0.999f)}, q.p = s.point(q.uv);
        } else {
            const phys::Box b = boxOf(*world, q.on, q.which);
            q.p += dir * ds;
            Form f;
            const bool cut = q.on == Rill::Thing && form && form(q.which, f);
            if (cut) {
                const phys::Body& k = world->bodies[size_t(q.which)];
                const vec3 mid = f.lo + f.half, was = q.n;
                vec3 r = k.local(q.p) * 1000.f + mid, n = rotate(conj(k.q), q.n);
                float off;
                const bool turned = f.onto(r, n, off);
                q.p = k.point((r - mid) * 0.001f);
                if (turned) {
                    const vec3 nn = rotate(k.q, n), down = DOWN - nn * dot(DOWN, nn);
                    if (dot(nn, DOWN) < 0.30f && dot(down, was) < 0.02f) mark(q, from), q.n = nn, q.U *= 0.7f; else out = true, outDir = nn;
                }
            }
            const vec3 r = q.p - b.c;
            for (int k = 0; k < 3 && !cut; k++) {
                const float l = dot(r, b.r.c[k]);
                if (std::fabs(l) <= b.h[k] + 1e-5f || std::fabs(dot(q.n, b.r.c[k])) > 0.5f) continue;
                const vec3 nn = b.r.c[k] * (l > 0 ? 1.f : -1.f);
                q.p += nn * (b.h[k] - std::fabs(l));
                if (dot(nn, DOWN) < 0.30f) mark(q, from), q.n = nn, q.U *= 0.7f; else out = true, outDir = nn;
                break;
            }
            if (q.on == Rill::Thing) { const phys::Body& k = world->bodies[size_t(q.which)]; q.rest = k.local(q.p), q.rn = rotate(conj(k.q), q.n); }
        }
        if (q.trail > 0.0011f || out) mark(q, q.last.x > 1e8f ? from : q.last);
        if (out) overEdge(q, outDir);
        else if (q.on != Rill::Patch) {                       // the ground, or somebody else, in its way
            Rill to = q;
            if (q.on == Rill::Solid && dot(dir, DOWN) > 0.3f) {     // down a wall to where the floor meets it
                const vec3 toe = q.p + q.n * 0.0008f + dir * 0.0016f;
                int floor_ = -1;
                vec3 up;
                world->near(toe, 0.001f, [&](int k) {
                    const phys::Static& s = world->statics[size_t(k)];
                    if (k == q.which || floor_ >= 0 || !s.on || s.disc) return;
                    const vec3 l = s.r.tmul(toe - s.c);
                    for (int i = 0; i < 3; i++) if (std::fabs(l[i]) > s.h[i]) return;
                    for (int i = 0; i < 3; i++) if (const vec3 u = s.r.c[i] * sgn(dot(s.r.c[i], DOWN) * -1); dot(u, DOWN) < -0.9f && s.h[i] - dot(toe - s.c, u) < 0.006f) floor_ = k, up = u;
                });
                if (floor_ >= 0) {
                    bool known = false;
                    if (up.y > 0.9f) for (size_t k = 0; k < patches.size() && !known; k++) if (vec2 uv; patches[k].n.y > 0.94f && patches[k].at(toe, 0.006f, uv)) pour(int(k), uv, q.V * 0.001f, q.water), known = true;
                    const vec3 onto = toe + q.n * 0.002f;
                    if (!known) pourOn(floor_, onto + up * (std::max(0.f, 0.f)), up, q.V * 0.001f, q.water);
                    q.V = 0;
                }
            } else if (q.on == Rill::Body && DOWN.y * dir.y > 0.3f && q.rest.y - body->lo.y < 1.2f && ground(q.p + dir * 0.0016f, {0, 1, 0}, 0.0022f, to, q.which) && to.on == Rill::Patch && to.n.y > 0.94f) pour(to.which, to.uv, q.V * 0.001f, q.water), q.V = 0;
        }
        if (q.V < 0.02f) { laid_ += std::max(q.V, 0.f), gone(); continue; }
        // it runs into another one, and they are one
        for (size_t k = 0; k < rills.size(); k++) {
            Rill& o = rills[k];
            if (&o == &q || o.on != q.on || o.which != q.which || o.V <= 0 || len2(o.p - q.p) > sq(0.45f * D + 0.0005f)) continue;
            const float f = o.V / (o.V + q.V);
            q.water = lerp(q.water, o.water, f), q.U = lerp(q.U, o.U, f), q.age = lerp(q.age, o.age, f), q.V += o.V, o.V = 0;
        }
        i++;
    }
    std::erase_if(rills, [](const Rill& q) { return q.V <= 0; });
}
// The film behind a running bead, as a line on whatever it runs over.
void Fluids::mark(Rill& q, vec3 from) {
    const float l = length(q.p - from), D = footprint(std::max(q.V, 0.2f) * 1e-9f, 1.0f), wide = std::max(0.34f * D, 0.0004f);
    if (l > 0.02f || q.owed <= 0) { q.trail = 0, q.last = q.p; return; }
    const float th = q.owed / std::max((l + 2 * wide) * 2 * wide * 1e6f * 0.6f, 1e-3f);
    const vec4 am{th * (1 - q.water), th * q.water, 0, 0};
    const vec3 m = (from + q.p) * 0.5f, d = q.p - from;
    const float half = 0.5f * l + wide;
    if (q.on == Rill::Patch) {
        const ::Patch& s = patches[size_t(q.which)];
        vec2 uv;
        s.at(m, 1, uv), stain(q.which, uv, half, 10, am, std::atan2(dot(d, s.v), dot(d, s.u)), clampf(wide / half, 0.05f, 1.f));
    } else if (q.on == Rill::Body) {
        for (const Target& t : *now_) if (t.id == q.which) {
            const vec3 r{dot(d, t.box.r.c[0]), dot(d, t.box.r.c[1]), dot(d, t.box.r.c[2])};
            const float x = std::fabs(q.rn.z) > 0.5f ? r.x * sgn(q.rn.z) : std::fabs(q.rn.x) > 0.5f ? -r.z * sgn(q.rn.x) : r.x, y = std::fabs(q.rn.y) > 0.5f ? r.z : -r.y;
            onBody(t.tile, q.rest - r * 500.f, q.rn, half * 1000, 10, am, std::atan2(y, x), clampf(wide / half, 0.05f, 1.f));
        }
    } else if (q.on == Rill::Solid) paint(q.which, m, q.n, d, half, 10, am, clampf(wide / half, 0.05f, 1.f));
    else streak(q, from, q.p, wide * 0.55f);
    q.owed = 0, q.trail = 0, q.last = q.p;
}
// All the liquid that is running, hanging or falling right now, mm^3.
float Fluids::moving() const {
    float v = 0;
    for (const Rill& q : rills) v += q.V;
    for (const Drop& d : drops) if (d.kind < 2) v += 4.18879f * d.r * d.r * d.r * 1e9f;
    return v;
}
int Fluids::hovering() const {
    int k = 0;
    for (const Rill& q : rills) {
        Form f;
        vec3 r, n = q.rn;
        float off = 0;
        if (q.on == Rill::Body) { for (const Target& t : *now_) if (t.id == q.which && t.e) f = {t.e->wound.data(), t.e->nick.data(), t.lo, t.box.h * 1000.f}, r = q.rest, f.onto(r, n, off); }
        else if (q.on == Rill::Thing && form && form(q.which, f)) r = q.rest * 1000.f + f.lo + f.half, f.onto(r, n, off);
        k += off > 1.2f;
    }
    return k;
}
// A bead on a surface is a low cap that meets it at the contact angle, not a ball that lies there; it draws a tail when it runs. One that
// hangs from an edge is a drop with a neck, longer the heavier it gets.
static float facing(vec3 n) {        // two times twelve bits, the sphere folded onto a square
    const float l = std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z);
    float x = n.x / l, y = n.y / l;
    if (n.z < 0) { const float t = (1 - std::fabs(y)) * (x < 0 ? -1.f : 1.f); y = (1 - std::fabs(x)) * (y < 0 ? -1.f : 1.f), x = t; }
    return std::round((x * 0.5f + 0.5f) * 4095) + 4096 * std::round((y * 0.5f + 0.5f) * 4095);
}
void Fluids::beads(std::vector<Strand>& out) const {
    auto lies = [&](vec3 n, float deep) { out.back().pad[0] = facing(n), out.back().pad[1] = deep; };     // nothing of it shows on the far side of an edge
    for (const Streak& s : streaks) {
        vec3 a = s.a, b = s.b, n = s.n;
        if (s.body >= 0) { const phys::Body& k = world->bodies[size_t(s.body)]; a = k.point(s.a), b = k.point(s.b), n = rotate(k.q, s.n); }
        const float dry = sat(s.t / 200), r = s.r * (1 - 0.35f * dry);
        out.push_back({a - n * (r * 0.90f), r, b - n * (r * 0.90f), r, s.water > 0.5f ? 1.f : 0.f, s.seed});     // sunk in: only its back shows
        lies(n, r * 0.90f);
    }
    for (const Rill& q : rills) {
        if (q.V < 0.05f) continue;
        const vec3 p = q.p, n = q.n;
        const float look = q.water > 0.5f ? (q.amber ? 1.25f : 1.f) : 0.f;
        const vec3 tang = DOWN - n * dot(DOWN, n), down = length(tang) > 0.05f ? normalize(tang) : vec3{};
        if (q.rim) {
            // never a ball: what hangs there is drawn out into a thin thread, longer the more of it there is, thickest at its lower end
            const float s = sat(q.V / (hang(EDGE, q.water) * 1e9f)), r = std::min(q.radius(), 0.00045f) * lerp(0.6f, 1.f, s), l = 0.0008f + 0.0062f * s * s;
            out.push_back({p + DOWN * l - n * (r * 0.55f * (1 - s)), r, p - n * (r * 0.5f), r * 0.45f, look, q.seed});
            continue;
        }
        const Wetting& w = wetting(q);
        // Blood runs over what it has wetted already, and lies there much flatter than on clean ground.
        const float th = std::min(0.42f * (w.adv + w.rec), lerp(0.40f, 1.2f, q.water)), D = footprint(q.V * 1e-9f, th), R = 0.5f * D / std::sin(th), deep = R * std::cos(th), tail = D * std::min(0.25f + q.U * 16, 2.6f);
        out.push_back({p - n * deep, R, p - down * tail - n * deep, std::max(deep, 0.f) + (R - std::max(deep, 0.f)) * 0.72f, look, q.seed});
        if (deep > 0) lies(n, deep);
    }
}
