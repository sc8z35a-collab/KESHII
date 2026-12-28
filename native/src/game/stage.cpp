#include "game/stage.h"

using namespace mind;
using phys::Body;

int TilePool::take(int id, Fx& fx) {
    clock++;
    int best = -1;
    for (int i = 0; i < BODY_TILES; i++) {
        if (owner[i] == id) return i;
        if (owner[i] == 0) { best = i; break; }
    }
    if (best < 0) return -1;
    owner[best] = id, age[best] = clock;
    fx.clearTiles.push_back(best);
    return best;
}

// ---------------------------------------------------------------------------------------------- layout
void Stage::addStatic(vec3 c, vec3 h, phys::Material m, int id, float yaw) {
    phys::Static s;
    s.c = c, s.h = h, s.mat = m, s.id = id;
    if (yaw != 0) s.r = toMat(axisAngle({0, 1, 0}, yaw));
    phys.statics.push_back(s);
}
static Patch patch(vec3 o, vec3 u, float w, vec3 v, float h, vec3 n) {
    Patch p;
    p.o = o, p.u = u, p.v = v, p.n = n, p.w = w, p.h = h;
    return p;
}

void Stage::build(int s) {
    using namespace phys;
    site = s;
    phys.statics.clear();
    std::vector<Patch> old = std::move(fluids.patches);
    fluids.patches.clear();
    if (s == FACTORY) {
        lo = {-0.80f, -0.2f, -0.52f}, hi = {1.35f, 0.75f, 0.33f};
        // bench with the chute hole
        addStatic({-0.5955f, -0.025f, -0.13f}, {0.3045f, 0.025f, 0.525f}, M_METAL, ST_FLOOR);
        addStatic({0.6635f, -0.025f, -0.13f}, {0.8365f, 0.025f, 0.525f}, M_METAL, ST_FLOOR);
        addStatic({-0.232f, -0.025f, -0.3575f}, {0.059f, 0.025f, 0.2975f}, M_METAL, ST_FLOOR);
        addStatic({-0.232f, -0.025f, 0.2235f}, {0.059f, 0.025f, 0.1715f}, M_METAL, ST_FLOOR);
        addStatic({-0.232f, 0.008f, -0.0685f}, {0.076f, 0.008f, 0.0085f}, M_METAL, ST_FLOOR);
        addStatic({-0.232f, 0.008f, 0.0605f}, {0.076f, 0.008f, 0.0085f}, M_METAL, ST_FLOOR);
        addStatic({-0.2995f, 0.008f, -0.004f}, {0.0085f, 0.008f, 0.056f}, M_METAL, ST_FLOOR);
        addStatic({-0.1645f, 0.008f, -0.004f}, {0.0085f, 0.008f, 0.056f}, M_METAL, ST_FLOOR);
        // walls of the shaft
        addStatic({-0.232f, -0.20f, -0.065f}, {0.07f, 0.16f, 0.005f}, M_METAL, ST_WALL), addStatic({-0.232f, -0.20f, 0.057f}, {0.07f, 0.16f, 0.005f}, M_METAL, ST_WALL);
        addStatic({-0.296f, -0.20f, -0.004f}, {0.005f, 0.16f, 0.06f}, M_METAL, ST_WALL), addStatic({-0.168f, -0.20f, -0.004f}, {0.005f, 0.16f, 0.06f}, M_METAL, ST_WALL);
        // throwing range
        addStatic({0.05f, 0.003f, -0.345f}, {0.30f, 0.003f, 0.17f}, M_METAL, ST_THROW_FLOOR);
        addStatic({-0.259f, 0.0045f, -0.345f}, {0.009f, 0.0045f, 0.17f}, M_METAL, ST_FLOOR), addStatic({0.359f, 0.0045f, -0.345f}, {0.009f, 0.0045f, 0.17f}, M_METAL, ST_FLOOR);
        addStatic({0.05f, 0.0045f, -0.166f}, {0.318f, 0.0045f, 0.009f}, M_METAL, ST_FLOOR);
        addStatic({0.05f, 0.23f, -0.56f}, {0.33f, 0.23f, 0.04f}, M_CONCRETE, ST_THROW_WALL);
        addStatic({-0.295f, 0.25f, -0.55f}, {0.015f, 0.25f, 0.0375f}, M_METAL, ST_WALL), addStatic({0.395f, 0.25f, -0.55f}, {0.015f, 0.25f, 0.0375f}, M_METAL, ST_WALL);
        // turntable
        Static t;
        t.c = {0, 0.018f, 0}, t.h = {0.076f, 0.018f, 0}, t.disc = true, t.mat = M_MAT, t.id = ST_TABLE, t.friction = 0.95f;
        phys.statics.push_back(t);
        // conveyor
        belt = int(phys.statics.size());
        const float yaw = -0.6435f;
        addStatic({-0.478f, 0.028f, -0.359f}, {0.475f, 0.012f, 0.027f}, M_MAT, ST_BELT, yaw);
        phys.statics.back().friction = 0.9f;
        for (int k = -1; k <= 1; k += 2) addStatic(vec3{-0.478f, 0.028f, -0.359f} + vec3{-0.6f, 0, 0.8f} * (0.0335f * float(k)), {0.485f, 0.0155f, 0.0035f}, M_METAL, ST_FLOOR, yaw);
        // scrap bin, tray, packing stand, tape, goods, roller way
        Static b;
        b.c = {-0.135f, 0.041f, -0.345f}, b.h = {0.048f, 0.041f, 0}, b.disc = true, b.id = ST_BIN;
        phys.statics.push_back(b);
        addStatic({0.222f, 0.0035f, -0.082f}, {0.098f, 0.0035f, 0.070f}, M_PLASTIC, ST_TRAY);
        for (int k = -1; k <= 1; k += 2) addStatic({0.222f + float(k) * 0.098f, 0.009f, -0.082f}, {0.002f, 0.009f, 0.072f}, M_PLASTIC, ST_TRAY), addStatic({0.222f, 0.009f, -0.082f + float(k) * 0.070f}, {0.100f, 0.009f, 0.002f}, M_PLASTIC, ST_TRAY);
        Static st;
        st.c = {0.4922f, 0.055f, -0.0019f}, st.r = {{{0.6947f, 0, 0.7193f}, {-0.4228f, 0.8090f, 0.4083f}, {-0.5819f, -0.5878f, 0.5620f}}}, st.h = {0.1225f, 0.003f, 0.075f};
        phys.statics.push_back(st);
        addStatic({0.6575f, 0.047f, 0.148f}, {0.050f, 0.047f, 0.050f}, M_CARD, ST_WALL);
        addStatic({0.86f, 0.018f, 0.10f}, {0.15f, 0.018f, 0.10f}, M_CARD, ST_FLOOR, -0.37f);
        for (vec3 c : {vec3{0.62f, 0.045f, -0.40f}, vec3{0.83f, 0.045f, -0.43f}, vec3{0.72f, 0.132f, -0.42f}, vec3{0.60f, 0.045f, -0.55f}}) addStatic(c, {0.095f, 0.0425f, 0.045f}, M_CARD, ST_WALL, -0.14f);
        addStatic({1.195f, 0.024f, -0.38f}, {0.50f, 0.024f, 0.13f}, M_METAL, ST_FLOOR, 0.5932f);
        // the inspector's side, the far side: nothing leaves the bench
        addStatic({0.2f, 0.5f, 0.40f}, {1.4f, 0.6f, 0.05f}, M_WOOD, ST_WALL), addStatic({0.2f, 0.5f, -0.74f}, {1.4f, 0.6f, 0.10f}, M_CONCRETE, ST_WALL);
        addStatic({-0.95f, 0.5f, -0.1f}, {0.05f, 0.6f, 0.8f}, M_METAL, ST_WALL), addStatic({1.50f, 0.5f, -0.1f}, {0.05f, 0.6f, 0.8f}, M_METAL, ST_WALL);
        exitDir = {1, 0.1f, -0.2f};
        fluids.patches = {patch({-0.40f, 0, -0.17f}, {1, 0, 0}, 0.88f, {0, 0, 1}, 0.42f, {0, 1, 0}), patch({-0.075f, 0.036f, -0.075f}, {1, 0, 0}, 0.15f, {0, 0, 1}, 0.15f, {0, 1, 0}),
                          patch({-0.25f, 0.006f, -0.515f}, {1, 0, 0}, 0.60f, {0, 0, 1}, 0.34f, {0, 1, 0}), patch({-0.28f, 0.40f, -0.52f}, {1, 0, 0}, 0.66f, {0, -1, 0}, 0.40f, {0, 0, 1})};
    } else if (s == PIT) {
        lo = {-0.60f, -0.02f, -0.60f}, hi = {0.60f, 0.42f, 0.15f};
        // the basin is dished toward the drain: four gently tilted slabs and flat margins
        const float th = 0.0238f;
        for (int k = 0; k < 4; k++) {
            float a = float(k) * PI / 2;
            vec3 e{std::cos(a), 0, std::sin(a)};
            Static f;
            vec3 ax = normalize(e + vec3{0, th, 0}), n = normalize(vec3{0, 1, 0} - e * th);
            f.r = {{ax, n, cross(ax, n)}};
            f.c = vec3{0.02f, -0.010f, -0.24f} - n * 0.02f, f.h = {0.42f, 0.02f, 0.42f}, f.mat = M_CONCRETE, f.id = ST_FLOOR, f.friction = 0.8f;
            phys.statics.push_back(f);
        }
        addStatic({0.55f, -0.02f, -0.22f}, {0.11f, 0.02f, 0.45f}, M_CONCRETE, ST_FLOOR), addStatic({-0.53f, -0.02f, -0.22f}, {0.13f, 0.02f, 0.45f}, M_CONCRETE, ST_FLOOR);
        addStatic({0, 0.3f, -0.675f}, {0.7f, 0.4f, 0.05f}, M_CONCRETE, ST_WALL), addStatic({0, 0.3f, 0.23f}, {0.7f, 0.4f, 0.05f}, M_CONCRETE, ST_WALL);
        addStatic({-0.685f, 0.3f, -0.2f}, {0.05f, 0.4f, 0.5f}, M_CONCRETE, ST_WALL), addStatic({0.685f, 0.3f, -0.2f}, {0.05f, 0.4f, 0.5f}, M_CONCRETE, ST_WALL);
        addStatic({-0.455f, 0.018f, -0.235f}, {0.095f, 0.018f, 0.085f}, M_METAL, ST_FLOOR), addStatic({-0.455f, 0.041f, -0.235f}, {0.075f, 0.005f, 0.065f}, M_METAL, ST_PRESS);
        for (int k = -1; k <= 1; k += 2) {
            Static c;
            c.c = {-0.455f + 0.083f * float(k), 0.205f, -0.305f}, c.h = {0.0115f, 0.17f, 0}, c.disc = true, c.id = ST_WALL;
            phys.statics.push_back(c);
        }
        addStatic({0.470f, 0.004f, -0.300f}, {0.080f, 0.004f, 0.070f}, M_METAL, ST_LIFT);
        for (int k = 0; k < 4; k++) addStatic({0.470f + (k & 1 ? 0.072f : -0.072f), 0.215f, -0.300f + (k & 2 ? 0.062f : -0.062f)}, {0.005f, 0.22f, 0.005f}, M_METAL, ST_WALL);
        exitDir = {0.8f, 0.4f, -0.3f};
        fluids.patches = {patch({-0.635f, 0, -0.62f}, {1, 0, 0}, 1.27f, {0, 0, 1}, 0.82f, {0, 1, 0}), patch({-0.635f, 0.34f, -0.625f}, {1, 0, 0}, 1.27f, {0, -1, 0}, 0.34f, {0, 0, 1})};
    }
    // keep the stains when a layout is rebuilt
    for (size_t i = 0; i < fluids.patches.size() && i < old.size(); i++) {
        memcpy(fluids.patches[i].wet, old[i].wet, sizeof old[i].wet), memcpy(fluids.patches[i].dried, old[i].dried, sizeof old[i].dried), memcpy(fluids.patches[i].grime, old[i].grime, sizeof old[i].grime);
    }
}

