#include "sim/fluids.h"
#include "sim/eraser.h"

// What flies there, as the laws know it.
static nature::Liquid liquidOf(int kind, int owner) { return kind == 0 ? nature::BLOOD : owner == -9 ? nature::URINE : owner == Fluids::JET ? nature::SOAP : nature::TEARS; }
// What a drop does where it strikes: how wide the mark is (radius, mm), how deep it stands there (mm), and what flies up again.
struct Strike { float vol = 0, wide = 0, deep = 0, lean = 1; nature::Crown crown; };
static Strike strike(const Drop& d, vec3 n, phys::Material on) {
    using namespace nature;
    Strike o;
    const Liquid l = liquidOf(d.kind, d.owner);
    const Flow& f = nature::of(l);
    const Matter& m = nature::of(on);
    const float sp = std::max(length(d.v), 0.02f), into = std::fabs(dot(d.v, n)), thick = thickness(l, sp / d.r, d.age);
    o.crown = splash(f, thick, sp, into, d.r, m.rough);
    o.vol = 4.18879f * d.r * d.r * d.r * 1e9f * (1 - o.crown.share);
    o.wide = d.r * 1000 * std::max(spread(f, thick, into, d.r, m.adv), 1.05f), o.deep = o.vol / (3.1416f * o.wide * o.wide * 0.55f);
    o.lean = clampf(into / sp, 0.18f, 1);                  // the sine of the angle it comes in at is the shape of the mark (Balthazard)
    return o;
}
phys::Material Fluids::stuff(vec3 p) const {
    phys::Material m = phys::M_METAL;
    float best = 0.012f;
    if (world) world->near(p, 0.012f, [&](int k) {
        const phys::Static& s = world->statics[size_t(k)];
        if (!s.on) return;
        const vec3 q = s.r.tmul(p - s.c), g{std::fabs(q.x) - s.h.x, std::fabs(q.y) - s.h.y, std::fabs(q.z) - s.h.z};
        const float out = std::max(g.x, std::max(g.y, g.z));
        if (std::fabs(out) < best) best = std::fabs(out), m = s.mat;
    });
    return m;
}

static uint64_t cellOf(vec3 p, vec3 n) {
    auto c = [](float v) { return uint64_t(int64_t(std::floor(v / 0.03f)) & 0xFFFFF); };
    return c(p.x) | c(p.y) << 20 | c(p.z) << 40 | uint64_t(Stains::sideOf(n)) << 60;
}

vec2 bodyUv(vec3 p, vec3 n) {
    vec3 a = vabs(n);
    float y = clampf(p.y, 0, 70);
    if (a.y > std::max(a.x, a.z)) {
        vec2 q = n.y > 0 ? vec2{p.x + 15, p.z + 8} : vec2{p.x + 46, p.z + 8};
        return {(q.x + 0.5f) / 96, (71 + q.y) / 88};
    }
    float s;
    if (a.z >= a.x) s = n.z > 0 ? p.x + 15 : 46 + (15 - p.x);
    else s = n.x > 0 ? 30 + (8 - p.z) : 76 + (p.z + 8);
    return {(s + 2) / 96, (70 - y) / 88};
}

float Patch::soiled(vec2 uv) const {
    int cx = int(uv.x * GX), cy = int(uv.y * GY);
    float s = 0, n = 0;
    for (int y = std::max(cy - 1, 0); y <= std::min(cy + 1, GY - 1); y++)
        for (int x = std::max(cx - 1, 0); x <= std::min(cx + 1, GX - 1); x++) s += wet[y][x] + dried[y][x] + 0.8f * grime[y][x], n++;
    return n > 0 ? sat(s / n) : 0;
}
float Patch::bloody() const {
    float s = 0;
    for (int y = 0; y < GY; y++)
        for (int x = 0; x < GX; x++) s += sat((wet[y][x] + dried[y][x]) * 3);
    return s / (GX * GY);
}
float Patch::dirty() const {
    float s = 0;
    for (int y = 0; y < GY; y++)
        for (int x = 0; x < GX; x++) s += sat(grime[y][x]);
    return s / (GX * GY);
}

void Fluids::emit(vec3 p, vec3 v, float r, int kind, int owner, int link, int stream) {
    if (int(drops.size()) >= MOST) return;
    if (kind == 0 && stream < 0 && r > 0.0014f) r = 0.0014f;
    if (kind == 0 && owner >= 0) {
        const float ml = 4.18879e6f * r * r * r, got = ask(owner, ml);
        if (got < 0.12f * ml) return;
        r *= std::cbrt(got / ml);
    }
    drops.push_back({p, v, r, 0, uint8_t(kind), link, owner, rng.f(), stream});
}