void Stage::buildHome(int level) {
    using namespace phys;
    static const vec3 SZ[4] = {{0.24f, 0.13f, 0.16f}, {0.28f, 0.13f, 0.18f}, {0.36f, 0.14f, 0.22f}, {0.46f, 0.15f, 0.28f}};
    vec3 z = SZ[std::min(std::max(level, 0), 3)];
    site = HOME;
    phys.statics.clear();
    lo = {-0.70f, -0.125f, -0.40f}, hi = {0.70f, 0.6f, 0.44f};
    float w = z.x / 2, d = z.z / 2;
    addStatic({0, -0.0025f, 0}, {w + 0.003f, 0.0025f, d + 0.003f}, M_PLASTIC, ST_FLOOR);
    addStatic({-w - 0.0015f, z.y / 2, 0}, {0.0015f, z.y / 2, d}, M_PLASTIC, ST_WALL), addStatic({w + 0.0015f, z.y / 2, 0}, {0.0015f, z.y / 2, d}, M_PLASTIC, ST_WALL);
    addStatic({0, z.y / 2, -d - 0.0015f}, {w, z.y / 2, 0.0015f}, M_PLASTIC, ST_WALL), addStatic({0, z.y / 2, d + 0.0015f}, {w, z.y / 2, 0.0015f}, M_PLASTIC, ST_WALL);
    for (Static& g : phys.statics) g.open = true;
    addStatic({0, -0.145f, 0}, {0.75f, 0.02f, 0.46f}, M_WOOD, ST_DESK);
    addStatic({0.0f, 0.3f, 0.50f}, {0.8f, 0.5f, 0.04f}, M_WOOD, ST_WALL), addStatic({0, 0.3f, -0.46f}, {0.8f, 0.5f, 0.04f}, M_WOOD, ST_WALL);
    addStatic({-0.79f, 0.3f, 0}, {0.04f, 0.5f, 0.5f}, M_WOOD, ST_WALL), addStatic({0.79f, 0.3f, 0}, {0.04f, 0.5f, 0.5f}, M_WOOD, ST_WALL);
    exitDir = {0, 1, 0};
    std::vector<Patch> old = std::move(fluids.patches);
    fluids.patches = {patch({-0.23f, 0, -0.14f}, {1, 0, 0}, 0.46f, {0, 0, 1}, 0.28f, {0, 1, 0}), patch({-0.45f, -0.125f, 0.10f}, {1, 0, 0}, 0.90f, {0, 0, 1}, 0.34f, {0, 1, 0})};
    if (old.size() == 2) for (size_t i = 0; i < 2; i++) memcpy(fluids.patches[i].wet, old[i].wet, sizeof old[i].wet), memcpy(fluids.patches[i].dried, old[i].dried, sizeof old[i].dried), memcpy(fluids.patches[i].grime, old[i].grime, sizeof old[i].grime);
}

// ------------------------------------------------------------------------------------------ housekeeping
Actor* Stage::find(int id) {
    for (auto& a : actors)
        if (a->e.id == id) return a.get();
    return nullptr;
}
Bit* Stage::bit(int id) {
    for (Bit& b : bits)
        if (b.id == id) return &b;
    return nullptr;
}
Loose* Stage::looseSleeve(int id) {
    for (Loose& l : loose)
        if (l.id == id) return &l;
    return nullptr;
}
static void bodyShape(Body& b, const Eraser& e) {
    vec3 grow = e.naked() ? vec3{} : vec3{0.5f, 0, 0.4f};
    b.h = (e.half() + grow) * 0.001f;
    b.mass(std::max(0.045f * e.volume, 0.006f));
}
void Stage::refit(Actor& a) {
    if (a.body < 0) return;
    Body& b = phys.bodies[size_t(a.body)];
    // the foot stays where it is, the centre moves
    vec3 t{a.g.tx, a.g.ty, a.g.tz};
    bodyShape(b, a.e);
    b.p = t + rotate(b.q, a.e.centre() * 0.001f);
    b.wake();
}
Actor& Stage::spawn(std::unique_ptr<Actor> up, vec3 ft, float yaw, vec3 vel) {
    Actor& a = *up;
    Body b;
    b.q = axisAngle({0, 1, 0}, yaw);
    bodyShape(b, a.e);
    b.p = ft + rotate(b.q, a.e.centre() * 0.001f);
    b.v = vel;
    b.user = a.e.id;
    a.body = phys.add(b);
    a.held = false, a.slot = -1, a.order = {}, a.foe = -1, a.think = rng.range(0.2f, 2);
    a.a.start(a.e);
    a.a.lastV = vel;
    actors.push_back(std::move(up));
    transform(a);
    return a;
}
void Stage::removeBody(int& i) {
    if (i >= 0) phys.remove(i);
    i = -1;
}
std::unique_ptr<Actor> Stage::take(int id) {
    for (size_t i = 0; i < actors.size(); i++)
        if (actors[i]->e.id == id) {
            std::unique_ptr<Actor> a = std::move(actors[i]);
            actors.erase(actors.begin() + long(i));
            removeBody(a->body);
            for (auto& o : actors)
                if (o->foe == id) o->foe = -1;
            std::erase_if(later_, [&](const Later& l) { return l.to == id; });
            return a;
        }
    return nullptr;
}
vec3 Stage::foot(const Actor& a) const { return {a.g.tx, a.g.ty, a.g.tz}; }
vec3 Stage::restToWorld(const Actor& a, vec3 mm) const { return body::restToWorld(a.g, mm); }
vec3 Stage::worldToRest(const Actor& a, vec3 w) const { return body::toLocal(a.g, w); }
phys::Box Stage::boxOf(const Actor& a) const {
    vec3 c = a.e.centre();
    return {vec3{a.g.tx, a.g.ty, a.g.tz} + (a.g.r0 * c.x + a.g.r1 * c.y + a.g.r2 * c.z) * 0.001f, {{a.g.r0, a.g.r1, a.g.r2}}, a.e.half() * 0.001f};
}
void Stage::transform(Actor& a) {
    if (a.body < 0) return;
    const Body& b = phys.bodies[size_t(a.body)];
    mat3 r = toMat(b.q);
    a.g.r0 = r.c[0], a.g.r1 = r.c[1], a.g.r2 = r.c[2];
    vec3 t = b.p - r * (a.e.centre() * 0.001f);
    a.g.tx = t.x, a.g.ty = t.y, a.g.tz = t.z;
    a.upAxis = r.c[1];
}
void Stage::putAt(Actor& a, vec3 ft, float yaw) {
    Body& b = phys.bodies[size_t(a.body)];
    b.q = axisAngle({0, 1, 0}, yaw);
    b.p = ft + rotate(b.q, a.e.centre() * 0.001f) + vec3{0, 0.0004f, 0};
    b.v = b.w = {};
    b.held = false;
    b.wake();
    transform(a);
}
float Stage::filthAt(vec3 p) const {
    float s = age * 0.75f;
    vec2 uv;
    for (const Patch& k : fluids.patches)
        if (k.at(p, 0.05f, uv)) s = std::max(s, k.soiled(uv) + 0.35f * age);
    return sat(s);
}
void Stage::settle() {
    for (auto& a : actors)
        if (a->body >= 0) a->restP = phys.bodies[size_t(a->body)].p, a->restQ = phys.bodies[size_t(a->body)].q;
    for (Bit& b : bits)
        if (b.body >= 0) b.restP = phys.bodies[size_t(b.body)].p, b.restQ = phys.bodies[size_t(b.body)].q;
    for (Loose& l : loose)
        if (l.body >= 0) l.restP = phys.bodies[size_t(l.body)].p, l.restQ = phys.bodies[size_t(l.body)].q;
}
static Body bitBody(const Severed& s, int id) {
    Body b;
    b.h = vmax((s.hi - s.lo) * 0.0005f, vec3{0.0015f, 0.0015f, 0.0015f});
    b.mass(std::max(0.045f * s.volume, 0.0025f));
    b.user = id, b.friction = 0.6f, b.restitution = 0.12f, b.mat = phys::M_FLESH;
    return b;
}
static Body sleeveBody(int id) {
    Body b;
    b.h = {0.0155f, 0.0205f, 0.0085f};
    b.mass(0.004f);
    b.user = id, b.friction = 0.5f, b.restitution = 0.15f, b.linDamp = 1.2f, b.angDamp = 1.5f, b.mat = phys::M_CARD;
    return b;
}
void Stage::restore() {
    phys.clear();
    for (auto& a : actors) {
        Body b;
        b.p = a->restP, b.q = normalize(a->restQ);
        bodyShape(b, a->e);
        b.user = a->e.id;
        a->body = phys.add(b);
        a->a.start(a->e);
        a->tile = -1;
        transform(*a);
    }
    for (Bit& b : bits) {
        Body k = bitBody(b.s, b.id);
        k.p = b.restP, k.q = normalize(b.restQ);
        b.body = phys.add(k), b.tile = -1;
    }
    for (Loose& l : loose) {
        Body k = sleeveBody(l.id);
        k.p = l.restP, k.q = normalize(l.restQ);
        l.body = phys.add(k);
    }
}

void Stage::repaint(Actor& a, Fx& fx) {
    const Eraser& e = a.e;
    float raw = 0;
    for (const Wound& w : e.wound) if (w.on() && w.healed < 0.6f) raw += 0.5f;
    for (const Nick& n : e.nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.6f) raw += 0.2f;
    if (raw + e.bruise + e.dirt < 0.15f) return;
    if (a.tile < 0) a.tile = tiles->take(e.id, fx);
    if (a.tile < 0) return;
    Rng r(e.seed ^ 77);
    auto side = [&](vec3 p) { return std::fabs(p.x) > 13.5f ? vec3{sgn(p.x), 0, 0} : vec3{0, 0, p.z >= 0 ? 1.f : -1.f}; };
    auto blot = [&](vec3 at, float spread, int n, float k) {
        for (int i = 0; i < n; i++) {
            vec3 p = at + vec3{r.normal(), r.normal() - 0.8f, r.normal()} * spread;
            p = vmin(vmax(p, e.lo), e.hi);
            if (std::fabs(p.x) < 13 && std::fabs(p.z) < 7.5f) p.z = p.z >= 0 ? 8.f : -8.f;
            fluids.onBody(a.tile, p, side(p), r.range(1.2f, 4.5f), r.chance(0.5f) ? 0 : 1, {0, 0, k * r.range(0.3f, 0.9f), 0}, r.range(0, 6));
        }
    };
    vec3 c = e.centre();
    for (const Wound& w : e.wound) if (w.on() && w.healed < 0.9f) blot(c + w.n * (w.d - dot(w.n, c)), 6, 9, 1 - w.healed);
    for (const Nick& n : e.nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.9f) blot(n.c, 2 + n.r, 4, 1 - n.healed);
    for (int i = 0; i < int(e.dirt * 14); i++) {
        vec3 p{r.range(-15, 15), r.range(0, 70), r.chance(0.7f) ? 8.f : -8.f};
        fluids.onBody(a.tile, p, side(p), r.range(3, 9), 6, {0, 0, 0, 0.5f * e.dirt}, r.range(0, 6));
    }
}

// ----------------------------------------------------------------------------------------------- feelings
void Stage::feel(Actor& a, Stim s, float strength, int source, vec3 where, Part part) {
    if (a.e.dead) return;
    Event ev{s, strength, source, where, part};
    a.e.mind.feel(ev);
    a.a.jolt(a.e, ev);
}
void Stage::tell(Stim s, vec3 at, float radius, float strength, int except, int source) {
    for (auto& a : actors) {
        if (a->e.id == except || a->e.dead) continue;
        float d = length(foot(*a) + vec3{0, 0.04f, 0} - at);
        if (d > radius) continue;
        float k = strength * (1 - 0.65f * d / radius);
        // news takes a moment to sink in, and not the same moment for everybody
        later_.push_back({0.05f + rng.f() * (0.35f - 0.22f * a->e.mind.trait[JUMPY]) + 0.25f * a->e.mind.stiff(), a->e.id, {s, k, source, at, P_CHEST}});
    }
}

// ------------------------------------------------------------------------------------------------- injuries
Loose* Stage::strip(Actor& a, Fx& fx, bool byForce) {
    if (a.e.naked()) return nullptr;
    Loose l;
    l.s = a.e.sleeve, l.owner = a.e.id, l.seed = a.e.seed, l.id = (*nextId)++;
    Body b = sleeveBody(l.id);
    const Body& o = phys.bodies[size_t(a.body)];
    b.q = o.q, b.p = foot(a) + rotate(o.q, vec3{0, 0.0205f - 0.030f, 0});
    b.v = o.v + rotate(o.q, vec3{0, -0.25f, 0.05f});
    l.s.shift = 0;
    a.e.sleeve = Sleeve{};
    a.e.sleeve.pattern = -1;
    a.tug = 0;
    l.body = phys.add(b);
    loose.push_back(l);
    refit(a);
    if (byForce) feel(a, S_SLEEVE_OFF, 1);
    else feel(a, S_SLEEVE_OFF, 0.7f);
    fx.play(Snd::SleevePop, foot(a), 0.8f, rng.range(0.92f, 1.1f));
    tell(S_SEE_NAKED, foot(a), 0.45f, 0.8f, a.e.id, a.e.id);
    return &loose.back();
}
void Stage::dress(Actor& a, const Sleeve& s, Fx& fx) {
    a.e.sleeve = s;
    a.e.sleeve.shift = 0;
    refit(a);
    feel(a, S_SLEEVE_ON, 1);
    fx.play(Snd::SleeveSlide, foot(a), 0.7f, 1);
}
void Stage::kill(Actor& a, Fx& fx) {
    if (a.e.dead) return;
    a.e.dead = true;
    a.order = {};
    cry(a, Voice::Death, 0.8f, fx);
    tell(S_SEE_DEATH, foot(a), 0.7f, 1, a.e.id, a.e.id);
}
// ------------------------------------------------------------------------------------------------ voices
void Stage::voice(Actor& a, int clip, float gain, Fx& fx) {
    const Look& l = a.e.look;
    SoundReq r;
    r.clip = clip, r.at = restToWorld(a, {0, 52, 9}), r.gain = gain, r.who = a.e.id, r.rasp = l.rasp * 0.5f;
    // small throats: a little higher than people, the old ones deeper and rougher again
    r.pitch = (1.05f + 0.5f * (l.voice - 1) + 0.06f * float(l.throat >> 1)) * (1 - 0.07f * a.e.mind.stiff()) * rng.range(0.98f, 1.02f);
    r.wall = a.place == AT_BOX && a.hidden ? 2 : wall;
    r.gain *= a.held ? 1.1f : 0.72f;
    a.clip = clip, a.speaking = (*bank)[clip].sec / r.pitch;
    voicesUp_ += 1;
    fx.sounds.push_back(r);
}
// A crowd takes turns, more or less: whoever hurts or shouts is heard, small talk waits for a gap.
bool Stage::mayTalk(const Actor& a, Topic t, float force) {
    float need = 0.22f * std::max(voicesUp_ - 1.2f, 0.f) + (t != Topic::Count && lately_[size_t(t)] > 0 ? 0.45f : 0.f);
    return force + (a.held ? 0.4f : 0.f) + 0.12f * rng.f() > need;
}
float Stage::cry(Actor& a, Voice v, float force, Fx& fx) {
    if (v == Voice::None) return 0;
    if (v == Voice::Chew) { fx.play(Snd::Crunch, restToWorld(a, {0, 50, 8}), 0.12f + 0.2f * force, 1.5f); return 0; }
    int c = bank && bank->ready() ? bank->pick(audio::CRY, int(v), a.e.look.throat & 1, nullptr, rng, a.clip) : -1;
    if (c >= 0) { voice(a, c, 0.30f + 0.75f * std::min(force, 1.1f), fx); return a.speaking; }
    // no wordless recording: it finds words after all
    static const std::pair<Voice, Topic> WORDS[] = {{Voice::Plead, Topic::Plead}, {Voice::Beg, Topic::Plead}, {Voice::Shy, Topic::Shy}, {Voice::Mutter, Topic::Mutter}, {Voice::Hum, Topic::Hum}, {Voice::Boast, Topic::Boast}, {Voice::Effort, Topic::Effort}};
    for (auto& [k, t] : WORDS) if (k == v) return say(a, t, force, fx);
    a.speaking = 0.6f;
    return a.speaking;
}
float Stage::say(Actor& a, Topic t, float force, Fx& fx, int to) {
    if (t == Topic::Count) return 0;
    a.said = t, lately_[size_t(t)] = rng.range(3.5f, 9);
    float w[audio::PERSONAS];
    a.e.mind.persona(w);
    int c = bank && bank->ready() ? bank->pick(audio::SPOKEN, int(t), a.e.look.throat & 1, w, rng, a.clip) : -1;
    if (c >= 0) voice(a, c, 0.40f + 0.65f * std::min(force, 1.1f), fx);
    else a.speaking = 1.2f;
    // whoever is spoken to may have something to say to that
    static const std::pair<Topic, Topic> REPLY[] = {{Topic::Greet, Topic::GreetBack}, {Topic::Chat, Topic::ChatBack}, {Topic::Rumour, Topic::RumourBack}, {Topic::Insult, Topic::InsultBack}, {Topic::Help, Topic::HelpBack},
                                                    {Topic::Comfort, Topic::HelpBack}, {Topic::Rent, Topic::RentBack}, {Topic::Bully, Topic::Bullied}, {Topic::Threaten, Topic::Disarm}, {Topic::Mine, Topic::InsultBack}};
    if (to >= 0)
        for (auto& [k, r] : REPLY) if (k == t) answers_.push_back({a.speaking + rng.range(0.10f, 0.55f), to, a.e.id, r, clampf(force * rng.range(0.7f, 1.1f), 0.15f, 0.8f)});
    return a.speaking;
}