void Fluids::pour(int patch, vec2 uv, float cc, float water) {
    const Patch& s = patches[size_t(patch)];
    Pool* p = nullptr;
    for (Pool& q : pools_) {
        if (q.patch != patch) continue;
        const float R = 0.001f * std::sqrt(q.cc * 1000 / (3.1416f * 0.42f));
        const vec2 d{(uv.x - q.uv.x) * s.w, (uv.y - q.uv.y) * s.h};
        if (length(d) < R + 0.012f) { p = &q; break; }
    }
    if (!p) {
        if (pools_.size() >= 48) pools_.erase(pools_.begin());
        pools_.push_back({patch, uv, 0.02f, 0}), p = &pools_.back();
    }
    p->cc += cc, p->t = 0;
    // The new blood shows at the rim, a little more on one side than on the other, as floors are.
    const float R = 0.001f * std::sqrt(p->cc * 1000 / (3.1416f * 0.42f));
    const float a = rng.range(0, 6.2832f), k = std::sqrt(rng.range(0.10f, 1.05f)), r = R * k * (1 + 0.28f * std::sin(a * 2 + float(patch) + 40 * p->uv.x) + 0.17f * std::sin(a * 3 + 70 * p->uv.y));
    const vec2 at{p->uv.x + std::cos(a) * r / s.w, p->uv.y + std::sin(a) * r / s.h};
    if (at.x < 0.004f || at.x > 0.996f || at.y < 0.004f || at.y > 0.996f) {
        const vec2 in{clampf(at.x, 0.001f, 0.999f), clampf(at.y, 0.001f, 0.999f)};
        const vec3 e = s.point(in), out = normalize(s.u * ((at.x > 0.996f) - (at.x < 0.004f)) + s.v * ((at.y > 0.996f) - (at.y < 0.004f)));
        bool wall = false;                                 // a pane or a rim keeps it in
        if (world) world->near(e, 0.012f, [&](int k) {
            const phys::Static& w = world->statics[size_t(k)];
            const vec3 r = e + out * 0.004f + s.n * 0.004f - w.c;
            wall |= w.on && std::fabs(dot(r, w.r.c[0])) < w.h.x + 0.004f && std::fabs(dot(r, w.r.c[1])) < w.h.y && std::fabs(dot(r, w.r.c[2])) < w.h.z + 0.004f;
        });
        if (!wall) {
            p->cc -= cc;
            Rill q;
            q.on = Rill::Patch, q.which = patch, q.uv = in, q.p = e, q.n = s.n, q.V = cc * 1000, q.water = water, q.rim = true;
            if (now_) overEdge(q, out);
            seep(q);
            return;
        }
    }
    laid_ += cc * 1000;
    const float size = std::max(0.004f, 0.42f * R + 0.002f), thick = cc * 1000 / (3.1416f * sq(size * 1000) * 0.45f);
    stain(patch, at, size, 5, {thick * (1 - water), thick * water, 0, 0}, rng.range(0, 6.28f), rng.range(0.7f, 1.f));
}

void Fluids::pourOn(int solid, vec3 at, vec3 n, float cc, float water) {
    if (!world || solid < 0 || solid >= int(world->statics.size())) return;
    const phys::Static& s = world->statics[size_t(solid)];
    const vec3 home = still(s, at);
    Pool* p = nullptr;
    for (Pool& q : pools_)
        if (q.patch < 0 && std::fabs(q.p.y - home.y) < 0.004f && length(q.p - home) < 0.012f + 0.001f * std::sqrt(q.cc * 1000 / (3.1416f * 0.42f))) { p = &q; break; }
    if (!p) {
        if (pools_.size() >= 48) pools_.erase(pools_.begin());
        pools_.push_back({-1, {}, 0.02f, 0, solid, home}), p = &pools_.back();
    }
    p->cc += cc, p->t = 0;
    const float R = 0.001f * std::sqrt(p->cc * 1000 / (3.1416f * 0.42f));
    const float a = rng.range(0, 6.2832f), r = R * std::sqrt(rng.range(0.10f, 1.05f)) * (1 + 0.28f * std::sin(a * 2 + 400 * p->p.x) + 0.17f * std::sin(a * 3 + 700 * p->p.z));
    vec3 u = normalize(cross(n, std::fabs(n.z) < 0.9f ? vec3{0, 0, 1} : vec3{1, 0, 0}));
    const vec3 to = at + (p->p - home) * (s.rides >= 0 ? 0.f : 1.f) + (u * std::cos(a) + cross(n, u) * std::sin(a)) * r;
    const float size = std::max(0.004f, 0.42f * R + 0.002f), thick = cc * 1000 / (3.1416f * sq(size * 1000) * 0.45f);
    // over the edge of this floor and onto the next one, or down
    if (soil(to, n, 0.004f, size, 5, {thick * (1 - water), thick * water, 0, 0}, rng.range(0, 6.28f), rng.range(0.7f, 1.f))) { laid_ += cc * 1000; return; }
    p->cc -= cc;
    Rill q;
    q.on = Rill::Solid, q.which = solid, q.n = n, q.V = cc * 1000, q.water = water, q.rim = true, q.p = to;
    vec3 out{};
    const vec3 l = s.r.tmul(to - s.c);
    vec3 in = l;
    for (int k = 0; k < 3; k++) if (const float m = s.disc && k == 2 ? s.h.x : s.h[k]; std::fabs(l[k]) > m && std::fabs(dot(s.r.c[k], n)) < 0.5f) in[k] = sgn(l[k]) * m, out += s.r.c[k] * sgn(l[k]);
    if (len2(out) < 1e-6f) { laid_ += cc * 1000; return; }      // under something that stands there
    q.p = s.c + s.r * in;
    if (now_) overEdge(q, normalize(out));
    seep(q);
}

void Fluids::spray(vec3 p, vec3 dir, float speed, float spread, int n, float r, int kind, int owner) {
    dir = normalize(dir);
    if (kind < 2) {
        // Liquid is not flung out as balls: it leaves in fingers that stretch into threads and break up into fine drops, the
        // foremost fast and small, the last slow and larger. Nothing bigger than a millimetre and a half across flies.
        const int fingers = std::max(1, int(std::ceil(float(n) / 13)));
        r = std::min(r, 0.0011f);
        for (int i = 0; i < fingers; i++) {
            const vec3 d = normalize(dir + rng.dir() * spread * rng.f()), from = p + rng.dir() * 0.0012f;
            const float top = speed * rng.range(0.55f, 1.25f), size = r * rng.range(0.34f, 0.66f);
            int link = -1;
            for (int k = 0, m = 4 + rng.below(4); k < m; k++) {
                const float u = float(k) / float(m - 1);
                const size_t was = drops.size();
                emit(from - d * (0.0009f * float(k)), d * (top * (1 - 0.42f * u)) + rng.dir() * (0.03f * speed), size * (0.55f + 0.45f * u) * rng.range(0.8f, 1.15f), kind, owner, link);
                link = drops.size() > was ? int(was) : -1;
            }
        }
        return;
    }
    for (int i = 0; i < n; i++) {
        vec3 d = normalize(dir + rng.dir() * spread * rng.f());
        float f = rng.f();
        // small ones fly fast, large ones slowly
        emit(p + rng.dir() * 0.001f, d * (speed * (0.35f + 0.9f * (1 - f) * rng.f() + 0.25f)), r * (0.35f + 1.1f * f * f), kind, owner);
    }
}