static Part partAt(vec3 r) {
    if (r.y > 62) return P_HEAD;
    if (r.y > 44) return r.z > 4 ? P_FACE : P_HEAD;
    if (r.y < 6) return P_BASE;
    if (r.z < -5) return P_BACK;
    if (r.x > 11) return P_LEFT;
    if (r.x < -11) return P_RIGHT;
    return r.y > 28 ? P_CHEST : P_BELLY;
}
bool Stage::sever(Actor& a, vec3 n, float d, int kind, Fx& fx) {
    Severed s;
    float jag = kind == 0 ? 2.4f : kind == 1 ? 0.35f : 0.12f;
    vec3 t = foot(a);
    float before = a.e.volume;
    if (!a.e.cut(n, d, jag, s)) return false;
    // the sleeve goes with whichever part holds more of it
    if (a.e.sleeve.pattern >= 0 && a.e.lo.y > 24) a.e.sleeve = Sleeve{}, a.e.sleeve.pattern = -1;
    else if (a.e.sleeve.pattern >= 0 && kind > 0 && s.lo.y < 38) a.e.sleeve.torn = sat(a.e.sleeve.torn + 0.35f);
    a.tug = 0;
    phys::Body old = phys.bodies[size_t(a.body)];
    refit(a);
    if (a.tile < 0) a.tile = tiles->take(a.e.id, fx);
    Bit b;
    b.s = s, b.id = (*nextId)++;
    b.tile = tiles->take(b.id, fx);
    Body k = bitBody(s, b.id);
    k.q = old.q;
    k.p = t + rotate(old.q, (s.lo + s.hi) * 0.0005f);
    vec3 out = rotate(old.q, normalize((s.lo + s.hi) * 0.5f - a.e.centre()));
    k.v = old.v + out * 0.35f + vec3{0, 0.25f, 0};
    k.w = old.w + rng.dir() * 4;
    b.body = phys.add(k);
    bits.push_back(b);
    float lost = before - a.e.volume;
    vec3 c = (s.lo + s.hi) * 0.5f;
    vec3 wound = lerp(body::toWorld(a.g, a.e.centre()), body::toWorld(a.g, c), 0.5f);
    // scissors bleed more than the press: everything is opened at once
    int amount = int(clampf(14 + 240 * lost, 14, 110) * (kind == 0 ? 0.8f : kind == 1 ? 1.25f : 1.f));
    fluids.spray(wound, out + vec3{0, 0.5f, 0.2f}, 0.95f, 0.9f, amount, 0.0011f, 0, a.e.id);
    if (a.tile >= 0) for (int i = 0; i < 6; i++) fluids.onBody(a.tile, vec3{rng.range(-15, 15), rng.range(20, 60), 8}, {0, 0, 1}, rng.range(1, 3.4f), 2, {0.10f, 0, 0, 0}, rng.range(0, 6));
    feel(a, kind == 0 ? S_TEAR : kind == 1 ? S_CUT : S_KNIFE_CUT, 1, -1, t, partAt(c));
    feel(a, S_PART_LOST, sat(0.4f + 4 * lost), -1, t);
    tell(kind == 0 ? S_SEE_TORN : S_SEE_CUT, t, 0.75f, 1, a.e.id, a.e.id);
    fx.play(kind == 0 ? Snd::Rip : kind == 1 ? Snd::Snip : Snd::Slice, t, 1, rng.range(0.9f, 1.1f));
    fx.play(Snd::Splat, t, 0.7f, rng.range(0.85f, 1.15f));
    fx.haptic(1, 2);
    if (a.e.damage() > rules::DAMAGE_OK) misdeeds.push_back({a.e.dead ? 1 : 0, sat(0.25f + lost * 2), t});
    if (a.e.dead) kill(a, fx);
    return true;
}
bool Stage::severArm(Actor& a, int side, float at, int kind, Fx& fx) {
    Severed s;
    vec3 from = lerp(a.arms[side].s, a.arms[side].w, at);
    if (!a.e.severArm(side, at, s)) return false;
    Bit b;
    b.s = s, b.id = (*nextId)++, b.tile = -1;
    Body k = bitBody(s, b.id);
    k.p = from, k.q = fromTo({0, 1, 0}, normalize(a.arms[side].w - a.arms[side].s));
    k.v = vec3{side ? -0.3f : 0.3f, 0.4f, 0.1f};
    k.w = rng.dir() * 9;
    b.body = phys.add(k);
    bits.push_back(b);
    if (a.tile < 0) a.tile = tiles->take(a.e.id, fx);
    fluids.spray(from, body::dirWorld(a.g, {side ? -1.f : 1.f, 0.3f, 0.3f}), 0.8f, 0.7f, 26, 0.0009f, 0, a.e.id);
    feel(a, kind == 0 ? S_TEAR : kind == 1 ? S_CUT : S_KNIFE_CUT, 0.95f, -1, from, side ? P_ARM_R : P_ARM_L);
    feel(a, S_PART_LOST, 0.9f, -1, from);
    tell(kind == 0 ? S_SEE_TORN : S_SEE_CUT, from, 0.7f, 0.9f, a.e.id, a.e.id);
    fx.play(kind == 0 ? Snd::Rip : Snd::Snip, from, 0.8f, 1.25f);
    fx.haptic(0.9f, 2);
    misdeeds.push_back({0, 0.45f, from});
    return true;
}
void Stage::hurt(Actor& a, vec3 rest, float force, Fx& fx) {
    Eraser& e = a.e;
    e.bruise = sat(e.bruise + 0.10f * force);
    float hold = 0.35f + 0.75f * e.tough;
    float over = force - hold;
    if (over > 0) {
        e.crack = sat(e.crack + 0.35f * over);
        // clamp to the skin and take a chip out of the nearest edge
        vec3 r = vmin(vmax(rest, e.lo), e.hi);
        r.x = r.x >= 0 ? e.hi.x : e.lo.x;
        if (r.y > 40 && r.y < 66 && std::fabs(r.z) > 4) r.y = rng.chance(0.5f) ? e.hi.y : 40;       // not the eyes
        if (rng.f() < 0.35f + over) {
            float rad = clampf(1.6f + 4.2f * over, 1.6f, 6.5f);
            if (e.gouge(r, rad, over > 0.18f)) {
                if (a.tile < 0) a.tile = tiles->take(e.id, fx);
                if (over > 0.18f) fluids.spray(body::toWorld(a.g, r), body::dirWorld(a.g, normalize(r - e.centre())), 0.7f, 1, int(8 + 26 * over), 0.0009f, 0, e.id);
                fx.play(Snd::Crunch, body::toWorld(a.g, r), 0.5f + 0.4f * over, rng.range(0.9f, 1.2f));
            }
        }
    }
    // the nose goes first
    if (force > 0.3f && rest.y > 44 && rng.f() < 0.7f) {
        if (a.tile < 0) a.tile = tiles->take(e.id, fx);
        for (int k = 0; k < 3; k++) fluids.onBody(a.tile, {rng.range(-1.2f, 1.2f), 53, 8}, {0, 0, 1}, 0.9f, 5, {0.12f, 0, 0, 0});
        fluids.spray(body::toWorld(a.g, {0, 53, 9}), body::dirWorld(a.g, {0, 0.1f, 1}), 0.5f, 0.6f, 4, 0.0006f, 0, e.id);
    }
}

// --------------------------------------------------------------------------------------------- collisions
void Stage::impacts(Fx& fx) {
    int voices = 0;
    for (const phys::Hit& h : phys.hits) {
        if (h.speed < 0.35f) continue;
        for (int side = 0; side < 2; side++) {
            int bi = side ? h.b : h.a, other = side ? h.a : h.b;
            if (bi < 0) continue;
            int id = phys.bodies[size_t(bi)].user;
            Actor* a = find(id);
            const phys::Static* st = other < 0 ? &phys.statics[size_t(~other)] : nullptr;
            if (!a) {
                Bit* b = bit(id);
                if (b && b->wet > 0.2f && h.speed > 0.5f) {
                    fx.play(Snd::Splat, h.p, sat(h.speed * 0.22f), rng.range(1.1f, 1.5f));
                    vec2 uv;
                    for (size_t k = 0; k < fluids.patches.size(); k++)
                        if (fluids.patches[k].at(h.p, 0.006f, uv)) fluids.stain(int(k), uv, 0.004f + 0.003f * h.speed, 0, {0.10f * b->wet, 0, 0, 0});
                    b->wet *= 0.85f;
                } else if (looseSleeve(id) && h.speed > 0.6f) fx.play(Snd::Card, h.p, 0.2f, 1.6f);
                continue;
            }
            if (a->held && h.speed < 1.2f) continue;
            if (voices++ < 5) fx.play(st && (st->mat == phys::M_METAL) && h.speed > 1.5f ? Snd::Clank : Snd::Thud, h.p, sat(h.speed * 0.20f), rng.range(0.88f, 1.12f));
            if (h.speed > 1.4f) fx.haptic(sat(h.speed / 6), 1);
            float force = h.speed / 6.2f;
            if (h.speed > 0.8f) {
                vec3 r = worldToRest(*a, h.p);
                feel(*a, S_IMPACT, smooth(0.6f, 5.2f, h.speed), -1, h.p, partAt(r));
                if (h.speed > 1.8f) hurt(*a, r, force, fx);
                // a fair throw tells how tough it is
                if (a->thrown > 0 && h.speed > 2.0f && !a->e.dead) a->e.seenTough = sat(a->e.tough + 0.03f * rng.normal()), a->thrown = 0.4f;
                // printed on whatever it hit
                if (h.speed > 1.2f && a->e.bleeding() > 0.1f) {
                    vec2 uv;
                    for (size_t k = 0; k < fluids.patches.size(); k++)
                        if (fluids.patches[k].at(h.p, 0.02f, uv)) {
                            float s = sat(a->e.bleeding());
                            fluids.stain(int(k), uv, 0.010f + 0.004f * h.speed, 2, {0.16f * s, 0, 0, 0}, rng.range(0, 6));
                            fluids.spray(h.p + h.n * 0.004f, h.n * (side ? -1.f : 1.f), 0.9f, 1, int(10 * s * h.speed), 0.0008f, 0, a->e.id);
                        }
                }
            }
        }
    }
}

// ------------------------------------------------------------------------------------------- what they notice
void Stage::perceive(Actor& a, float dt, const Hand& hand, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    vec3 f = foot(a), c = f + a.upAxis * 0.045f;
    auto every = [&](float s) { return rng.f() < dt / s; };
    float hd = hand.there ? length(hand.p - c) : 10;
    if (a.held) hd = 0;
    if (hand.there && !a.held && a.place != AT_BOX) {
        float toward = hd > 1e-3f ? dot(hand.v, c - hand.p) / hd : 0;
        if (hd < 0.17f && toward > 0.05f && every(0.35f)) feel(a, S_HAND_NEAR, sat(1.2f - hd / 0.17f) * sat(0.4f + toward), -1, hand.p);
        if (hand.tool == 1) {
            if (hd < 0.15f && every(0.3f)) feel(a, S_SCISSORS_NEAR, sat(1.3f - hd / 0.15f), -1, hand.p);
            else if (hd < 0.6f && every(1.5f)) feel(a, S_SCISSORS_SEEN, 1 - hd, -1, hand.p);
        }
        if (hand.tool == 3 && hd < 0.2f && every(0.4f)) feel(a, S_KNIFE_NEAR, sat(1.3f - hd / 0.2f), -1, hand.p);
        if (hand.tool == 2 && hd < 0.7f && every(1.2f)) feel(a, S_SEE_CLEANING, 0.3f + 0.5f * m.belief[B_CLEANING_SHIPS], -1, hand.p);
        if (hand.holding && hd > 0.02f && hd < 0.6f && every(2.0f))
            if (Actor* o = find(hand.holding); o && o->e.mind.emo[PANIC] > 0.35f) feel(a, S_SCREAM, 0.6f, o->e.id, hand.p);
    }
    if (site == FACTORY && a.held) {
        if (length(vec2{c.x + 0.232f, c.z}) < 0.13f && every(0.3f)) feel(a, S_CHUTE_NEAR, 1, -1, {-0.232f, 0, 0});
        if (length(vec2{c.x - 0.222f, c.z + 0.082f}) < 0.14f && every(0.6f)) feel(a, S_SHIP_HINT, 0.7f, -1, {0.222f, 0, -0.082f});
        if (length(c - vec3{0.49f, 0.1f, 0}) < 0.17f && every(0.5f)) feel(a, S_SHIP_HINT, 1, -1, {0.49f, 0.08f, 0});
    }
    if (site == PIT) {
        float dp = length(vec2{c.x + 0.455f, c.z + 0.235f}), dl = length(vec2{c.x - 0.470f, c.z + 0.300f});
        if ((a.held || dp < 0.08f) && dp < 0.15f && every(0.35f)) feel(a, S_PRESS_NEAR, sat(1.4f - dp / 0.15f), -1, {-0.455f, 0.2f, -0.235f});
        if (dl < 0.13f && every(0.8f)) feel(a, S_LIFT_NEAR, 1, -1, {0.47f, 0.2f, -0.3f});
    }
    // the state of the place and of its own skin
    float filth = filthAt(f);
    if (filth > 0.3f && every(5)) feel(a, S_DIRT, sat(filth * 1.2f));
    if (std::max(e.mould, age * 0.6f) > 0.3f && every(9)) feel(a, S_MOULD, std::max(e.mould, age * 0.5f));
    if (e.naked() && every(3.2f)) feel(a, S_NAKED, 0.8f);
    if ((e.bleeding() > 0.05f || m.painTotal() > 0.35f) && every(2.4f)) feel(a, S_WOUND_THROB, sat(0.3f + e.bleeding() + m.painTotal() * 0.5f), -1, f, P_GUTS);
    if (dark > 0.55f && every(6)) feel(a, S_DARK, dark);
    if (e.ill > 0.2f && every(7)) feel(a, S_SICK, e.ill);
    if (e.old() && every(25)) feel(a, S_AGED, 0.7f);
    if (m.arousal() < 0.25f && every(9)) feel(a, S_NOTHING, 0.6f);
    if (every(8)) feel(a, actors.size() > 1 ? S_COMPANY : S_ALONE, 0.5f);

    // ---- the slipping sleeve
    if (!e.naked() && !a.held && a.place != AT_BOX) {
        Sleeve& s = e.sleeve;
        float slack = s.loose + 0.6f * s.torn + 0.35f * s.wet + 0.2f * s.wear;
        float shakes = m.phys[TREMOR] + (a.air ? 1.f : 0.f) + 0.6f * m.emo[RAGE];
        if (slack > 0.55f) s.shift = std::max(-46.f, s.shift - dt * shakes * (slack - 0.5f) * 9);
        if (s.shift < -30) strip(a, fx, false);
    }
}

// --------------------------------------------------------------------------------------------------- society
void Stage::society(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    vec3 f = foot(a), head = f + a.upAxis * 0.056f;
    a.busy -= dt, a.think -= dt;
    if (a.order.left > 0) a.order.left -= dt;
    Actor* foe = a.foe >= 0 ? find(a.foe) : nullptr;
    if (a.foe >= 0 && (!foe || foe->e.dead || length(foot(*foe) - f) > 0.09f)) a.foe = -1, foe = nullptr, a.order.left = 0;

    // ---- carrying on with what was decided
    if (a.order.left > 0 && !a.held && !a.air) {
        float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood);
        switch (a.order.act) {
            case Act::Punch: {
                if (!foe || !e.hands()) { a.order.left = 0; break; }
                a.order.target = restToWorld(*foe, {0, 54, 8});
                a.peckT -= dt;
                if (a.peckT <= 0) {
                    a.peckT = rng.range(0.32f, 0.55f) / weak;
                    vec3 d = a.order.target - (f + a.upAxis * body::SHOULDER_Y * 0.001f);
                    if (length(d) < 0.044f) {
                        float s = (0.35f + 0.65f * m.trait[VIGOUR]) * weak;
                        feel(*foe, S_PUNCHED, 0.45f + 0.5f * s, e.id, head, P_FACE);
                        phys.bodies[size_t(foe->body)].impulse(normalize(vec3{d.x, 0.002f, d.z}) * (0.0085f * s), a.order.target);
                        hurt(*foe, {rng.range(-6, 6), 54, 8}, 0.24f + 0.5f * s * rng.f(), fx);
                        for (Limb& l : e.arm) l.sore = sat(l.sore + 0.05f), l.blood = sat(l.blood + (foe->e.bleeding() > 0 || foe->e.bruise > 0.4f ? 0.05f : 0.f));
                        fx.play(rng.chance(0.5f) ? Snd::Slap : Snd::Thud, a.order.target, 0.35f + 0.3f * s, rng.range(1.2f, 1.6f));
                        if (foe->lying && rng.chance(0.3f)) feel(a, S_WON_FIGHT, 0.8f, foe->e.id), a.order.left = 0;
                    } else if (length(d) > 0.06f) a.order.left = 0;
                }
                break;
            }
            case Act::Crawl: {
                if (!a.lying || !e.hands()) { a.order.left = 0; break; }
                // drags itself head first; steers by pulling harder on one side
                vec3 want = a.order.target - b.p, ax = a.upAxis;
                want.y = 0, ax.y = 0;
                if (length(want) < 0.022f) { a.order.left = 0; break; }
                want = normalize(want), ax = normalize(ax);
                float ph = std::fmod(a.a.actT[0] * 0.85f, 1.f), pull = ph > 0.45f ? 1.f : 0.f;
                float turn = cross(ax, want).y, ahead = dot(ax, want), power = weak * float(e.hands()) * 0.5f;
                b.wake();
                b.w.y = approach(b.w.y, clampf(turn * 2.5f + (ahead < -0.3f ? sgn(turn) : 0.f), -1.6f, 1.6f) * pull * power, 14, dt);
                vec3 v = ax * (0.030f * pull * power * std::max(ahead, 0.f));
                b.v.x = approach(b.v.x, v.x, 16, dt), b.v.z = approach(b.v.z, v.z, 16, dt);
                m.phys[FATIGUE] = sat(m.phys[FATIGUE] + dt * 0.004f);
                break;
            }
            case Act::Hug: if (foe) a.order.target = restToWorld(*foe, {0, 48, 0}); else a.order.left = 0; break;
            case Act::Swat: {
                Fly* fly = nullptr;
                for (Fly& k : flies)
                    if (k.state != Fly::Dead && k.state != Fly::Feign && (!fly || len2(k.p - head) < len2(fly->p - head))) fly = &k;
                if (!fly || length(fly->p - head) > 0.075f) { a.order.left = 0; break; }
                a.order.target = fly->p;
                a.peckT -= dt;
                if (a.peckT <= 0) {
                    a.peckT = rng.range(0.35f, 0.7f) / weak;
                    if (length(fly->p - head) < 0.045f && rng.f() < 0.30f * weak + 0.25f * m.emo[RAGE]) {
                        fly->hp -= rng.range(0.2f, 0.5f) * (0.5f + m.trait[VIGOUR]);
                        fly->v = normalize(fly->p - head + rng.dir() * 0.01f) * 0.8f;
                        fx.play(Snd::Slap, fly->p, 0.35f, 1.9f);
                        if (fly->hp <= 0) { fly->state = Fly::Dead, fly->t = 0, fly->prey = -1; feel(a, S_FLY_KILLED, 1); }
                        else if (fly->hp < 0.45f && rng.chance(0.7f)) fly->state = Fly::Feign, fly->t = rng.range(4, 11), fly->prey = -1;
                        else fly->state = Fly::Flee, fly->t = rng.range(0.8f, 2), fly->prey = -1;
                    }
                }
                break;
            }
            default: break;
        }
    }
    if (a.held || a.air || e.dead || m.phys[AWAKE] < 0.2f) return;

    // ---- joy makes them bounce, which can end badly
    if (!a.lying && m.emo[JOY] > 0.6f && a.place != AT_BOX && rng.f() < dt * 1.3f * m.emo[JOY]) b.impulse({0, b.h.y > 0 ? 0.045f * 0.26f : 0.f, 0}, b.p + a.upAxis * 0.004f + rng.dir() * 0.001f);

    if (a.think > 0 || a.order.left > 0.3f) return;
    a.think = rng.range(0.6f, 2.6f) * (1.4f - 0.7f * m.arousal()) * (1 + m.stiff());
    if (a.place == AT_BOX || a.place == AT_PRESS) return;

    float A = m.show(ANGER), R = m.show(RAGE), J = m.show(ENVY), C = m.show(CONTEMPT), De = m.emo[DESPAIR];
    // who is within reach, who is around
    Actor* near = nullptr;
    float nd = 1;
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->held) continue;
        float d = length(foot(*o) - f);
        if (d < nd) nd = d, near = o.get();
    }
    auto command = [&](Act act, vec3 at, float urge, float secs) { a.order = {act, at, urge, secs}; };
    // No legs: the only way to get anywhere is to let itself fall and drag itself along. Getting up again is another matter.
    auto set_out = [&](vec3 goal, float urge, float secs) {
        if (!a.lying) {
            vec3 d = goal - f;
            d.y = 0;
            if (len2(d) > 1e-6f) b.wake(), b.w += cross(vec3{0, 1, 0}, normalize(d)) * 7.5f, b.v += normalize(d) * 0.05f;
        }
        a.order = {Act::Crawl, goal, urge, secs};
    };
    // flies first
    for (Fly& k : flies)
        if (k.state != Fly::Dead && k.state != Fly::Feign && length(k.p - head) < 0.06f && e.hands() && rng.f() < 0.4f + A) { command(Act::Swat, k.p, 1.0f, rng.range(1, 2.5f)); return; }
    for (Fly& k : flies)
        if ((k.state == Fly::Dead || k.state == Fly::Feign) && !k.held && length(k.p - f) < 0.07f && e.hands() && (site == PIT || site == HOME) && rng.f() < 0.05f + 0.35f * std::max(R, 0.7f * A) + 0.12f * m.emo[CRAVING] - 0.15f * m.trait[CLEAN]) {
            // swallowed in a temper; the body will pay for it as long as it lives
            fx.play(Snd::Crunch, k.p, 0.5f, 1.5f);
            k.state = Fly::Dead, k.t = 1e9f;
            e.ill = sat(e.ill + rng.range(0.25f, 0.5f));
            m.phys[IMMUNITY] *= 0.6f;
            feel(a, S_FLY_EATEN, 1);
            a.a.chew = 2.5f;
            return;
        }
    // dementia: its own skin looks like a white crumb
    if (e.demented && e.hands() && rng.f() < 0.05f + 0.10f * m.phys[DEMENTIA]) {
        vec3 r{rng.range(-13, 13), rng.range(20, 40), 8};
        if (!e.naked()) r.y = 44;
        if (e.gouge(r, rng.range(0.8f, 1.5f), true)) { if (a.tile < 0) a.tile = tiles->take(e.id, fx); feel(a, S_ATE_SELF, 0.8f); a.a.chew = 2.2f; fx.play(Snd::Crunch, head, 0.25f, 1.4f); }
        return;
    }
    // a fight or a shove
    if (near && nd < 0.062f && e.hands()) {
        float enemy = 0;
        if (const Relation* r = m.knows(near->e.id)) enemy = -r->like + 0.3f * r->fear * -1;
        float spite = R + 0.8f * A + 0.35f * J + 0.4f * std::max(enemy, 0.f) - 0.5f * m.show(FEAR) - 0.4f * De - 0.5f * m.social;
        if (spite > 0.62f && rng.f() < 1.2f * (spite - 0.35f)) {
            a.foe = near->e.id, a.peckT = 0.12f;
            command(Act::Punch, head, 1.35f, rng.range(1.2f, 3.5f));
            return;
        }
        if (spite > 0.25f && !near->lying && rng.f() < 0.10f + 0.25f * m.trait[IMPULSE] * spite) {
            vec3 d = normalize(foot(*near) - f + vec3{0, 0.002f, 0});
            phys.bodies[size_t(near->body)].impulse(d * (0.0075f * (0.5f + m.trait[VIGOUR])), foot(*near) + vec3{0, 0.05f, 0});
            feel(*near, S_PUSHED, 0.7f, e.id, head);
            fx.play(Snd::Slap, foot(*near), 0.3f, 1.2f);
            a.foe = near->e.id;
            command(Act::PushAway, foot(*near) + vec3{0, 0.05f, 0}, 1.1f, 0.6f);
            return;
        }
        if ((C > 0.25f || near->e.naked()) && rng.f() < 0.12f + 0.3f * C) {
            feel(*near, S_MOCKED, 0.6f, e.id, head);
            a.foe = near->e.id;
            command(Act::Point, foot(*near) + vec3{0, 0.05f, 0}, 0.9f, rng.range(0.8f, 1.8f));
            a.a.utter(Voice::Taunt, 0.45f);
            return;
        }
        // what living together eventually teaches
        if (m.social > 0.22f && near->lying && !a.lying && rng.f() < m.social * 0.5f) {
            Body& nb = phys.bodies[size_t(near->body)];
            vec3 t = foot(*near);
            vec3 look = normalize(vec3{near->g.r2.x, 0, near->g.r2.z} + vec3{0, 0, 0.2f});
            putAt(*near, {nb.p.x, std::max(t.y, f.y), nb.p.z}, std::atan2(look.x, look.z));
            feel(*near, S_HELPED, 1, e.id, head);
            a.foe = near->e.id;
            command(Act::Reach, foot(*near) + vec3{0, 0.04f, 0}, 1.2f, 1.2f);
            a.think = 6;
            return;
        }
        if (m.social > 0.2f && near->e.mind.phys[TEARS] > 0.4f && rng.f() < m.social * 0.7f) {
            feel(*near, S_COMFORTED, 0.8f, e.id, head);
            a.foe = near->e.id;
            command(Act::Hug, foot(*near), 1.0f, rng.range(1.5f, 3.5f));
            return;
        }
    }
    // a grudge is worth crawling for
    if (site != FACTORY && e.hands() && R + 0.7f * A > 0.55f && rng.f() < 0.35f * (a.lying ? 1.f : 0.45f)) {
        Actor* worst = nullptr;
        float w = 0.12f;
        for (auto& o : actors) {
            if (o.get() == &a || o->e.dead || o->held) continue;
            const Relation* r = m.knows(o->e.id);
            float d = length(foot(*o) - f), s = (r ? 0.6f * std::max(-r->like, 0.f) + 0.3f * J - 0.4f * r->fear : 0.15f * m.trait[DOMINANT]) + 0.25f * A - 1.2f * d;
            if (d > 0.055f && d < 0.35f && s > w) w = s, worst = o.get();
        }
        if (worst) { set_out(foot(*worst), 1.0f, rng.range(3, 7)); return; }
    }
    // food in sight
    for (Crumbs& k : crumbs) {
        if (k.ml <= 0.02f) continue;
        float d = length(k.p - f);
        if (d < 0.055f && e.hands()) {
            float bite = std::min(k.ml, 0.35f);
            k.ml -= bite;
            if (k.food == 0) {
                feel(a, k.black ? S_ATE_BLACK : S_ATE_WHITE, 1, -1, k.p);
                a.dripT += 0;
                (k.black ? eatenBlack : eatenWhite)[e.id] += bite;
            } else {                      // people's food: the body cannot cope
                feel(a, S_ATE_JUNK, 1, -1, k.p);
                e.ill = sat(e.ill + 0.10f), e.life = std::max(e.age + 20, e.life - 45), e.healthy -= 60;
                if (rng.chance(0.25f)) e.mould = sat(e.mould + 0.15f);
            }
            a.a.chew = 1.8f;
            command(Act::Eat, k.p, 1.2f, 1.8f);
            return;
        }
        if (d < 0.30f && rng.f() < 0.6f) {
            feel(a, S_CRUMB_SEEN, k.black ? 0.5f : 0.9f, -1, k.p);
            if (a.lying || (e.hands() && d > 0.06f && rng.f() < 0.25f + 0.6f * m.emo[CRAVING])) set_out(k.p, 0.9f, rng.range(4, 9));
            else command(Act::Reach, k.p, 0.8f, rng.range(1, 2.5f));
            return;
        }
    }
    // the wall gets it when nobody else is there
    if (site == PIT && R + 0.6f * A > 0.75f && e.hands() && f.z < -0.555f && rng.f() < 0.6f) {
        vec2 uv;
        vec3 at = head + vec3{rng.range(-0.02f, 0.02f), -0.006f, 0};
        at.z = -0.625f;
        if (fluids.patches[1].at(at, 0.01f, uv)) fluids.stain(1, uv, 0.0075f, 3, {0.02f * R, 0, 0.25f + 0.4f * R, 0.35f}, rng.range(-0.5f, 0.5f));
        fx.play(Snd::Thud, at, 0.4f, 0.8f);
        for (Limb& l : e.arm) l.sore = sat(l.sore + 0.08f), l.dried = sat(l.dried + 0.03f);
        command(Act::Punch, at, 1.3f, 1.4f);
        return;
    }
    // dutiful ones scrub a little themselves and look to the inspector for help
    if (site == PIT && m.belief[B_CLEANING_SHIPS] > 0.55f && e.hands() && rng.f() < 0.25f) {
        vec2 uv;
        if (fluids.patches[0].at(f, 0.03f, uv) && fluids.patches[0].soiled(uv) > 0.08f) {
            vec2 to{sat(uv.x + rng.range(-0.02f, 0.02f)), sat(uv.y + rng.range(-0.02f, 0.02f))};
            fluids.wipe(0, uv, to, 0.012f, 0.35f);
            fx.play(Snd::Wipe, f, 0.15f, 1.6f);
        }
        command(Act::Scratch, f, 0.8f, 1.6f);
        return;
    }
    // lying ones drag themselves about: away from the hand, toward company, out of the muck
    if (a.lying && e.hands() && De < 0.75f && rng.f() < 0.5f) {
        vec3 goal = f + rng.dir() * 0.15f;
        if (m.emo[FEAR] > 0.35f) goal = f + normalize(f - eye) * 0.2f;
        else if (near && m.need[N_COMPANY] > 0.4f) goal = foot(*near);
        goal = vmin(vmax(goal, lo), hi), goal.y = f.y;
        command(Act::Crawl, goal, 0.55f, rng.range(2, 6));
    }
    // panic makes even the standing ones throw themselves away from the hand
    else if (!a.lying && site != FACTORY && e.hands() && m.emo[PANIC] > 0.6f && length(eye - f) < 0.9f && rng.f() < 0.12f) set_out(f + normalize(f - eye) * 0.2f, 0.9f, 4);
}