static constexpr float TINT = 0.03f;       // how much of what the jet loosens is still in the water that stays on the ground
void Fluids::advance(float dt, const std::vector<Target>& targets) {
    ring.w = std::min(ring.w + dt, 9.f);
    now_ = &targets;
    for (size_t i = 0; i < traces_.size();) if ((traces_[i].t += dt) > 0.16f) traces_[i] = traces_.back(), traces_.pop_back(); else i++;
    for (size_t i = 0; i < pools_.size();) if ((pools_[i].t += dt) > 40) pools_[i] = pools_.back(), pools_.pop_back(); else i++;
    for (size_t i = 0; i < puffs.size();) {
        Puff& q = puffs[i];
        q.t += dt;
        if (q.t > q.life) { puffs[i] = puffs.back(), puffs.pop_back(); continue; }
        // Warm or light it rises, cold or heavy it sinks; it draws in the air it goes through, and is slowed, cooled and thinned by that.
        static constexpr nature::Air WHAT[] = {nature::STEAM, nature::FART, {28.96f, 20}, nature::SMOKE, nature::BREATH};
        const vec3 eddy{noise1(q.t * 1.7f, uint32_t(q.seed * 9999)), 0.4f * noise1(q.t * 1.3f, uint32_t(q.seed * 9999) + 3), noise1(q.t * 1.5f, uint32_t(q.seed * 9999) + 7)};
        nature::Cloud c{q.p, q.v, q.r, q.share};
        const vec3 fall{0, q.kind == Puff::Dust ? -0.025f : 0.f, 0};                      // grains of thirty micrometres
        nature::drifts(c, WHAT[q.kind], windAt(q.p) + eddy * 0.022f + fall, dt);
        q.p = c.p, q.v = c.v, q.r = std::min(c.r, 0.09f), q.share = c.share;
        i++;
    }
    drops.reserve(size_t(MOST) + 256);                     // a drop that bursts adds others while it is being looked at
    for (size_t i = 0; i < drops.size();) {
        Drop& d = drops[i];
        d.age += dt;
        const nature::Liquid what = liquidOf(d.kind, d.owner);
        const nature::Flow& f = nature::of(what);
        const vec3 rel = d.v - windAt(d.p);
        d.v += vec3{0, -nature::G, 0} * dt;
        // the air: for the finest it is thick as syrup, so the step is never longer than what is left of the speed
        if (const vec3 brake = nature::airDrag(rel, d.r, d.kind == 2 ? 1350.f : d.kind == 3 ? 2100.f : f.density) * (d.kind >= 2 ? 2.2f : 1.f); len2(brake) > 0) {
            const float k = length(brake) * dt / std::max(length(rel), 1e-5f);
            d.v += rel * (std::exp(-k) - 1);
        }
        // the thread between two of them: its skin pulls them together, and pinches it off where it has become longer than it is round
        if (d.link >= 0 && d.link < int(drops.size()) && d.kind < 2) {
            Drop& o = drops[size_t(d.link)];
            const vec3 x = o.p - d.p;
            const float l = length(x), neck = std::min(d.r, o.r) * clampf(std::sqrt(0.5f * d.r / std::max(l, d.r)), 0.12f, 0.8f);
            if (l > 2 * 3.1416f * neck) d.neck += dt / (nature::breaksAfter(f, nature::thickness(what, 60, d.age), neck) * (what == nature::BLOOD ? 6.f : 1.f));      // blood draws threads: it is elastic
            if (d.neck > 1 || l > 0.045f || o.age < d.age - 0.05f) d.link = -1;
            else if (l > d.r + o.r) {
                const float md = 4.18879f * f.density * d.r * d.r * d.r, mo = 4.18879f * f.density * o.r * o.r * o.r, away = dot(o.v - d.v, x) / l;
                const float j = std::min(3.1416f * 2 * neck * f.tension * dt, std::max(0.f, away + 0.2f * l / dt) * md * mo / (md + mo));
                d.v += x * (j / (md * l)), o.v -= x * (j / (mo * l));
            }
        } else d.link = -1;
        vec3 a = d.p, b = d.p + d.v * dt;
        float best = 1.0001f;
        int hitPatch = -1, hitTarget = -1;
        vec3 hitN;
        for (size_t k = 0; k < patches.size(); k++) {
            const Patch& s = patches[k];
            float da = dot(a - s.o, s.n), db = dot(b - s.o, s.n);
            if (da < -0.004f || db > d.r * 0.5f || da <= db) continue;
            float t = sat((da - d.r * 0.5f) / std::max(da - db, 1e-7f));
            vec2 uv;
            if (t < best && s.at(a + (b - a) * t, 0.02f, uv)) best = t, hitPatch = int(k), hitN = s.n;
        }
        float len = length(b - a);
        if (len > 1e-7f)
            for (const Target& g : targets) {
                if (g.id == d.owner && d.age < 0.06f) continue;
                vec3 rel = a - g.box.c;
                if (len2(rel) > sq(0.05f + len)) continue;
                vec3 n;
                float t = phys::rayBox(a, (b - a) * (1 / len), g.box, &n);
                if (t < 0 || t / len >= best) continue;
                if (g.e && g.e->volume < 0.97f) {          // through the place where a piece is missing
                    const vec3 q = a + (b - a) * (t / len) - g.box.c;
                    if (!g.e->holds((g.lo + (vec3{dot(q, g.box.r.c[0]), dot(q, g.box.r.c[1]), dot(q, g.box.r.c[2])} + g.box.h) * 1000.f) * 0.97f)) continue;
                }
                best = t / len, hitPatch = -1, hitTarget = int(&g - targets.data()), hitN = n;
            }
        // a wall, a pane, a thing lying about: there it stays as a bead and runs
        int hitSolid = -1, hitThing = -1;
        if (world && len > 1e-7f && d.kind < 2 && d.age > 0.01f) {
            const vec3 dir = (b - a) * (1 / len);
            auto until = [&] { return hitPatch >= 0 || hitTarget >= 0 ? best - 0.02f : best + 2e-5f / len; };      // what is looked at lies on top of them; otherwise to the very end of the step, or it would begin the next one inside
            world->near((a + b) * 0.5f, 0.5f * len + 0.002f, [&](int k) {
                const phys::Static& s = world->statics[size_t(k)];
                if (!s.on) return;
                vec3 n;
                const float t = phys::rayBox(a, dir, {s.c, s.r, s.h}, &n);
                if (t > 1e-5f && t / len < until()) best = t / len, hitPatch = hitTarget = -1, hitSolid = k, hitN = n;
            });
            for (size_t k = 0; k < world->bodies.size(); k++) {
                const phys::Body& s = world->bodies[k];
                if (!s.on || s.hollow || s.h.y > 0.03f || len2(a - s.p) > sq(length(s.h) + len + 0.002f)) continue;       // erasers are looked at above
                vec3 n;
                const float t = phys::rayBox(a, dir, {s.p, toMat(s.q), s.h}, &n);
                if (t > 1e-5f && t / len < until()) best = t / len, hitPatch = hitTarget = hitSolid = -1, hitThing = int(k), hitN = n;
            }
        }
        if (hitSolid >= 0 && hitN.y > 0.975f) {            // a floor nobody keeps an eye on: it lies there
            const vec3 q = a + (b - a) * best, slide = d.v - hitN * dot(d.v, hitN);
            const Strike hit = strike(d, hitN, world->statics[size_t(hitSolid)].mat);
            const float vol = hit.vol, spread = hit.wide, thick = hit.deep, asp = hit.lean;
            landed.push_back({-1, -1, q, d.r, d.kind, d.owner});
            if (d.owner == JET) {
                const float red = scour(-1, hitSolid, q, hitN, 0.011f);
                paint(hitSolid, q, hitN, slide, spread * 0.0016f, 0, {thick * TINT * red, thick * 0.4f, 0, 0}, asp);       // the rest goes down with the water
                drops[i] = drops.back(), drops.pop_back();
                continue;
            }
            const auto wet = spots.find(cellOf(q, hitN));
            if (d.owner == -9 || (d.kind == 0 && wet != spots.end() && wet->second.wet > 0.35f)) pourOn(hitSolid, q, hitN, vol * 0.001f, d.kind == 0 ? 0.f : 1.f);
            else laid_ += vol, paint(hitSolid, q, hitN, slide, spread * 0.001f / std::sqrt(asp), asp < 0.72f ? 9 : 0, d.kind == 0 ? vec4{thick, 0, 0, 0} : vec4{0, thick, 0, 0}, asp < 0.72f ? asp * 0.85f : asp);
            bursts(i, hit.crown, q, hitN);
            if (hitN.y > 0.9f && d.r > 0.0007f) ring = {q.x, q.y, q.z, 0};
            drops[i] = drops.back(), drops.pop_back();
            continue;
        }
        if (hitSolid >= 0 || hitThing >= 0) {
            Rill r;
            r.on = hitSolid >= 0 ? Rill::Solid : Rill::Thing, r.which = hitSolid >= 0 ? hitSolid : hitThing;
            r.p = a + (b - a) * best, r.n = hitN, r.V = 4.18879f * d.r * d.r * d.r * 1e9f, r.water = d.kind == 0 ? 0.f : 1.f, r.amber = d.owner == -9;
            if (hitThing >= 0) { const phys::Body& k = world->bodies[size_t(hitThing)]; r.rest = k.local(r.p), r.rn = rotate(conj(k.q), r.n); }
            landed.push_back({-1, -1, r.p, d.r, d.kind, d.owner});
            if (d.owner == JET) r.water = 1 - 0.10f * (hitSolid >= 0 ? scour(-1, hitSolid, r.p, hitN, 0.011f) : sat(rinse(hitThing, r.p, 0.012f, 0.25f) * 4)), r.V *= 0.5f;
            seep(r);
            drops[i] = drops.back(), drops.pop_back();
            continue;
        }
        if (best <= 1) {
            vec3 q = a + (b - a) * best;
            const float sp = length(d.v), into = std::fabs(dot(d.v, hitN));
            landed.push_back({hitPatch, hitTarget >= 0 ? targets[size_t(hitTarget)].id : -1, q, d.r, d.kind, d.owner});
            const Strike hit = strike(d, hitN, hitTarget >= 0 ? phys::M_RUBBER : stuff(q));
            const float vol = hit.vol, spread = hit.wide, thick = hit.deep;               // mm^3; the radius of the mark and how deep it stands, mm
            if (d.kind < 2) {
                vec4 am = d.kind == 0 ? vec4{thick, 0, 0, 0} : vec4{0, thick, 0, 0};
                if (hitPatch >= 0) {
                    const Patch& s = patches[size_t(hitPatch)];
                    if (d.owner == JET) { const float red = scour(hitPatch, -1, q, hitN, 0.011f); am = vec4{thick * TINT * red, thick * 0.4f, 0, 0}; }
                    vec2 uv;
                    s.at(q, 1, uv);
                    // grazing drops leave long marks
                    vec3 slide = d.v - hitN * dot(d.v, hitN);
                    const float asp = hit.lean;
                    float rot = std::atan2(dot(slide, s.v), dot(slide, s.u));
                    // a jet that sweeps along leaves an unbroken line, in the shape of its path
                    if (d.stream >= 0) {
                        Trace* w = nullptr;
                        for (Trace& t : traces_) if (t.stream == d.stream && t.patch == hitPatch) w = &t;
                        if (w) {
                            const vec2 a0{w->uv.x * s.w, w->uv.y * s.h}, b0{uv.x * s.w, uv.y * s.h}, m = b0 - a0;
                            const float l = length(m), wide = spread * 0.00042f;
                            if (l > 0.0015f && l < 0.045f) stain(hitPatch, (w->uv + uv) * 0.5f, 0.5f * l + wide, 10, am * 0.9f, std::atan2(m.y, m.x), clampf(wide / (0.5f * l + wide), 0.05f, 1.f));
                            w->uv = uv, w->t = 0;
                        } else if (traces_.size() < 64) traces_.push_back({d.stream, hitPatch, uv, 0});
                    }
                    if (const float lean = std::sqrt(std::max(0.f, 1 - s.n.y * s.n.y)); lean > 0.12f && vol > 0.25f) {
                        const float keep = std::min(0.45f, 3.1416f * spread * spread * 0.55f * 0.035f / vol);          // what the wetted spot itself holds
                        Rill r;
                        r.on = Rill::Patch, r.which = hitPatch, r.uv = uv, r.p = s.point(uv), r.n = s.n, r.V = vol * (1 - keep), r.water = d.kind == 0 ? 0.f : 1.f, r.amber = d.owner == -9;
                        am = am * keep, seep(r);
                    }
                    if (s.n.y > 0.7f && (d.owner == -9 || (d.kind == 0 && s.wetAt(uv) > 0.35f))) pour(hitPatch, uv, vol * 0.001f, d.kind == 0 ? 0.f : 1.f);
                    else laid_ += 3.1416f * spread * spread * 0.55f * (am.x + am.y), stain(hitPatch, uv, spread * 0.001f / std::sqrt(asp), asp < 0.72f ? 9 : 0, am, rot, asp < 0.72f ? asp * 0.85f : asp);
                    bursts(i, hit.crown, q, hitN);
            if (hitN.y > 0.9f && d.r > 0.0007f) ring = {q.x, q.y, q.z, 0};
                } else {
                    const Target& g = targets[size_t(hitTarget)];
                    vec3 l{dot(q - g.box.c, g.box.r.c[0]), dot(q - g.box.c, g.box.r.c[1]), dot(q - g.box.c, g.box.r.c[2])};
                    vec3 rest = g.lo + (l + g.box.h) * 1000.f;
                    vec3 rn{dot(hitN, g.box.r.c[0]), dot(hitN, g.box.r.c[1]), dot(hitN, g.box.r.c[2])};
                    const float spot = 3.1416f * spread * spread * 0.55f, keep = std::min(0.6f, spot * 0.040f / vol);
                    if (vol > 0.3f && hitN.y < 0.97f) well(g, rest, rn, vol * (1 - keep), d.kind == 0 ? 0.f : 1.f), am = am * keep;
                    if (g.tile >= 0 && d.owner == JET) onBody(g.tile, rest, rn, 6, 8, {0.22f, 0.10f, 0.07f, 0.10f});
                    if (g.tile >= 0) {
                        // no two drops are alike
                        float q1 = rng.f(), big = 0.34f + 0.95f * q1 * q1;
                        // drawn out along the way it was flying
                        const vec3 sl = d.v - hitN * dot(d.v, hitN), r{dot(sl, g.box.r.c[0]), dot(sl, g.box.r.c[1]), dot(sl, g.box.r.c[2])};
                        const float asp = clampf(into / std::max(sp, 1e-3f), 0.28f, 1);
                        if (asp < 0.72f && std::fabs(rn.y) < 0.5f) onBody(g.tile, rest, rn, spread * big / std::sqrt(asp), 9, am * (1.0f + 0.6f * (1 - q1)), std::atan2(-r.y, std::fabs(rn.z) > 0.5f ? r.x * sgn(rn.z) : -r.z * sgn(rn.x)), asp * 0.85f);
                        else onBody(g.tile, rest, rn, spread * 0.9f * big, rng.chance(0.3f) ? 5 : 0, am * (0.9f + 0.7f * (1 - q1)), rng.range(0, 6.28f));
                    }
                }
            }
            drops[i] = drops.back();
            drops.pop_back();
            continue;
        }
        d.p = b;
        if (d.p.y < -30 || d.age > 6) {
            drops[i] = drops.back();
            drops.pop_back();
            continue;
        }
        i++;
    }
    // links may point at moved entries; a wrong link breaks by distance on the next step
    for (Drop& d : drops)
        if (d.link >= int(drops.size())) d.link = -1;
}