// ---------------------------------------------------------------------------------------------------- bleeding
void Stage::bleeding(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    bool was = e.dead;
    e.bleed(dt);
    if (e.dead && !was) e.dead = false, kill(a, fx);
    float all = e.bleeding();
    float press = (0.35f + 0.65f * m.phys[HEART]) * smooth(rules::BLOOD_FATAL * 0.7f, 0.75f, e.blood);
    if (all > 0.02f && a.tile < 0) a.tile = tiles->take(e.id, fx);
    const Body& b = phys.bodies[size_t(a.body)];
    vec3 vel = b.v;
    auto run = [&](vec3 rest, vec3 n, float bleed, float width, int key) {
        float q = bleed * press;
        if (q < 0.02f) return;
        vec3 at = restToWorld(a, rest), out = body::dirWorld(a.g, n);
        // arterial: thrown out with every beat, in a thread that breaks up as it falls
        if (q > 0.22f && a.a.pulse > 0.35f) {
            float sp = (0.25f + 0.85f * q) * a.a.pulse;
            vec3 side = rng.dir();
            for (int k = 0; k < 2; k++) {
                int link = -1;
                if (!fluids.drops.empty() && fluids.drops.back().owner == e.id && fluids.drops.back().age < 0.03f) link = int(fluids.drops.size()) - 1;
                fluids.emit(at + side * (width * 0.0002f), vel + normalize(out + vec3{0.12f * noise1(time * 1.7f, uint32_t(e.id + key)), 0.35f, 0.12f * noise1(time * 1.3f, uint32_t(e.id + key + 9))}) * (sp * rng.range(0.85f, 1.1f)), rng.range(0.0005f, 0.0011f), 0, e.id, link);
            }
        }
        // the rest wells up and runs down the skin
        if (a.tile >= 0) {
            vec3 best = rest, bn = n;
            float bd = 1e9f;
            for (int k = 0; k < 6; k++) {
                vec3 r{rng.range(e.lo.x, e.hi.x), rng.range(e.lo.y, e.hi.y), rng.range(e.lo.z, e.hi.z)}, rn;
                int f = rng.below(8);
                if (f < 5) r.z = 8, rn = {0, 0, 1};
                else if (f == 5) r.x = 15, rn = {1, 0, 0};
                else if (f == 6) r.x = -15, rn = {-1, 0, 0};
                else r.z = -8, rn = {0, 0, -1};
                float d = len2(r - rest) - width * width * 0.2f;
                if (e.holds(r * 0.98f) && d < bd) bd = d, best = r, bn = rn;
            }
            if (bd < sq(width + 9)) fluids.onBody(a.tile, best, bn, 1.1f + 1.6f * q, 5, {0.030f * q + 0.006f, 0, 0, 0});
        }
        a.dripT -= dt * q;
        if (a.dripT <= 0) {
            a.dripT = rng.range(0.03f, 0.10f);
            fluids.emit(at + vec3{0, -0.001f, 0}, vel * 0.8f + out * 0.05f, rng.range(0.0009f, 0.0016f), 0, e.id);
        }
    };
    vec3 c = e.centre();
    for (size_t i = 0; i < 4; i++) {
        const Wound& w = e.wound[i];
        if (w.on() && w.bleed > 0.02f) run(c + w.n * (w.d - dot(w.n, c)), w.n, w.bleed, 12, int(i));
    }
    for (size_t i = 0; i < 6; i++) {
        const Nick& n = e.nick[i];
        if (n.r > 0 && n.bleed > 0.02f) run(n.c, normalize(n.c - vec3{0, n.c.y, 0} + vec3{0, 0.01f, 0}), n.bleed * 0.6f, n.r, 10 + int(i));
    }
    for (int s = 0; s < 2; s++) {
        Limb& l = e.arm[size_t(s)];
        if (l.cut < 0.999f && l.bleed > 0.02f) {
            vec3 at = l.cut < 0.05f ? a.arms[s].s : lerp(a.arms[s].s, a.arms[s].w, l.cut), out = normalize(a.arms[s].w - a.arms[s].s);
            float q = l.bleed * press;
            if (a.a.pulse > 0.4f && rng.f() < q) fluids.emit(at, vel + out * (0.2f + 0.6f * q) + rng.dir() * 0.06f, rng.range(0.0005f, 0.0010f), 0, e.id);
            l.blood = sat(l.blood + dt * 0.3f * q);
        }
        if (l.blood > 0) { float t = std::min(l.blood, dt * 0.02f); l.blood -= t, l.dried = sat(l.dried + 0.8f * t); }
    }
    // tears
    float cry = e.dead ? 0 : m.phys[TEARS];
    if (cry > 0.25f) {
        if (a.tile < 0) a.tile = tiles->take(e.id, fx);
        a.tearT -= dt * (cry - 0.2f);
        if (a.tearT <= 0 && a.tile >= 0) {
            a.tearT = rng.range(0.015f, 0.05f);
            float s = rng.chance(0.5f) ? 1.f : -1.f;
            fluids.onBody(a.tile, {s * (e.look.spacing + rng.range(-0.8f, 1.6f)), 55.0f + e.look.faceY, 8}, {0, 0, 1}, 0.75f, 5, {0, 0.05f * cry, 0, 0});
            if (cry > 0.7f && rng.chance(0.06f)) fluids.emit(restToWorld(a, {s * 7, 54, 9.5f}), vel + body::dirWorld(a.g, {0, 0, 0.12f}), 0.0007f, 1, e.id);
        }
        e.sleeve.wet = sat(e.sleeve.wet + dt * 0.006f * cry);
    }
    // blood smeared wherever it sits
    if (all > 0.08f && !a.air && !a.held && rng.f() < dt * 2.5f) {
        vec2 uv;
        vec3 at = foot(a);
        for (size_t k = 0; k < fluids.patches.size(); k++)
            if (fluids.patches[k].at(at, 0.012f, uv)) fluids.stain(int(k), uv, 0.010f + 0.010f * rng.f(), 5, {0.05f * sat(all), 0, 0, 0});
    }
}

// ------------------------------------------------------------------------------------------------------- flies
void Stage::flyTick(Fly& f, float dt, const Hand& hand, Fx& fx) {
    f.t -= dt;
    vec3 g{0, -9.81f, 0};
    if (f.held) return;
    if (f.state == Fly::Dead || f.state == Fly::Feign) {
        f.v += g * dt, f.v *= std::exp(-1.5f * dt), f.p += f.v * dt;
        float floorY = site == PIT ? -0.004f : site == HOME ? 0.f : 0.f;
        if (f.p.y < floorY + 0.0022f) f.p.y = floorY + 0.0022f, f.v = f.v * 0.2f;
        f.p = vmin(vmax(f.p, lo), hi);
        f.q = slerp(f.q, axisAngle(normalize(vec3{0, 0, 1}), PI * 0.96f), 1 - std::exp(-9 * dt));
        f.wing = 0;
        if (f.state == Fly::Feign) {
            // legs twitch once in a while; when nobody cares any more, off it goes
            bool watched = false;
            for (auto& a : actors) watched |= a->order.left > 0 && a->order.act == Act::Swat && length(foot(*a) - f.p) < 0.08f;
            if (f.t <= 0 && !watched) f.state = Fly::Flee, f.t = 1.5f, f.hp = std::max(f.hp, 0.5f), f.v = {0, 0.4f, 0};
        } else if (f.t < -45) f.t = 1e9f;
        return;
    }
    if (hand.there && length(hand.p - f.p) < 0.05f && length(hand.v) > 0.25f && f.state != Fly::Flee) f.state = Fly::Flee, f.t = rng.range(1, 2.5f), f.prey = -1;
    if (f.state == Fly::Roam || f.state == Fly::Flee) {
        f.wing = 1;
        if (length(f.goal - f.p) < 0.03f || rng.f() < dt * 0.8f) f.goal = {rng.range(lo.x, hi.x), rng.range(0.03f, std::min(hi.y, 0.35f)), rng.range(lo.z, hi.z)};
        if (f.prey >= 0) {
            Actor* a = find(f.prey);
            if (!a || a->held) f.prey = -1;
            else f.goal = restToWorld(*a, f.perch);
        }
        vec3 want = normalize(f.goal - f.p) * (f.state == Fly::Flee ? 1.1f : 0.55f);
        want += vec3{noise1(time * 5, uint32_t(uintptr_t(&f) >> 4)), noise1(time * 6, uint32_t(uintptr_t(&f) >> 4) + 1), noise1(time * 5, uint32_t(uintptr_t(&f) >> 4) + 2)} * 0.45f;
        f.v = approach(f.v, want, 7, dt);
        f.p += f.v * dt;
        f.p = vmin(vmax(f.p, lo), hi);
        if (len2(f.v) > 1e-4f) f.q = slerp(f.q, fromTo({0, 0, 1}, normalize(vec3{f.v.x, f.v.y * 0.4f, f.v.z})), 1 - std::exp(-12 * dt));
        if (f.state == Fly::Flee) { if (f.t <= 0) f.state = Fly::Roam, f.t = rng.range(0.5f, 2.5f); return; }
        if (f.prey >= 0 && length(f.goal - f.p) < 0.006f) f.state = Fly::Peck, f.t = rng.range(3, 10), f.wing = 0;
        if (f.t <= 0 && f.prey < 0 && !actors.empty()) {
            // open wounds and the helpless draw them
            float best = 0;
            for (auto& a : actors) {
                if (a->held || a->place == AT_BOX) continue;
                float s = rng.f() + 2.2f * sat(a->e.bleeding() * 3) + (a->lying ? 0.6f : 0.f) + 0.8f * a->e.rot + (a->e.dead ? 0.8f : 0.f) + 0.5f * a->e.damage() * 4 - 1.2f * length(foot(*a) - f.p);
                if (s > best) best = s, f.prey = a->e.id;
            }
            if (Actor* a = f.prey >= 0 ? find(f.prey) : nullptr) {
                f.perch = {rng.range(-13, 13), rng.range(44, 68), 8.6f};
                float worst = 0.05f;
                for (const Nick& n : a->e.nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.5f && n.bleed + 0.1f > worst) worst = n.bleed + 0.1f, f.perch = n.c * 1.03f;
                for (const Wound& w : a->e.wound) if (w.on() && w.healed < 0.5f && rng.chance(0.6f)) f.perch = a->e.centre() + w.n * (w.d - dot(w.n, a->e.centre()) + 0.5f);
                if (rng.chance(0.3f)) f.perch = {rng.range(-13, 13), 70.8f, rng.range(-6, 6)};
            }
            f.t = 3;
        }
        return;
    }
    if (f.state == Fly::Peck) {
        Actor* a = f.prey >= 0 ? find(f.prey) : nullptr;
        if (!a || a->held || f.t <= 0) { f.state = Fly::Roam, f.t = rng.range(1, 4), f.prey = -1; return; }
        f.p = restToWorld(*a, f.perch);
        f.v = {};
        vec3 n = f.perch.y > 70 ? vec3{0, 1, 0} : std::fabs(f.perch.x) > 14 ? vec3{sgn(f.perch.x), 0, 0} : vec3{0, 0, 1};
        vec3 up = body::dirWorld(a->g, n);
        f.q = slerp(f.q, fromTo({0, 1, 0}, up), 1 - std::exp(-10 * dt));
        f.wing = 0;
        if (rng.f() < dt * 1.1f) {
            if (!a->e.dead) feel(*a, S_FLY_PECK, 0.5f + 0.4f * rng.f(), -1, f.p, P_FACE);
            if (rng.f() < 0.45f) {
                // it eats what it finds: skin, then what lies beneath
                vec3 r = f.perch;
                r.y = std::min(r.y, 70.f), r.z = clampf(r.z, -8, 8), r.x = clampf(r.x, -15, 15);
                if (a->e.gouge(r, rng.range(0.55f, 0.95f), true)) { if (a->tile < 0) a->tile = tiles->take(a->e.id, fx); refit(*a); }
                fx.play(Snd::Squish, f.p, 0.14f, 1.9f);
            }
            if (a->order.left <= 0 && a->e.hands() && !a->e.dead && rng.f() < 0.55f + a->e.mind.emo[ANGER]) a->order = {Act::Swat, f.p, 1.15f, rng.range(1, 2.4f)}, a->peckT = 0.15f;
        }
    }
}