// The crown: as many as there are, as small and as fast as that, flat over the ground and away from where it came down. Together no more than left it.
void Fluids::bursts(size_t i, const nature::Crown& c, vec3 at, vec3 n) {
    if (c.n <= 0) return;
    const Drop o = drops[i];
    const int room = int(size_t(MOST) * 3 / 4) - int(drops.size()), m = std::min({c.n, room, 18});
    const vec3 slide = o.v - n * dot(o.v, n), a = normalize(cross(n, std::fabs(n.y) < 0.9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), b = cross(n, a);
    const float r = o.r * std::cbrt(c.share / float(std::max(m, 1))), turn = rng.range(0, 6.28f);
    for (int k = 0; k < m; k++) {
        const float w = turn + 6.2832f * (float(k) + rng.range(-0.3f, 0.3f)) / float(m), up = rng.range(0.25f, 0.85f);
        emit(at + n * 0.0006f, (a * std::cos(w) + b * std::sin(w)) * (c.speed * rng.range(0.5f, 1.1f)) + n * (c.speed * up) + slide * 0.35f, r * rng.range(0.7f, 1.15f), o.kind, o.owner >= 0 ? -1 : o.owner);
    }
}

void Fluids::puff(Puff::Kind k, vec3 p, vec3 v, float r, float life, float dens) {
    if (puffs.size() >= 160) return;
    puffs.push_back({k, p, v, r, 0, life, dens, rng.f()});
}
void Fluids::clouds(std::vector<Strand>& out) const {
    for (const Puff& q : puffs) {
        const float u = q.t / q.life, a = q.dens * smooth(0, 0.10f, u) * (1 - smooth(0.35f, 1, u)) * clampf(6 * std::sqrt(q.share), 0.25f, 1.f);
        if (a < 0.004f) continue;
        Strand s{q.p, q.r, q.p + vec3{0, q.r * 0.12f, 0}, q.r, float(q.kind), q.seed};
        s.pad[0] = a, s.pad[1] = u, out.push_back(s);
    }
}

void Fluids::threads(std::vector<Strand>& out) const {
    for (const Drop& d : drops) {
        const float look = d.owner == -9 ? 1.25f : float(d.kind);      // fruit juice and the like: amber
        if (d.kind >= 2) { out.push_back({d.p, d.r, d.p + rng_dir(d.seed) * d.r * 1.6f, d.r * 0.7f, float(d.kind), d.seed}); continue; }
        // What falls is seen as a fine thread, as long as the way it goes while the eye looks, and no thicker than a pencil line: never a ball
        // that hangs in the air. What has only just come loose cannot be told from the wet skin behind it yet.
        const bool tap = d.stream >= 990001;                                 // out of a tap: a whole rope of water
        const float most = tap ? 0.0034f : 0.00042f, near = tap ? 0.055f : 0.022f, sp = length(d.v), thick = std::min(d.r, most) * smooth(0.04f, 0.32f, sp);
        if (thick < 0.00005f) continue;
        if (d.link >= 0) {
            const Drop& o = drops[size_t(d.link)];
            const float l = length(o.p - d.p);
            if (l < near) {
                const float thin = 0.35f + 0.65f * (1 - l / near);
                out.push_back({d.p, thick * thin, o.p, std::min(o.r, most) * thin, look, d.seed});
                continue;
            }
        }
        const float full = 1.333f * d.r * d.r * d.r / (thick * thick), l = std::clamp(sp * 0.022f, thick, std::max(full, thick));
        out.push_back({d.p, thick, d.p - d.v * (l / sp), thick * 0.30f, look, d.seed});
    }
}

// How far a box reaches on that side of it, along the two axes of the pages there.
vec4 Fluids::reach(vec3 p, vec3 n, const phys::Static& s) const {       // p, n: as they are remembered
    vec3 U, V, D;
    Stains::axes(Stains::sideOf(n), U, V, D);
    const vec3 c = still(s, s.c);
    const mat3 R = s.rides >= 0 ? mat3{} : s.r;
    if (s.disc) { const float e = Stains::sideOf(n) / 2 == 1 ? s.h.x : s.h.y; return {dot(c, U) - s.h.x, dot(c, V) - e, dot(c, U) + s.h.x, dot(c, V) + e}; }
    // the four corners of the side itself
    int ax = 0;
    for (int k = 1; k < 3; k++) if (std::fabs(dot(R.c[k], n)) > std::fabs(dot(R.c[ax], n))) ax = k;
    const int i = (ax + 1) % 3, j = (ax + 2) % 3;
    const vec3 m = p - R.c[i] * dot(p - c, R.c[i]) - R.c[j] * dot(p - c, R.c[j]);
    vec4 o{1e6f, 1e6f, -1e6f, -1e6f};
    for (int k = 0; k < 4; k++) {
        const vec3 q = m + R.c[i] * (k & 1 ? s.h[i] : -s.h[i]) + R.c[j] * (k & 2 ? s.h[j] : -s.h[j]);
        o = {std::min(o.x, dot(q, U)), std::min(o.y, dot(q, V)), std::max(o.z, dot(q, U)), std::max(o.w, dot(q, V))};
    }
    return o;
}
// How much of a cell (a square of so many metres round c, in the plane of U and V) a stroke round mid covers: half its length big, half its width r.
static float covered(vec2 c, vec2 half, vec2 mid, vec2 along, float big, float r) {
    int in = 0;
    for (int k = 0; k < 9; k++) {
        const vec2 e{c.x + half.x * 0.67f * float(k % 3 - 1) - mid.x, c.y + half.y * 0.67f * float(k / 3 - 1) - mid.y};
        const float x = std::fabs(e.x * along.x + e.y * along.y), y = std::fabs(-e.x * along.y + e.y * along.x);
        in += sq(x / big) + sq(y / r) < 1.35f;
    }
    return float(in) / 9;
}
// What damp cloth takes with one stroke of what has dried on, and what comes off with something out of the bottle; the same for dirt.
static constexpr float DRY_OFF[2] = {0.30f, 0.85f}, DIRT_OFF[2] = {0.30f, 0.88f};
void Fluids::paint(int solid, vec3 p, vec3 n, vec3 along, float radius, int kind, vec4 amount, float aspect) {
    const phys::Static& s = world->statics[size_t(solid)];
    Lay l;
    const auto turn = [&](vec3 d) { return s.rides >= 0 ? s.r.tmul(d) : d; };
    l.p = still(s, p), l.n = turn(n), l.along = turn(along), l.r = radius, l.asp = aspect, l.kind = kind, l.amount = amount, l.seed = rng.f(), l.anchor = s.anchor, l.dom = reach(l.p, l.n, s);
    lays.push_back(l);
    if (kind == 8 || spots.size() > 9000 || (s.rides >= 0 && s.anchor == 3)) return;
    Spot& c = spots[cellOf(p, n)];
    const float k = std::min(3.14f * radius * radius * aspect / (0.03f * 0.03f), 1.f);
    if (c.wet + c.dried + c.grime == 0) c.p = p, c.n = n;
    c.wet = std::min(1.f, c.wet + k * std::min(amount.x * 6, 1.f)), c.dried = std::min(1.f, c.dried + k * std::min(amount.z, 1.f)), c.grime = std::min(1.f, c.grime + k * std::min(amount.w, 1.f));
}
nature::Wet Fluids::film(vec3 p) const {
    nature::Wet w;
    const vec3 up{0, 1, 0};
    for (const Patch& k : patches) if (vec2 uv; k.n.y > 0.7f && k.at(p, 0.012f, uv)) {
        const int x = std::clamp(int(uv.x * Patch::GX), 0, Patch::GX - 1), y = std::clamp(int(uv.y * Patch::GY), 0, Patch::GY - 1);
        return {0, sat(k.wet[y][x] * 1.6f), sat(0.5f * k.grime[y][x]), 0};
    }
    if (const auto c = spots.find(cellOf(p, up)); c != spots.end() && std::fabs(c->second.p.y - p.y) < 0.02f) w.blood = sat(c->second.wet * 1.6f), w.dust = sat(0.5f * c->second.grime);
    return w;
}
float Fluids::soiledAt(vec3 p, vec3 n) const {
    float most = 0;
    for (const Patch& k : patches) if (vec2 uv; dot(k.n, n) > 0.7f && k.at(p, 0.012f, uv)) return k.soiled(uv);
    for (int i = 0; i < 27; i++) {
        const auto c = spots.find(cellOf(p + vec3{float(i % 3 - 1), float(i / 3 % 3 - 1), float(i / 9 - 1)} * 0.03f, n));
        if (c != spots.end() && std::fabs(dot(c->second.p - p, n)) < 0.02f) most = std::max(most, c->second.wet + c->second.dried + 0.8f * c->second.grime);
    }
    return sat(most);
}
float Fluids::rub(int solid, vec3 a, vec3 b, vec3 n, float radius, float clean, float soap) {
    for (size_t k = 0; k < patches.size(); k++)
        if (vec2 u, w; dot(patches[k].n, n) > 0.7f && patches[k].at(b, 0.012f, w)) { patches[k].at(a, 1, u); return wipe(int(k), u, w, radius, clean, soap); }
    if (solid < 0 || !world) return 0;
    const vec3 way = b - a, mid = (a + b) * 0.5f;
    const float len = length(way), big = radius + len * 0.5f, eff = sat(clean) * sat(len / 0.004f);
    const vec3 along = len > 1e-6f ? way / len : normalize(cross(n, std::fabs(n.y) > 0.9f ? vec3{1, 0, 0} : vec3{0, 1, 0}));
    const float dry = lerp(DRY_OFF[0], DRY_OFF[1], sat(soap)), dirt = lerp(DIRT_OFF[0], DIRT_OFF[1], sat(soap));
    paint(solid, mid, n, along, big, 8, {lerp(0.55f, 0.9f, sat(soap)) * eff, 0.75f * eff, dry * eff, dirt * eff}, radius / big);
    float off = 0;
    const int m = int(big / 0.03f) + 1;
    for (int z = -m; z <= m; z++) for (int y = -m; y <= m; y++) for (int x = -m; x <= m; x++) {
        const auto c = spots.find(cellOf(mid + vec3{float(x), float(y), float(z)} * 0.03f, n));
        if (c == spots.end()) continue;
        Spot& q = c->second;
        const vec3 e = q.p - mid;
        if (std::fabs(dot(e, n)) > 0.02f) continue;
        const vec3 side = cross(n, along);
        const float k = covered({dot(e, along), dot(e, side)}, {0.012f, 0.012f}, {}, {1, 0}, big, radius) * eff;
        if (k <= 0) continue;
        auto take = [&](float& v, float f) { const float t = v * f * k; v -= t, off += t; };
        take(q.wet, 0.75f), take(q.dried, dry), take(q.grime, dirt);
        if (q.wet + q.dried + q.grime < 0.02f) spots.erase(c);
    }
    return off;
}
bool Fluids::soil(vec3 p, vec3 n, float reach_, float radius, int kind, vec4 amount, float rot, float aspect) {
    for (size_t k = 0; k < patches.size(); k++)
        if (vec2 uv; dot(patches[k].n, n) > 0.7f && patches[k].at(p, reach_, uv)) { stain(int(k), uv, radius, kind, amount, rot, aspect); return true; }
    if (!world) return false;
    int which = -1;
    float best = reach_;
    vec3 at, side;
    world->near(p, reach_, [&](int k) {
        const phys::Static& s = world->statics[size_t(k)];
        if (!s.on) return;
        for (int i = 0; i < 6; i++) {
            const vec3 u = s.r.c[i / 2] * (i & 1 ? -1.f : 1.f);
            if (dot(u, n) < 0.7f) continue;
            const float d = dot(p - s.c, u) - s.h[i / 2];
            const vec3 q = p - u * d, l = q - s.c;
            const int a = (i / 2 + 1) % 3, b = (i / 2 + 2) % 3;
            if (std::fabs(d) < best && std::fabs(dot(l, s.r.c[a])) < s.h[a] && std::fabs(dot(l, s.r.c[b])) < s.h[b]) best = std::fabs(d), which = k, at = q, side = u;
        }
    });
    if (which < 0) return false;
    vec3 U, V, D;
    Stains::axes(Stains::sideOf(side), U, V, D);
    paint(which, at, side, U * std::cos(rot) + V * std::sin(rot), radius, kind, amount, aspect);
    return true;
}

void Fluids::ooze(int owner, int tile, vec3 rest, vec3 restN, float radiusMm, int kind, vec4 amount, float rot, float aspect) {
    if (amount.x > 0) {
        const float ml = amount.x * 3.1416f * sq(radiusMm) * aspect * 0.00045f, got = ask(owner, ml);
        if (got <= 0) return;
        amount.x *= got / ml;
    }
    if (tile >= 0) onBody(tile, rest, restN, radiusMm, kind, amount, rot, aspect);
}
bool Fluids::shed(int owner, vec3 p, vec3 n, float reach_, float radius, int kind, vec4 amount, float rot, float aspect) {
    const float ml = amount.x * 3.1416f * sq(radius * 1000) * aspect * 0.00045f, got = amount.x > 0 ? ask(owner, ml) : 0;
    if (amount.x > 0) amount.x *= got / ml;
    return soil(p, n, reach_, radius, kind, amount, rot, aspect);
}
static Lay on(const Patch& s, vec3 by, vec2 uv, float radius, int kind, vec4 amount, float rot, float aspect, float seed) {
    Lay l;
    l.p = s.point(uv) + by, l.n = s.n, l.along = s.u * std::cos(rot) + s.v * std::sin(rot), l.r = radius, l.asp = aspect, l.kind = kind, l.amount = amount, l.seed = seed, l.anchor = s.anchor;
    vec3 U, V, D;
    Stains::axes(Stains::sideOf(s.n), U, V, D);
    l.dom = {1e6f, 1e6f, -1e6f, -1e6f};
    for (int k = 0; k < 4; k++) { const vec3 q = s.point({float(k & 1), float(k >> 1)}) + by; l.dom = {std::min(l.dom.x, dot(q, U)), std::min(l.dom.y, dot(q, V)), std::max(l.dom.z, dot(q, U)), std::max(l.dom.w, dot(q, V))}; }
    return l;
}
void Fluids::stain(int patch, vec2 uv, float radius, int kind, vec4 amount, float rot, float aspect) {
    Patch& s = patches[size_t(patch)];
    lays.push_back(on(s, origin - stand[s.anchor], uv, radius, kind, amount, rot, aspect, rng.f()));
    int cx = int(uv.x * Patch::GX), cy = int(uv.y * Patch::GY);
    if (cx < 0 || cy < 0 || cx >= Patch::GX || cy >= Patch::GY) return;
    float cell = s.w * s.h / (Patch::GX * Patch::GY), k = std::min(3.14f * radius * radius * aspect / cell, 1.f);
    s.wet[cy][cx] = std::min(1.f, s.wet[cy][cx] + k * std::min(amount.x * 6, 1.f));
    s.dried[cy][cx] = std::min(1.f, s.dried[cy][cx] + k * std::min(amount.z, 1.f));
    s.grime[cy][cx] = std::min(1.f, s.grime[cy][cx] + k * std::min(amount.w, 1.f));
}

void Fluids::veil(int patch, float dirt) {
    for (auto& row : patches[size_t(patch)].grime) for (float& g : row) g = sat(g + dirt);       // the rooms themselves grow old in the picture
}

float Fluids::soak(vec3 a, vec3 b, vec3 n, float radius) {
    float v = 0;
    const vec3 way = b - a;
    const float l2 = std::max(dot(way, way), 1e-9f);
    auto in = [&](vec3 p, float more) { const vec3 q = a + way * clampf(dot(p - a, way) / l2, 0, 1); return length(p - q) < radius + more && std::fabs(dot(p - q, n)) < 0.012f; };
    for (Rill& q : rills) if ((q.on == Rill::Patch || q.on == Rill::Solid) && in(q.p, q.radius())) v += q.V, q.V = 0;
    std::erase_if(rills, [](const Rill& q) { return q.V <= 0; });
    std::erase_if(streaks, [&](const Streak& s) { return s.body < 0 && in((s.a + s.b) * 0.5f, 0); });
    std::erase_if(pools_, [&](const Pool& p) { if (!in(p.patch >= 0 && p.solid < 0 ? patches[size_t(p.patch)].point(p.uv) : p.p, 0)) return false; v += 1000 * p.cc; return true; });
    return v;
}
float Fluids::wipe(int patch, vec2 a, vec2 b, float radius, float clean, float soap) {
    Patch& s = patches[size_t(patch)];
    const vec2 d{(b.x - a.x) * s.w, (b.y - a.y) * s.h}, mid = (a + b) * 0.5f;
    const float len = length(d), rot = len > 1e-6f ? std::atan2(d.y, d.x) : 0, big = radius + len * 0.5f;
    // wet blood lifts easily, dried blood hardly at all
    const float eff = sat(clean) * sat(len / 0.004f);
    const float dry = lerp(DRY_OFF[0], DRY_OFF[1], sat(soap)), dirt = lerp(DIRT_OFF[0], DIRT_OFF[1], sat(soap));
    lays.push_back(on(s, origin - stand[s.anchor], mid, big, 8, {lerp(0.55f, 0.9f, sat(soap)) * eff, 0.75f * eff, dry * eff, dirt * eff}, rot, radius / big, rng.f()));
    if (clean < 0.5f && eff > 0) lays.push_back(on(s, origin - stand[s.anchor], mid, big, 1, {0.010f * (1 - clean), 0.004f, 0.02f * (1 - clean), 0}, rot, radius / big, rng.f()));       // a soaked cloth smears
    float off = 0;
    for (int y = 0; y < Patch::GY; y++)
        for (int x = 0; x < Patch::GX; x++) {
            vec2 c{(float(x) + 0.5f) / Patch::GX, (float(y) + 0.5f) / Patch::GY};
            const vec2 e{(c.x - mid.x) * s.w, (c.y - mid.y) * s.h}, half{0.5f * s.w / Patch::GX, 0.5f * s.h / Patch::GY};
            if (std::fabs(e.x) > big + half.x || std::fabs(e.y) > big + half.y) continue;
            const float k = covered(e, half, {}, len > 1e-6f ? d * (1 / len) : vec2{1, 0}, big, radius) * eff;
            if (k <= 0) continue;
            auto take = [&](float& v, float f) { float t = v * f * k; v -= t, off += t; };
            take(s.wet[y][x], 0.75f), take(s.dried[y][x], dry), take(s.grime[y][x], dirt);
            if (s.wet[y][x] + s.dried[y][x] < 0.012f) s.wet[y][x] = s.dried[y][x] = 0;
        }
    return off;
}

void Fluids::onBody(int tile, vec3 rest, vec3 n, float radiusMm, int kind, vec4 amount, float rot, float aspect) {
    if (tile < 0) return;
    rest = vmin(vmax(rest, vec3{-15, 0, -8}), vec3{15, 70, 8});
    Splat w;
    w.tile = tile, w.uv = bodyUv(rest, n), w.size = {radiusMm / 96, radiusMm * aspect / 96}, w.kind = kind, w.amount = amount, w.rot = rot, w.seed = rng.f();
    splats.push_back(w);
}

void Fluids::night(float fade) {
    for (Patch& s : patches)
        for (int y = 0; y < Patch::GY; y++)
            for (int x = 0; x < Patch::GX; x++) {
                s.dried[y][x] = sat(s.dried[y][x] + 0.8f * s.wet[y][x]) * (1 - fade);
                s.wet[y][x] = 0;
            }
    for (auto& [_, q] : spots) q.dried = sat(q.dried + 0.8f * q.wet) * (1 - fade), q.wet = 0;
    std::erase_if(spots, [](const auto& q) { return q.second.wet + q.second.dried + q.second.grime < 0.02f; });
    drops.clear(), puffs.clear(), rills.clear();
    for (Streak& s : streaks) s.t += 90;
}