// --------------------------------------------------------------------------------------------------- one step
void Stage::tick(float dt, const Hand& hand, Fx& fx, const std::function<float(int)>& level) {
    time += dt;
    for (size_t i = 0; i < later_.size();) {
        later_[i].t -= dt;
        if (later_[i].t <= 0) {
            if (Actor* a = find(later_[i].to); a && !a->e.dead) a->e.mind.feel(later_[i].ev), a->a.jolt(a->e, later_[i].ev);
            later_[i] = later_.back(), later_.pop_back();
        } else i++;
    }
    float up = 0;
    for (auto& a : actors) up += a->speaking > 0 && !a->hidden;
    voicesUp_ = approach(voicesUp_, up, 5, dt);
    for (float& t : lately_) t = std::max(0.f, t - dt);
    for (size_t i = 0; i < answers_.size();) {
        answers_[i].t -= dt;
        if (answers_[i].t <= 0) {
            Answer k = answers_[i];
            answers_[i] = answers_.back(), answers_.pop_back();
            if (Actor* a = find(k.who); a && !a->e.dead && a->speaking <= 0 && a->e.mind.phys[AWAKE] > 0.3f && !a->held) say(*a, k.topic, k.force, fx, k.to);
        } else i++;
    }
    // ---- the conveyor starts and stops gently
    if (belt >= 0 && site == FACTORY) phys.statics[size_t(belt)].surfaceVel = vec3{0.8f, 0, 0.6f} * beltSpeed;

    phys.advance(dt);
    for (auto& a : actors) transform(*a);
    impacts(fx);

    targets_.clear();
    for (auto& a : actors) targets_.push_back({a->e.id, a->tile, boxOf(*a), a->e.lo});
    fluids.advance(dt, targets_);
    int drip = 0;
    for (const Fluids::Landing& l : fluids.landed) {
        if (l.kind < 2 && l.r > 0.0009f && drip++ < 2) fx.play(Snd::Drip, l.p, 0.10f + 90 * l.r, rng.range(0.85f, 1.3f));
        if (l.target >= 0 && l.kind == 0)
            if (Actor* a = find(l.target)) {
                if (a->tile < 0) a->tile = tiles->take(a->e.id, fx);
                if (rng.f() < 0.12f) feel(*a, S_BLOOD_ON_ME, 0.6f, -1, l.p);
            }
    }

    for (size_t i = 0; i < actors.size(); i++) {
        Actor& a = *actors[i];
        Eraser& e = a.e;
        Body& b = phys.bodies[size_t(a.body)];
        bool sup = phys.supported(a.body) || b.asleep;
        a.airT = sup || a.held ? 0 : a.airT + dt;
        a.air = a.airT > 0.07f;
        bool wasLying = a.lying;
        a.lying = !a.held && !a.air && a.upAxis.y < 0.55f;
        if (a.lying && !wasLying && !e.dead) feel(a, S_TOPPLED, a.place == AT_HOME ? 0.5f : 0.9f);
        a.thrown = std::max(0.f, a.thrown - dt);
        if (!e.dead) perceive(a, dt, hand, fx);
        Context c = e.context(a.place);
        c.dt = dt, c.held = a.held, c.lying = a.lying, c.watched = hand.there || a.held, c.day = day;
        c.dirt = filthAt(foot(a)), c.dark = dark, c.company = float(actors.size() - 1);
        c.handDistance = a.held ? 0 : hand.there ? length(hand.p - (foot(a) + a.upAxis * 0.045f)) : 10, c.handPos = hand.p;
        if (!e.dead) e.mind.tick(c);
        society(a, dt, fx);
        bleeding(a, dt, fx);
        if (a.held) {
            float res = e.mind.resistance();
            if (res > 0.1f) {
                float w = 9 + 7 * res;
                b.w += vec3{noise1(time * w, uint32_t(e.id)), noise1(time * w, uint32_t(e.id) + 5), noise1(time * w, uint32_t(e.id) + 6)} * (70 * res * dt);
                b.v += vec3{noise1(time * w * 0.7f, uint32_t(e.id) + 7), noise1(time * w * 0.7f, uint32_t(e.id) + 8), 0} * (3.2f * res * dt);
                fx.haptic(0.10f + 0.25f * res * std::fabs(noise1(time * 14, 3)), 0);
            }
        }
        // ---- picture
        e.toGpu(a.g);
        Anim::In in;
        in.dt = dt, in.eye = eye, in.held = a.held, in.lying = a.lying, in.airborne = a.air && !a.held, in.boxed = a.place == AT_BOX;
        in.hand = hand.there ? hand.p : eye;
        float hd = c.handDistance;
        in.handNear = a.held ? 1.f : hand.there ? sat(1.25f - hd / 0.16f) : 0;
        in.vel = b.v;
        in.stretch = a.stretch, in.neckY = a.neckY, in.neck = a.neck;
        in.sleeveTug = a.tug;
        in.order = a.order, in.talking = a.speaking > 0, in.place = a.place;
        // attention: the focus of the mind decides where the eyes go
        const Traffic::Episode& fo = e.mind.traffic.focus();
        in.look = eye, in.lookPull = 0.35f;
        if (fo.ev.type != S_NONE && len2(fo.ev.where) > 0) in.look = fo.ev.where, in.lookPull = 0.75f;
        if (hand.there && hd < 0.25f) in.look = a.held ? eye : hand.p, in.lookPull = 0.85f;
        if (a.foe >= 0) if (Actor* o = find(a.foe)) in.look = restToWorld(*o, {0, 56, 8}), in.lookPull = 0.8f;
        if (e.mind.need[N_SHIPPING] > 0.5f && in.lookPull < 0.5f && e.mind.emo[HOPE] > 0.3f) in.look = foot(a) + exitDir * 0.5f, in.lookPull = 0.45f;
        if (a.order.left > 0 && a.order.act != Act::Punch) in.look = a.order.target, in.lookPull = std::max(in.lookPull, 0.6f);
        a.a.voiceLevel = level ? level(e.id) : 0;
        a.a.update(e, a.g, in);
        if (a.squash > 0) a.a.pose0.x = -0.93f * a.squash, a.a.pose0.y *= 1 - a.squash, a.a.pose0.z *= 1 - a.squash;
        a.a.finish(e, a.g, a.arms);
        if (a.a.say != Voice::None && !e.dead) {
            // a sentence is only broken off by something that hurts
            float f = a.a.sayForce;
            bool words = a.a.about != Topic::Count && rng.f() < a.a.words;
            if ((a.speaking <= 0.05f || f > 0.55f) && mayTalk(a, words ? a.a.about : Topic::Count, f)) {
                if (words) say(a, a.a.about, f, fx);
                else cry(a, a.a.say, f, fx);
                if (a.a.say == Voice::Scream && f > 0.6f) tell(S_SCREAM, foot(a), 0.6f, 0.5f * f, e.id, e.id);
            }
        }
        a.speaking = std::max(0.f, a.speaking - dt);
        a.a.say = Voice::None, a.a.sayForce = 0;
        a.tug = std::max(0.f, a.tug - dt * 3);
    }
    for (Bit& b : bits) b.wet = std::max(0.f, b.wet - dt * 0.02f);
    for (Fly& f : flies) flyTick(f, dt, hand, fx);
    std::erase_if(flies, [](const Fly& f) { return f.t > 1e8f; });
    std::erase_if(crumbs, [](const Crumbs& c) { return c.ml <= 0.02f; });
    // flies come where things are filthy
    nextFly_ -= dt;
    if (nextFly_ <= 0) {
        nextFly_ = rng.range(5, 16);
        float filth = age;
        for (const Patch& p : fluids.patches) filth += 0.8f * p.bloody() + 0.3f * p.dirty();
        for (auto& a : actors) filth += a->e.dead ? 0.1f : 0.02f * a->e.rot;
        int cap = site == PIT ? 2 + int(7 * sat(filth)) : site == FACTORY ? int(5.5f * sat(filth - 0.12f)) : int(4 * sat(filth - 0.3f));
        if (int(flies.size()) < cap) {
            Fly f;
            f.p = {rng.chance(0.5f) ? lo.x : hi.x, 0.25f, rng.range(lo.z, 0)};
            f.t = rng.range(0.5f, 3), f.size = rng.range(0.85f, 1.15f), f.hp = rng.range(0.7f, 1.1f);
            f.goal = {0, 0.1f, -0.2f};
            flies.push_back(f);
        }
    }
}

Stage::Pick Stage::pick(vec3 o, vec3 d, float slack) const {
    Pick best;
    auto test = [&](const phys::Box& b0, int kind, int id, float bias) {
        phys::Box b = b0;
        b.h += vec3{slack, slack, slack};
        float t = phys::rayBox(o, d, b);
        if (t >= 0 && t + bias < best.t) best = {kind, id, t + bias, o + d * t};
    };
    for (auto& a : actors) test(boxOf(*a), 1, a->e.id, 0);
    for (const Bit& b : bits)
        if (b.body >= 0) test({phys.bodies[size_t(b.body)].p, toMat(phys.bodies[size_t(b.body)].q), vmax(phys.bodies[size_t(b.body)].h, vec3{0.004f, 0.004f, 0.004f})}, 2, b.id, 0.004f);
    for (const Loose& l : loose)
        if (l.body >= 0) test({phys.bodies[size_t(l.body)].p, toMat(phys.bodies[size_t(l.body)].q), phys.bodies[size_t(l.body)].h}, 3, l.id, 0.002f);
    return best;
}

void Stage::night(float white, float black) {
    float filth = age;
    for (const Patch& p : fluids.patches) filth += 0.5f * p.bloody() + 0.3f * p.dirty();
    filth = sat(filth);
    day++;
    for (auto& a : actors) {
        float w = white, b = black;
        if (auto it = eatenWhite.find(a->e.id); it != eatenWhite.end()) w += it->second;
        if (auto it = eatenBlack.find(a->e.id); it != eatenBlack.end()) b += it->second;
        a->e.night(a->place, filth, w, b, int(actors.size()) - 1);
        a->order = {}, a->foe = -1;
        refit(*a);
    }
    eatenWhite.clear(), eatenBlack.clear();
    for (Bit& b : bits) b.days += 1, b.s.rot = sat(b.s.rot + 0.09f), b.wet = 0;
    fluids.night(site == PIT ? 0.0f : 0.01f);
    flies.clear();
}

// ------------------------------------------------------------------------------------------------- drawing
void Stage::draw(SceneView& v) {
    vec3 down{0, -1, 0};
    auto boxGpu = [](const phys::Box& b) {
        BoxGpu g;
        g.c = b.c, g.ax = b.r.c[0], g.ay = b.r.c[1], g.az = b.r.c[2], g.hx = b.h.x, g.hy = b.h.y, g.hz = b.h.z;
        return g;
    };
    for (auto& up : actors) {
        Actor& a = *up;
        if (a.hidden) continue;
        EraserDraw d;
        d.inHand = a.held;
        d.g = a.g, d.face = a.a.face, d.showFace = true, d.showSleeve = !a.e.naked(), d.filmTile = a.tile;
        phys::Box b = boxOf(a);
        if (a.squash > 0) b.c -= b.r.c[1] * (b.h.y * a.squash), b.h.y *= 1 - 0.93f * a.squash;
        d.box = boxGpu(b);
        int idx = int(v.erasers.size());
        v.erasers.push_back(d);
        for (int s = 0; s < 2; s++) if (a.e.arm[size_t(s)].cut > 0.02f) v.arms.push_back({a.arms[s], idx});
        if (a.tile >= 0) v.tileFlow.push_back({a.tile, body::dirLocal(a.g, down), a.g.seed});
    }
    for (Bit& b : bits) {
        const Body& k = phys.bodies[size_t(b.body)];
        mat3 r = toMat(k.q);
        if (b.s.kind == 0) {
            EraserDraw d;
            severedToGpu(b.s, d.g);
            vec3 t = k.p - r * ((b.s.lo + b.s.hi) * 0.0005f);
            d.g.r0 = r.c[0], d.g.r1 = r.c[1], d.g.r2 = r.c[2], d.g.tx = t.x, d.g.ty = t.y, d.g.tz = t.z;
            d.showFace = false, d.showSleeve = b.s.pattern >= 0, d.filmTile = b.tile;
            d.box = boxGpu({k.p, r, k.h});
            v.erasers.push_back(d);
            if (b.tile >= 0 && b.wet > 0.3f) v.tileFlow.push_back({b.tile, {dot(r.c[0], down), dot(r.c[1], down), dot(r.c[2], down)}, d.g.seed});
        } else {
            ArmGpu a;
            vec3 up = r.c[1];
            float L = (body::UPPER + body::FORE) * b.s.armLen * 0.001f;
            vec3 base = k.p - up * k.h.y;
            a.from = std::max(b.s.from, 0.002f), a.cut = 1, a.side = float(b.s.side), a.len = b.s.armLen;
            a.s = base - up * (L * a.from), a.w = a.s + up * L, a.e = lerp(a.s, a.w, 0.5f) + r.c[0] * 0.0025f;
            a.hx = r.c[0], a.hy = normalize(up + r.c[2] * -0.15f), a.hz = cross(a.hx, a.hy);
            for (int i = 0; i < 5; i++) a.curl[i] = 0.35f + 0.08f * float(i % 3);
            a.fresh = b.wet, a.tint = {b.s.tint * (1 - 0.25f * b.s.rot), b.s.grey}, a.mark = {b.s.dirt, 0.25f * b.wet, 0.4f, 0}, a.rot = b.s.rot, a.seed = b.s.seedF;
            v.arms.push_back({a, -1});
        }
    }
    for (Loose& l : loose) {
        const Body& k = phys.bodies[size_t(l.body)];
        mat3 r = toMat(k.q);
        EraserDraw d;
        for (auto& c : d.g.cut) c = {0, 1, 0, 1000};
        d.g.tint = {1, 1, 1, 0};
        d.g.flags = 8, d.g.seed = seedFloat(l.seed);
        d.g.sleeve = {0, l.s.loose, std::min(l.s.crumple + 0.25f, 1.f), float(l.s.pattern)}, d.g.sleeveB = {l.s.wear, l.s.dirt, l.s.wet, l.s.torn};
        vec3 t = k.p - r.c[1] * 0.0215f;
        d.g.r0 = r.c[0], d.g.r1 = r.c[1], d.g.r2 = r.c[2], d.g.tx = t.x, d.g.ty = t.y, d.g.tz = t.z;
        d.showBody = d.showFace = false, d.showSleeve = true;
        d.box = boxGpu({k.p, r, k.h});
        v.erasers.push_back(d);
    }
    fluids.threads(v.strands);
    for (const Splat& s : fluids.splats) v.splats.push_back(s);
}
