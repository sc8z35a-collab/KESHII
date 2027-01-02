#include "sim/nature.h"
#include "game/place.h"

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

// The face of the mounting board: paper drinks what runs down it.
static Patch targetPatch(vec3 at, float yaw) {
    const quat q = axisAngle({0, 1, 0}, yaw), l = q * axisAngle({1, 0, 0}, -6 * PI / 180);
    Patch p;
    p.u = rotate(q, {1, 0, 0}), p.v = rotate(l, {0, 1, 0}), p.n = rotate(l, {0, 0, 1}), p.o = at + vec3{0, 0.0045f, 0} - p.u * 0.053f, p.w = 0.106f, p.h = 0.120f;
    return p;
}
void Stage::build(int s) {
    using namespace phys;
    site = s, fluids.origin = ORIGIN[s];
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
        st.c = {0.4922f, 0.055f, -0.0019f}, st.r = {{{0.6947f, 0, 0.7193f}, {-0.4228f, 0.8090f, 0.4083f}, {-0.5819f, -0.5878f, 0.5620f}}}, st.h = {0.1225f, 0.003f, 0.075f}, st.open = true;
        phys.statics.push_back(st);
        addStatic({0.6575f, 0.047f, 0.148f}, {0.050f, 0.047f, 0.050f}, M_CARD, ST_WALL);
        addStatic({0.86f, 0.018f, 0.10f}, {0.15f, 0.018f, 0.10f}, M_CARD, ST_FLOOR, -0.37f);
        for (vec3 c : {vec3{0.62f, 0.045f, -0.40f}, vec3{0.83f, 0.045f, -0.43f}, vec3{0.72f, 0.132f, -0.42f}, vec3{0.60f, 0.045f, -0.55f}}) addStatic(c, {0.095f, 0.0425f, 0.045f}, M_CARD, ST_WALL, -0.14f);
        addStatic({1.195f, 0.024f, -0.38f}, {0.50f, 0.024f, 0.13f}, M_METAL, ST_FLOOR, 0.5932f);
        exitDir = {1, 0.1f, -0.2f};
        serverBuild();
        fluids.patches = {patch({-0.90f, 0, -0.17f}, {1, 0, 0}, 1.62f, {0, 0, 1}, 0.555f, {0, 1, 0}), patch({-0.075f, 0.036f, -0.075f}, {1, 0, 0}, 0.15f, {0, 0, 1}, 0.15f, {0, 1, 0}),
                          patch({-0.25f, 0.006f, -0.515f}, {1, 0, 0}, 0.60f, {0, 0, 1}, 0.34f, {0, 1, 0}), patch({-0.28f, 0.40f, -0.52f}, {1, 0, 0}, 0.66f, {0, -1, 0}, 0.40f, {0, 0, 1})};
        fluids.patches.push_back(targetPatch({0.435f, 0, -0.300f}, -0.514f));
    } else if (s == PIT) {
        lo = {-1.55f, -0.02f, -0.60f}, hi = {1.55f, 0.42f, 0.89f};          // tools/world/cellar.py: the ground inside the walls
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
        addStatic({1.03f, -0.02f, 0.15f}, {0.59f, 0.02f, 0.79f}, M_CONCRETE, ST_FLOOR), addStatic({-1.01f, -0.02f, 0.15f}, {0.61f, 0.02f, 0.79f}, M_CONCRETE, ST_FLOOR), addStatic({0.02f, -0.02f, 0.56f}, {0.42f, 0.02f, 0.38f}, M_CONCRETE, ST_FLOOR);
        addStatic({-0.455f, 0.018f, -0.235f}, {0.095f, 0.018f, 0.085f}, M_METAL, ST_FLOOR), addStatic({-0.455f, 0.041f, -0.235f}, {0.075f, 0.005f, 0.065f}, M_METAL, ST_PRESS);
        for (int k = -1; k <= 1; k += 2) {
            Static c;
            c.c = {-0.455f + 0.083f * float(k), 0.205f, -0.305f}, c.h = {0.0115f, 0.17f, 0}, c.disc = true, c.id = ST_WALL;
            phys.statics.push_back(c);
        }
        addStatic({0.470f, 0.004f, -0.300f}, {0.080f, 0.004f, 0.070f}, M_METAL, ST_LIFT);
        for (int k = 0; k < 4; k++) addStatic({0.470f + (k & 1 ? 0.072f : -0.072f), 0.215f, -0.300f + (k & 2 ? 0.062f : -0.062f)}, {0.005f, 0.22f, 0.005f}, M_METAL, ST_WALL);
        // the walls of the basin: high at the back and at the sides, a kerb in front
        addStatic({0, 0.19f, -0.665f}, {1.68f, 0.21f, 0.04f}, M_CONCRETE, ST_WALL), addStatic({0, 0.02f, 0.955f}, {1.68f, 0.05f, 0.035f}, M_CONCRETE, ST_WALL);
        for (int k = -1; k <= 1; k += 2) addStatic({1.64f * float(k), 0.19f, 0.1475f}, {0.04f, 0.21f, 0.7725f}, M_CONCRETE, ST_WALL);
        exitDir = {0.8f, 0.4f, -0.3f};
        fluids.patches = {patch({-1.60f, 0, -0.625f}, {1, 0, 0}, 3.20f, {0, 0, 1}, 1.545f, {0, 1, 0}), patch({-1.60f, 0.40f, -0.625f}, {1, 0, 0}, 3.20f, {0, -1, 0}, 0.40f, {0, 0, 1})};
    }
    for (Static& g : scenery(s)) phys.statics.push_back(g);
    podStatics();
    // keep the stains when a layout is rebuilt
    for (size_t i = 0; i < fluids.patches.size() && i < old.size(); i++) {
        memcpy(fluids.patches[i].wet, old[i].wet, sizeof old[i].wet), memcpy(fluids.patches[i].dried, old[i].dried, sizeof old[i].dried), memcpy(fluids.patches[i].grime, old[i].grime, sizeof old[i].grime);
    }
}

void Stage::buildHome(int level, bool twin) {
    using namespace phys;
    site = HOME, cage.level = level, fluids.origin = {};
    second = twin ? annexPlan(level) : TankPlan{};
    phys.statics.clear();
    lo = {-0.70f, -0.125f, -0.40f}, hi = {0.70f, 0.6f, 0.44f};
    for (int n = 0; n < 1 + int(twin); n++) {
        const size_t from = phys.statics.size();
        const TankPlan& tp = plan(n);
        const float o = tp.x0, w = tp.w / 2, d = tp.d / 2, H = tp.h(), t = TankPlan::SLAB / 2, HD = TankPlan::HOLE_D, HW = TankPlan::HOLE_W;
        addStatic({o, -0.0025f, 0}, {w + 0.003f, 0.0025f, d + 0.003f}, M_PLASTIC, ST_FLOOR);
        addStatic({o - w - 0.0015f, H / 2, 0}, {0.0015f, H / 2, d}, M_PLASTIC, ST_GLASS), addStatic({o + w + 0.0015f, H / 2, 0}, {0.0015f, H / 2, d}, M_PLASTIC, ST_GLASS);
        addStatic({o, H / 2, -d - 0.0015f}, {w, H / 2, 0.0015f}, M_PLASTIC, ST_GLASS);
        for (int k = 1; k < tp.floors; k++) {
            float y = tp.level(k) - t, z = -d + HD, x = o - w;
            addStatic({o, y, (z + d) / 2}, {w, t, (d - z) / 2}, M_PLASTIC, ST_STOREY);
            auto back = [&](float a, float b) { if (b - a > 0.002f) addStatic({(a + b) / 2, y, -d + HD / 2}, {(b - a) / 2, t, HD / 2}, M_PLASTIC, ST_STOREY); };
            for (const struct Ladder& l : tp.ladders) if (l.from == k - 1) back(x, l.x - HW / 2), x = l.x + HW / 2;
            back(x, o + w);
        }
        for (const struct Ladder& l : tp.ladders) addStatic({l.x, tp.level(l.from) + TankPlan::PITCH / 2, -d + 0.002f}, {TankPlan::LADDER_W / 2, TankPlan::PITCH / 2, 0.002f}, M_PLASTIC, ST_GLASS);
        if (tp.rooms) for (float k : {-1.f, 1.f}) addStatic({k * (w - TankPlan::ROOM), tp.level(tp.floors - 1) + TankPlan::PITCH / 2, -TankPlan::GAP / 2}, {0.0012f, TankPlan::PITCH / 2, d - TankPlan::GAP / 2}, M_PLASTIC, ST_GLASS);
        doorStatic_[n] = int(phys.statics.size()), addStatic({o, H / 2, d + 0.0015f}, {w, H / 2, 0.0015f}, M_PLASTIC, ST_GLASS);
        roofStatic_[n] = int(phys.statics.size()), addStatic({o, H + 0.0015f, 0}, {w + 0.003f, 0.0015f, d + 0.003f}, M_PLASTIC, ST_GLASS);
        for (size_t i = from; i < phys.statics.size(); i++) phys.statics[i].anchor = uint8_t(n + 1);
        if (!n) {                                          // the big one stands on elastic feet: it can be shoved, and everything in it goes along or falls
            const vec3 mid{0, H / 2, 0};
            for (size_t i = from; i < phys.statics.size(); i++) {
                Static& g = phys.statics[i];
                g.rides = 0, g.c1 = g.c, g.c0 = g.c - mid, g.r0 = g.r;
                const vec3 q = g.c0;
                if (std::fabs(q.x) > w) g.out = {sgn(q.x), 0, 0};
                else if (std::fabs(q.z) > d) g.out = {0, 0, sgn(q.z)};
                else if (std::fabs(q.y) > H / 2) g.out = {0, sgn(q.y), 0};
            }
            shellN_ = int(phys.statics.size());
        }
        fluids.stand[n + 1] = {n ? o : 0.f, 0, 0};
    }
    for (Static& g : phys.statics) g.open = true;
    addStatic({0, -0.145f, 0}, {0.75f, 0.02f, 0.46f}, M_WOOD, ST_DESK), phys.statics.back().ground = true;
    for (Static& g : scenery(HOME)) phys.statics.push_back(g);
    if (houseBody_ < 0 || houseBody_ >= int(phys.bodies.size()) || phys.bodies[size_t(houseBody_)].user != HOUSE_ID) houseBody_ = phys.add(houseShell());
    else { Body k = houseShell(); k.p += shakeP, phys.bodies[size_t(houseBody_)] = k; }
    for (Static& g : phys.statics) if (g.rides >= 0) g.rides = houseBody_;
    podStatics();
    exitDir = {0, 0.2f, 1};
    // what stains: the four floors there can be, the desk in front, the two floors of the small house
    std::vector<Patch> old = std::move(fluids.patches);
    fluids.patches.clear();
    for (int k = 0; k < 4; k++) fluids.patches.push_back(patch({-0.29f, k < plan().floors ? plan().level(k) : -50.f, -0.09f}, {1, 0, 0}, 0.58f, {0, 0, 1}, 0.18f, {0, 1, 0}));
    fluids.patches.push_back(patch({-0.75f, -0.125f, -0.46f}, {1, 0, 0}, 1.50f, {0, 0, 1}, 0.93f, {0, 1, 0}));
    for (int k = 0; k < 2; k++) fluids.patches.push_back(patch({(twin ? second.x0 : -0.4f) - 0.155f, twin ? second.level(k) : -50.f, -0.09f}, {1, 0, 0}, 0.31f, {0, 0, 1}, 0.18f, {0, 1, 0}));
    for (size_t k = 0; k < fluids.patches.size(); k++) fluids.patches[k].anchor = k < 4 ? 1 : k > 4 ? 2 : 0;
    fluids.patches.push_back(targetPatch({0.015f, -0.125f, 0.136f}, -0.05f));
    if (old.size() == fluids.patches.size())
        for (size_t i = 0; i < old.size(); i++) memcpy(fluids.patches[i].wet, old[i].wet, sizeof old[i].wet), memcpy(fluids.patches[i].dried, old[i].dried, sizeof old[i].dried), memcpy(fluids.patches[i].grime, old[i].grime, sizeof old[i].grime);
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
static Body bitBody(const Severed& s, int id);
static Body sleeveBody(int id);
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
    a.held = false, a.slot = -1, a.order = {}, a.foe = -1, a.think = a.e.mind.why.pause(0.2f, 2);
    a.gait = Gait{}, a.struckBy = -1, a.struckT = a.goT = 0, a.pinned = false;
    a.a.start(a.e);
    a.a.lastV = vel;
    actors.push_back(std::move(up));
    transform(a);
    for (Bit& p : a.packBits) { Body k = bitBody(p.s, p.id); k.p = restToWorld(a, {0, 36, -10.5f}), k.q = b.q, k.mask = 0, p.body = phys.add(k), p.keeper = a.e.id, bits.push_back(std::move(p)); }
    for (Loose& p : a.packLoose) { Body k = sleeveBody(p.id); k.p = restToWorld(a, {0, 34, -14}), k.q = b.q, k.mask = 0, p.body = phys.add(k), p.keeper = a.e.id, loose.push_back(std::move(p)); }
    a.packBits.clear(), a.packLoose.clear();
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
            if (a->item >= 0) dropItem(*a);
            a->guide = Guide{}, a->will.drop();
            if (!a->e.dead) {                       // the keepsakes come along
                std::erase_if(bits, [&](Bit& b) { if (b.id != a->keep.token || b.keeper != id || b.held) return false; removeBody(b.body), a->packBits.push_back(std::move(b)); return true; });
                std::erase_if(loose, [&](Loose& l) { if (l.id != a->relic || l.keeper != id || l.held) return false; removeBody(l.body), a->packLoose.push_back(std::move(l)); return true; });
            }
            if (a->packLoose.empty()) a->relic = 0;
            removeBody(a->body);
            for (auto& o : actors) {
                if (o->foe == id) o->foe = -1;
                if (o->ward == id) o->ward = -1;
            }
            for (Loose& l : loose) if (l.keeper == id) { l.keeper = -1; if (l.body >= 0) phys.bodies[size_t(l.body)].held = false, phys.bodies[size_t(l.body)].mask = 1; }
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
    const Body b = phys.seen(phys.bodies[size_t(a.body)]);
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
    b.p0 = b.p, b.q0 = b.q;
    b.wake();
    a.guide = Guide{}, b.through = true;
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
    for (Thing& t : things)
        if (t.body >= 0) t.restP = phys.bodies[size_t(t.body)].p, t.restQ = phys.bodies[size_t(t.body)].q;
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
phys::Body Stage::houseShell() const {
    const vec3 s = plan().size() * 0.5f;
    Body b;
    b.hollow = b.rail = true, b.h = s + vec3{0.003f, 0.003f, 0.003f}, b.p = b.p0 = b.target = {0, s.y, 0}, b.user = HOUSE_ID;
    return b;
}
void Stage::restore() {
    phys.clear();
    podBody = houseBody_ = -1, shakeP = shakeV = shakeTo = {};
    if (site == HOME) {
        houseBody_ = phys.add(houseShell());
        for (int i = 0; i < shellN_; i++) phys.statics[size_t(i)].rides = houseBody_;
    }
    podBuild();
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
        l.keeper = -1;
        for (auto& a : actors) if (a->relic == l.id) l.keeper = a->e.id;
    }
    for (Thing& t : things) t.body = -1, t.held = false;
    belongings(0);
    for (Cage& c : cages) c.doorA = c.door, c.windowA = c.window, c.clothA = c.cloth;
}

void Stage::repaint(Actor& a, Fx& fx) {
    const Eraser& e = a.e;
    float raw = 0;
    for (const Wound& w : e.wound) if (w.on() && w.healed < 0.6f) raw += 0.5f;
    for (const Nick& n : e.nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.6f) raw += 0.2f;
    raw += 0.05f * float(e.hole.size());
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
    for (const Hole& h : e.hole) fluids.onBody(a.tile, h.at, h.n, 0.8f, 0, {0, 0, 0.9f * (1 - h.healed), 0}), blot(h.at, 1.5f, 1, 0.6f * (1 - h.healed));
    for (int i = 0; i < int(e.dirt * 14); i++) {
        vec3 p{r.range(-15, 15), r.range(0, 70), r.chance(0.7f) ? 8.f : -8.f};
        fluids.onBody(a.tile, p, side(p), r.range(3, 9), 6, {0, 0, 0, 0.5f * e.dirt}, r.range(0, 6));
    }
}

// ----------------------------------------------------------------------------------------------- feelings
float Stage::fears(const Actor& a) const {
    const Mind& m = a.e.mind;
    const float t = m.trust, d = m.dread();
    float f = d;
    if (hand_.tool == 1 || hand_.tool == 3 || hand_.tool == 4) f = std::max(f, sat(0.62f - 1.3f * t));           // a blade in the hand of somebody it hardly knows
    if (length(hand_.v) > 0.75f) f = std::max(f, 0.45f * (1 - 1.6f * std::max(t, 0.f)));
    if (harm_ > 0.3f) f = std::max(f, harm_ * (a.agony.byHand > 0 ? 1.f : 0.75f - 1.1f * std::max(t, 0.f)));      // it has just seen, or felt, what that hand does
    return sat(f);
}
void Stage::feel(Actor& a, Stim s, float strength, int source, vec3 where, Part part) {
    if (a.e.dead) return;
    // Whose doing it is. Only what his hand, his blade, his gun or the throw he gave it does is his; what falls, burns or bites by itself
    // is nobody's (-2), and what one of them does is that one's. Everything it says and holds against anybody follows from this.
    {
        const bool blow = s == S_SQUEEZE || s == S_SHAKE || s == S_THROWN || s == S_STRETCH || s == S_TEAR || s == S_CUT || s == S_KNIFE_CUT || s == S_POKE || s == S_SHOT || s == S_PINNED || s == S_PRESSED || s == S_PART_LOST;
        const bool knock = s == S_IMPACT || s == S_FALL || s == S_TOPPLED;
        if (blow || knock) {
            const bool cut = s == S_TEAR || s == S_CUT || s == S_KNIFE_CUT || s == S_PART_LOST;
            const bool other = a.struckT > 0 && a.struckBy >= 0 && !a.held;
            const bool his = source == -1 && !(cut && other) && (knock ? a.thrown > 0 : !(cut || s == S_SHAKE || s == S_THROWN) || a.held || a.thrown > 0 || a.agony.byHand > 10 || a.place == AT_PRESS || (hand_.there && hand_.tool && length(hand_.p - shoulder(a)) < 0.45f));
            if (source == -1 && !his) source = other ? a.struckBy : -2;
            if (strength > 0.08f && (blow || strength > 0.25f)) a.agony.by = source, a.agony.byHand = his ? 12.f : 0.f;
            if (his && blow) { harm_ = 1; if (strength > 0.25f) wronged(a, strength); }
        } else if (source == -1 && (s == S_SLEEVE_TUG || s == S_SLEEVE_OFF)) harm_ = 1;
    }
    // it saw that coming
    if (a.braced > 0.1f && (s == S_THROWN || s == S_STRETCH || s == S_SLEEVE_TUG || s == S_SLEEVE_OFF || s == S_IMPACT || s == S_GRAB || s == S_LIFT || s == S_PINNED)) strength *= 1 - 0.40f * a.braced;
    // what is cut off from the head hurts nobody
    if (const anat::Body& o = a.e.organs; o.feelsBelow() < 0.95f && (s == S_SQUEEZE || s == S_STRETCH || s == S_TEAR || s == S_CUT || s == S_KNIFE_CUT || s == S_POKE || s == S_SHOT || s == S_STABBED || s == S_IMPACT || s == S_PUNCHED || s == S_BURN || s == S_PINNED || s == S_WOUND_THROB || s == S_PART_LOST)) {
        const bool head = part == P_HEAD || part == P_FACE || part == P_EYES, low = part == P_BELLY || part == P_BASE || part == P_GUTS;
        strength *= head ? 1.f : 0.08f + 0.92f * std::min({o.works(anat::O_CORD_NECK), low ? o.works(anat::O_CORD_CHEST) : 1.f, part == P_BASE ? o.works(anat::O_CORD_WAIST) : 1.f, part == P_ARM_L ? o.works(anat::O_NERVE_ARM_L) : part == P_ARM_R ? o.works(anat::O_NERVE_ARM_R) : 1.f});
    }
    Event ev{s, strength, source, where, part};
    if (a.belly > 0.3f && (s == S_PUNCHED || s == S_STABBED || s == S_SQUEEZE || s == S_SHOT || (s == S_IMPACT && strength > 0.45f)) && a.e.mind.why.due(0.45f)) a.spill = std::max(a.spill, strength);
    const float was = a.e.mind.painTotal();
    a.e.mind.feel(ev);
    ledger(a, s, strength, source);
    if (strength > 0.2f) a.stirs_[size_t(a.stirAt_++ & 7)] = {uint8_t(s), source, strength, dayT_};
    chronicle(a, s, strength, source, len2(where) > 0 ? where : a.body >= 0 ? foot(a) : a.tour.at);
    a.a.jolt(a.e, ev);
    if ((s == S_IMPACT || s == S_FALL) && strength > 0.55f) happen(Happening::Fall, a.e.id, foot(a));
    if (const float d = a.e.mind.painTotal() - was; d > 0.03f) ache(a, s, part, d);
    heartbeat(a, 0);
}
void Stage::tell(Stim s, vec3 at, float radius, float strength, int except, int source) {
    if (s == S_BANG && strength > 0.3f) happen(Happening::Bang, source, at);
    if (s == S_SEE_DEATH) happen(Happening::Death, source, at);
    for (auto& a : actors) {
        if (a->e.id == except || a->e.dead || (s == S_BANG && !a->e.hears())) continue;
        float d = length(foot(*a) + vec3{0, 0.04f, 0} - at);
        if (d > radius) continue;
        float k = strength * (1 - 0.65f * d / radius);
        // news takes a moment to sink in, and not the same moment for everybody
        later_.push_back({0.05f + a->e.mind.why.pause(0, 1) * (0.35f - 0.22f * a->e.mind.trait[JUMPY]) + 0.25f * a->e.mind.stiff(), a->e.id, {s, k, source, at, P_CHEST}});
    }
}

// ------------------------------------------------------------------------------------------------- injuries
Loose* Stage::strip(Actor& a, Fx& fx, bool byForce, int by) {
    if (a.e.naked()) return nullptr;
    Loose l;
    l.s = a.e.sleeve, l.owner = a.e.id, l.seed = a.e.seed, l.id = (*nextId)++;
    Body b = sleeveBody(l.id);
    const Body& o = phys.bodies[size_t(a.body)];
    // it comes down beside the body, on whichever side there is most room: inside of it the two would throw each other into the air
    vec3 side = a.g.r2;
    float room = -1;
    for (int i = 0; i < 4; i++) {
        const vec3 d = (i < 2 ? a.g.r2 : normalize(cross(vec3{0, 1, 0}, a.g.r2) + vec3{1e-5f, 0, 0})) * (i & 1 ? -1.f : 1.f), p = foot(a) + d * (i < 2 ? 0.024f : 0.042f);
        float r = i == 2 ? 0.058f : i == 0 ? 0.040f : 0.050f;      // best to the right of it, last of all before its face
        for (auto& k : actors) if (k.get() != &a && !k->hidden) r = std::min(r, length(foot(*k) - p));
        if (r > room + 0.004f) room = r, side = d * (i < 2 ? 0.024f : 0.042f);
    }
    b.q = normalize(axisAngle(a.g.r2, 1.45f) * o.q), b.p = foot(a) + side * 1.05f + vec3{0, 0.022f, 0};
    b.v = o.v + side * 4.f;
    l.s.shift = 0;
    a.e.sleeve = Sleeve{};
    a.e.sleeve.pattern = -1;
    a.tug = 0;
    l.body = phys.add(b);
    loose.push_back(l);
    refit(a);
    if (by != -2) feel(a, S_SLEEVE_OFF, byForce ? 1.f : 0.7f, by), a.sly = 0;
    stripped(a, by);
    if (l.s.pattern == a.dear.cloth && by != -2) bereft(a, 1, by, fx);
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
    if (!a.e.toll.cause) a.e.doom(&a.e.toll.cause);
    if (!a.e.toll.cause) a.e.toll.cause = C_WORN;
    a.e.dead = true, deaths++, a.tour.gps = false;                  // nothing comes from it any more
    a.e.mind.phys[mind::HEART] = 0;
    a.order = {}, a.dying = 0, a.talking = -1, a.blow.on = false;
    cry(a, Voice::Death, 0.8f, fx);
    bereave(a, culprit_ >= 0 ? culprit_ : a.struckT > 0 && a.struckBy >= 0 ? a.struckBy : harm_ > 0.35f ? -2 : -1);
    tell(S_SEE_DEATH, foot(a), 0.7f, 1, a.e.id, a.e.id);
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
    if (site == HOME) k.v.y = std::min(k.v.y, 0.28f);      // there is a glass floor just above
    k.w = old.w + a.e.mind.why.dir() * 4;
    b.body = phys.add(k);
    bits.push_back(b);
    float lost = before - a.e.volume;
    vec3 c = (s.lo + s.hi) * 0.5f;
    vec3 wound = lerp(body::toWorld(a.g, a.e.centre()), body::toWorld(a.g, c), 0.5f);
    // scissors bleed more than the press: everything is opened at once
    int amount = int(clampf(46 + 620 * lost, 46, 300) * (kind == 0 ? 0.85f : kind == 1 ? 1.25f : 1.f));
    fluids.spray(wound, out + vec3{0, 0.5f, 0.2f}, 1.15f, 0.9f, amount, 0.0012f, 0, a.e.id);
    // and flat out of the gap, all round
    for (int i = 0; i < amount / 7; i++) {
        const vec3 r = a.e.mind.why.dir(), flat = normalize(r - out * dot(r, out) + vec3{0, 1e-4f, 0});
        fluids.emit(wound + flat * a.e.mind.why.range(0.006f, 0.014f), old.v + flat * a.e.mind.why.range(0.35f, 1.3f) + out * a.e.mind.why.range(0, 0.4f), a.e.mind.why.range(0.0003f, 0.0009f), 0, a.e.id);
    }
    a.e.inner = sat(a.e.inner + 3 * lost), a.e.mouth = std::max(a.e.mouth, sat(4 * lost));
    if (a.e.mind.why.due(0.25f + 2 * lost)) a.e.eyes = std::max(a.e.eyes, a.e.mind.why.range(0.4f, 0.9f));
    if (a.tile >= 0) for (int i = 0; i < 14; i++) fluids.ooze(a.e.id, a.tile, vec3{a.e.mind.why.range(-15, 15), a.e.mind.why.range(20, 60), 8}, {0, 0, 1}, a.e.mind.why.range(1, 3.4f), 2, {0.10f, 0, 0, 0}, a.e.mind.why.range(0, 6));
    feel(a, culprit_ >= 0 ? S_STABBED : kind == 0 ? S_TEAR : kind == 1 ? S_CUT : S_KNIFE_CUT, 1, culprit_, t, partAt(c));
    feel(a, S_PART_LOST, sat(0.4f + 4 * lost), culprit_, t);
    tell(kind == 0 ? S_SEE_TORN : S_SEE_CUT, t, 0.75f, 1, a.e.id, a.e.id);
    fx.play(kind == 0 ? Snd::Rip : kind == 1 ? Snd::Snip : Snd::Slice, t, 1, rng.range(0.9f, 1.1f));
    fx.play(Snd::Splat, t, 0.7f, rng.range(0.85f, 1.15f));
    fx.haptic(1, 2);
    if (culprit_ < 0 && a.e.damage() > rules::DAMAGE_OK) misdeeds.push_back({a.e.dead ? 1 : 0, sat(0.25f + lost * 2), t});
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
    k.w = a.e.mind.why.dir() * 9;
    b.body = phys.add(k);
    bits.push_back(b);
    if (a.tile < 0) a.tile = tiles->take(a.e.id, fx);
    fluids.spray(from, body::dirWorld(a.g, {side ? -1.f : 1.f, 0.3f, 0.3f}), 1.1f, 0.7f, 70, 0.0011f, 0, a.e.id);
    if (a.tile >= 0) for (int i = 0; i < 6; i++) fluids.ooze(a.e.id, a.tile, {side ? -15.f : 15.f, a.e.mind.why.range(18, 50), a.e.mind.why.range(-6, 8)}, {side ? -1.f : 1.f, 0, 0}, a.e.mind.why.range(1.2f, 3.4f), 2, {0.12f, 0, 0, 0}, a.e.mind.why.range(0, 6));
    feel(a, culprit_ >= 0 ? S_STABBED : kind == 0 ? S_TEAR : kind == 1 ? S_CUT : S_KNIFE_CUT, 0.95f, culprit_, from, side ? P_ARM_R : P_ARM_L);
    if (a.item >= 0) if (Thing* t = thing(a.item); t && t->side == side) dropItem(a);
    feel(a, S_PART_LOST, 0.9f, culprit_, from);
    tell(kind == 0 ? S_SEE_TORN : S_SEE_CUT, from, 0.7f, 0.9f, a.e.id, a.e.id);
    fx.play(kind == 0 ? Snd::Rip : Snd::Snip, from, 0.8f, 1.25f);
    fx.haptic(0.9f, 2);
    if (culprit_ < 0) misdeeds.push_back({0, 0.45f, from});
    return true;
}
// Something inside has just been hurt: what the body does about it before the mind has understood anything.
void Stage::opened(Actor& a) {
    using namespace anat;
    Eraser& e = a.e;
    const uint64_t s = e.struck;
    e.struck = 0;
    if (e.dead) return;
    auto any = [&](std::initializer_list<Organ> o) { for (Organ k : o) if (s >> k & 1) return true; return false; };
    const bool fells = any({O_STEM, O_CORD_NECK, O_CORD_CHEST, O_CORD_WAIST, O_SPINE, O_HIP}) || (any({O_THOUGHT, O_MOTOR_L, O_MOTOR_R, O_BALANCE}) && e.organs.brain() < 0.85f);
    if (fells) a.gait.daze = std::max(a.gait.daze, 1.6f);
    if (any({O_HEART, O_AORTA, O_CAVA, O_VESSEL_LUNG})) {
        a.gait.daze = std::max(a.gait.daze, 0.8f), e.mind.add(PANIC, 0.5f);
        if (e.hands() && !a.held) act(a, Act::Clutch, restToWorld(a, {2, 36, 8}), 1.5f, 3);
    } else if (any({O_LARYNX, O_WINDPIPE, O_CAROTID_L, O_CAROTID_R}) && e.hands()) act(a, Act::ClutchThroat, restToWorld(a, {0, 44, 8}), 1.5f, 3);
    else if (any({O_STOMACH, O_BOWEL, O_COLON, O_LIVER, O_SPLEEN, O_KIDNEY_L, O_KIDNEY_R, O_BLADDER}) && e.hands()) act(a, Act::GripBelly, restToWorld(a, {0, 20, 8}), 1.4f, 3);
    if (any({O_LUNG_L, O_LUNG_R, O_WINDPIPE, O_LARYNX, O_VESSEL_LUNG, O_GULLET, O_STOMACH})) a.a.gore = std::max(a.a.gore, 0.8f);
    if (any({O_BLADDER, O_URETHRA}) && a.bladder > 0.1f) a.leak = std::max(a.leak, 1 + 2 * a.bladder), a.airs = 5;
    if (any({O_STOMACH, O_BOWEL, O_COLON})) a.belly *= 0.6f;
}
void Stage::hurt(Actor& a, vec3 rest, float force, Fx& fx) {
    Eraser& e = a.e;
    e.bruise = sat(e.bruise + 0.10f * force);
    // rubber gives way as Hertz has it, by the energy of the blow; and what it does inside goes on for longer
    vec3 in{0, 0, -1};
    {
        vec3 q = vmin(vmax(rest, e.lo), e.hi);
        const float dz = std::min(e.hi.z - q.z, q.z - e.lo.z), dx = std::min(e.hi.x - q.x, q.x - e.lo.x), dy = std::min(e.hi.y - q.y, q.y - e.lo.y);
        if (dy < dx && dy < dz) in = {0, q.y > e.centre().y ? -1.f : 1.f, 0}, q.y = in.y < 0 ? e.hi.y : e.lo.y;
        else if (dx < dz) in = {q.x > 0 ? -1.f : 1.f, 0, 0}, q.x = in.x < 0 ? e.hi.x : e.lo.x;
        else in = {0, 0, q.z > 0 ? -1.f : 1.f}, q.z = in.z < 0 ? e.hi.z : e.lo.z;
        const float v = 3.9f * force;
        e.batter(q, in, 0.5f * (1 / std::max(phys.bodies[size_t(a.body)].invM, 1.f)) * v * v, 5);
        if (force > 0.72f) e.injure(e.organs.bore(q, in, 11 * (force - 0.55f) * (1.35f - 0.7f * e.tough), 1.3f), true);      // ribs break, what is soft bursts
        e.shock(q, force, a.struckT <= 0 && !a.held && a.thrown <= 0 && culprit_ < 0 && harm_ < 0.2f);
    }
    // what gives way inside comes out by the mouth, and after the worst blows by the eyes
    if (force > 0.42f) {
        e.inner = sat(e.inner + 0.55f * (force - 0.42f));
        if (rest.y > 40 ? force > 0.45f : force > 0.62f) {
            if (a.tile < 0) a.tile = tiles->take(e.id, fx);
            e.mouth = std::max(e.mouth, sat(0.35f + force));
            const vec3 at = restToWorld(a, {0, 50.f + e.look.faceY, 9});
            fluids.spray(at, body::dirWorld(a.g, {rng.range(-0.5f, 0.5f), 0.15f, 1}), 0.65f + 0.7f * force, 0.55f, int(10 + 46 * sat(force - 0.3f)), 0.0010f, 0, e.id);
            a.a.gore = std::max(a.a.gore, 0.7f);
        }
        if (force > 0.78f && a.e.mind.why.due(1.4f * (force - 0.5f))) e.eyes = std::max(e.eyes, a.e.mind.why.range(0.4f, 1.f));
    }
    float hold = 0.35f + 0.75f * e.tough;
    float over = force - hold;
    if (over > 0) {
        e.crack = sat(e.crack + 0.35f * over);
        // clamp to the skin and take a chip out of the nearest edge
        vec3 r = vmin(vmax(rest, e.lo), e.hi);
        r.x = r.x >= 0 ? e.hi.x : e.lo.x;
        if (r.y > 40 && r.y < 66 && std::fabs(r.z) > 4) r.y = a.e.mind.why.due(0.5f) ? e.hi.y : 40;       // not the eyes
        if (a.e.mind.why.due(0.35f + over)) {
            float rad = clampf(1.6f + 4.2f * over, 1.6f, 6.5f);
            if (e.gouge(r, rad, over > 0.18f)) {
                if (a.tile < 0) a.tile = tiles->take(e.id, fx);
                if (over > 0.18f) fluids.spray(body::toWorld(a.g, r), body::dirWorld(a.g, normalize(r - e.centre())), 0.9f, 1, int(22 + 70 * over), 0.0011f, 0, e.id);
                fx.play(Snd::Crunch, body::toWorld(a.g, r), 0.5f + 0.4f * over, rng.range(0.9f, 1.2f));
            }
        }
    }
    // the nose goes first
    if (force > 0.3f && rest.y > 44 && a.e.mind.why.due(0.7f)) {
        if (a.tile < 0) a.tile = tiles->take(e.id, fx);
        for (int k = 0; k < 3; k++) fluids.ooze(e.id, a.tile, {a.e.mind.why.range(-1.2f, 1.2f), 53, 8}, {0, 0, 1}, 0.9f, 5, {0.12f, 0, 0, 0});
        fluids.spray(body::toWorld(a.g, {0, 53, 9}), body::dirWorld(a.g, {0, 0.1f, 1}), 0.6f, 0.6f, 10, 0.0007f, 0, e.id);
    }
}

// --------------------------------------------------------------------------------------------- collisions
void Stage::impacts(Fx& fx) {
    // ---- every pair once, with the hardest of its contacts
    std::vector<phys::Hit> blows;
    for (const phys::Hit& h : phys.hits) {
        if (h.speed < 0.35f) continue;
        auto same = std::find_if(blows.begin(), blows.end(), [&](const phys::Hit& q) { return (q.a == h.a && q.b == h.b) || (q.a == h.b && q.b == h.a); });
        if (same == blows.end()) blows.push_back(h);
        else if (h.speed > same->speed) *same = h;
    }
    // ---- a touch that goes on is no new blow; the feet of somebody walking make their own noise (gait)
    std::erase_if(brushes_, [&](const Brush& k) { return lived_ - k.at > 0.22; });
    std::erase_if(blows, [&](const phys::Hit& h) {
        if ((h.b < 0 || h.part >= 0) && h.speed < 1.15f && std::fabs(h.n.y) > 0.6f)
            if (const Actor* a = find(phys.bodies[size_t(h.a)].user); a && !a->e.dead && a->gait.kind != Gait::None && a->gait.kind != Gait::Air) return true;
        if (h.b >= 0 && h.speed < 2.4f) {                          // a blow already counts as one: their bodies meeting in the scuffle do not
            const Actor *x = find(phys.bodies[size_t(h.a)].user), *y = find(phys.bodies[size_t(h.b)].user);
            if (x && y && ((x->struckT > 0 && x->struckBy == y->e.id) || (y->struckT > 0 && y->struckBy == x->e.id) || x->blow.on || y->blow.on)) return true;
        }
        const int a = std::max(h.a, h.b), b = std::min(h.a, h.b);
        auto k = std::find_if(brushes_.begin(), brushes_.end(), [&](const Brush& q) { return q.a == a && q.b == b; });
        if (k == brushes_.end()) { brushes_.push_back({a, b, lived_, h.speed}); return false; }
        const bool harder = h.speed > 1.6f * k->speed + 0.2f;
        k->at = lived_, k->speed = std::max(k->speed, h.speed);
        return !harder;
    });
    int voices = 0;
    for (const phys::Hit& h : blows) {
        for (int side = 0; side < 2; side++) {
            int bi = side ? h.b : h.a, other = side ? h.a : h.b;
            if (bi < 0) continue;
            int id = phys.bodies[size_t(bi)].user;
            if (id == HOUSE_ID) continue;
            if (id == POD_ID) {                            // the little room itself: set down hard, knocked against something, or somebody thrown against its wall from inside
                fx.play(h.b < 0 ? Snd::GlassKnock : Snd::GlassTap, h.p, sat(h.speed * (h.b < 0 ? 0.22f : 0.14f)), rng.range(1.12f, 1.35f));
                if (h.speed > 0.8f) fx.haptic(sat(h.speed / 7), 1);
                continue;
            }
            Actor* a = find(id);
            const phys::Static* st = other < 0 ? &phys.statics[size_t(~other)] : h.part >= 0 && side == 0 ? &phys.statics[size_t(h.part)] : nullptr;
            if (st) other = -1;                            // a wall is a wall, also when it moves
            if (Thing* t = a ? nullptr : thing(id)) {
                if (t->holder < 0) fx.play(t->kind == Thing::Ball ? Snd::Bounce : t->kind == Thing::Block ? Snd::Tap : Snd::Needle, h.p, sat(h.speed * (t->sharp() ? 0.30f : 0.22f)), rng.range(0.9f, 1.12f) * (t->kind == Thing::Blade ? 0.85f : 1.f));
                // it comes down point first
                Actor* v = other >= 0 ? find(phys.bodies[size_t(other)].user) : nullptr;
                if (v && t->holder < 0 && h.speed > 0.9f) {
                    feel(*v, t->sharp() ? S_POKE : S_PLAYED, sat(h.speed * 0.4f), -1, h.p, P_FACE);
                    if (t->sharp() && h.speed > 1.7f && !v->e.dead) {
                        vec3 r = worldToRest(*v, h.p);
                        r = vmin(vmax(r, v->e.lo), v->e.hi);
                        if (v->e.gouge(r, 1.0f, true)) { if (v->tile < 0) v->tile = tiles->take(v->e.id, fx); refit(*v), feel(*v, S_CUT, 0.5f, -1, h.p, P_CHEST), t->blood = sat(t->blood + 0.3f); }
                    }
                }
                continue;
            }
            if (!a) {
                Bit* b = bit(id);
                if (b && b->wet > 0.2f && h.speed > 0.5f) {
                    fx.play(Snd::Splat, h.p, sat(h.speed * 0.22f), rng.range(1.1f, 1.5f));
                    if (other < 0) fluids.soil(h.p, h.n, 0.006f, 0.004f + 0.003f * h.speed, 0, {0.10f * b->wet, 0, 0, 0});
                    b->wet *= 0.85f;
                } else if (looseSleeve(id) && h.speed > 0.6f) fx.play(Snd::Card, h.p, 0.2f, 1.6f);
                continue;
            }
            if (a->held && h.speed < 1.2f) continue;
            if ((side == 0 || h.a < 0 || !find(phys.bodies[size_t(h.a)].user)) && voices++ < 3) fx.play(st && (st->mat == phys::M_METAL) && h.speed > 1.5f ? Snd::Clank : Snd::Thud, h.p, sat(h.speed * 0.20f), rng.range(0.88f, 1.12f));
            if (h.speed > 1.4f) fx.haptic(sat(h.speed / 6), 1);
            float force = h.speed / 3.9f;
            if (h.speed > 0.8f) {
                vec3 r = worldToRest(*a, h.p);
                // it knows whom it has to thank for the fall
                const Actor* other_ = other >= 0 ? find(phys.bodies[size_t(other)].user) : nullptr;
                const int blame = a->struckT > 0 ? a->struckBy : other_ && !other_->e.dead && !a->held && length(phys.bodies[size_t(other)].v) > 0.8f ? other_->e.id : -1;
                const float hard = a->gait.kind == Gait::Air || a->gait.kind == Gait::Land ? 0.f : smooth(0.55f, 3.3f, h.speed);
                if (hard > 0.02f) feel(*a, S_IMPACT, hard, blame, h.p, partAt(r));
                if (h.speed > 1.35f) hurt(*a, r, force, fx);
                if (h.speed > 0.9f) a->gait.daze = std::max(a->gait.daze, 0.3f + 1.2f * hard);
                if (a->guide.kind != Guide::None && h.speed > 1.1f) letGo(*a);
                if (a->item >= 0 && h.speed > 1.6f && why.due(0.5f)) dropItem(*a);
                // a fair throw tells how tough it is
                if (a->thrown > 0 && h.speed > 1.15f && !a->e.dead) a->e.seenTough = sat(a->e.tough + 0.03f * why.normal()), a->thrown = 0.4f;
                // printed on whatever it hit
                if (h.speed > 1.2f && a->e.bleeding() > 0.1f) {
                    const float q = sat(a->e.bleeding());
                    if (other < 0) fluids.shed(a->e.id, h.p, h.n * (side ? -1.f : 1.f), 0.02f, 0.008f + 0.004f * h.speed, 2, {0.04f * q, 0, 0, 0}, rng.range(0, 6));
                    fluids.spray(h.p + h.n * 0.004f, h.n * (side ? -1.f : 1.f), 1.0f, 1, int(12 * q * h.speed), 0.0010f, 0, a->e.id);
                }
            }
        }
    }
}

// ------------------------------------------------------------------------------------------- what they notice
// What it is doing and to whom shows in the face before anything else does.
void Stage::mood(Actor& a, Anim::In& in) {
    wish(a, in);
    in.may = heart::faces(a.heart.feel);
    if (in.wish != Mien::Count && !in.may[size_t(in.wish)]) in.wish = heart::look(a.heart.feel, a.heart.power);
}
void Stage::wish(Actor& a, Anim::In& in) {
    using namespace will;
    const Mind& m = a.e.mind;
    in.pinned = a.pinned, in.belly = a.belly, in.gloat = a.gloat, in.guilt = a.guilt, in.poker = a.sly;
    if (a.ways.leak > 0 && !m.ordeal.rules()) { in.wish = heart::look(a.heart.feel, a.heart.power); return; }        // before it has its face in hand again
    if (a.ways.hide > 0 && a.wearT <= 0 && !m.ordeal.rules()) { in.wish = Mien(a.ways.face); return; }
    if (a.wearT > 0 && !m.ordeal.rules()) { in.wish = a.wear; return; }           // the face that belongs to its words
    const Relation* r = nullptr;
    if (a.foe >= 0) r = m.knows(a.foe);
    if (!a.will.busy) { if (r) in.hate = std::max(-r->like, 0.f); return; }
    const Offer& now = a.will.now;
    if (!r && now.who >= 0) r = m.knows(now.who);
    if (r) in.hate = std::max(-r->like, 0.f), in.fond = std::max(r->like, 0.f);
    const uint32_t k = uint32_t(Rng(a.e.seed * 31 + uint64_t(now.deed) * 977 + uint64_t(a.will.done / 3) * 7).below(1 << 20));      // its own way of looking at such a thing, which changes slowly
    auto one = [&](std::initializer_list<Mien> l) { return *(l.begin() + k % l.size()); };
    const float scum = m.scum();
    switch (now.deed) {
        case D_MOCK: in.wish = one({Mien::TongueOut, Mien::Sneer, Mien::Gloat, Mien::Laugh, Mien::Scornful}); break;
        case D_INSULT: in.wish = one({Mien::Scornful, Mien::Sneer, Mien::Annoyed}); break;
        case D_BULLY: case D_SKIN: in.wish = one({Mien::Gloat, Mien::Sneer, Mien::Roar}); break;
        case D_ROB: case D_TOLL: case D_HOARD: in.wish = Mien::Greedy; break;
        case D_EAT: in.wish = a.a.chew > 0 ? Mien::Smile : Mien::Greedy; break;
        case D_QUARREL: in.wish = one({Mien::Glare, Mien::Annoyed, Mien::Indignant, Mien::Scornful, Mien::Furious}); break;
        case D_GRAPPLE: in.wish = one({Mien::Roar, Mien::Teeth, Mien::Furious, scum > 0.45f ? Mien::Gloat : Mien::Grudge}); break;
        case D_THREAT: in.wish = one({Mien::Glare, Mien::Scheming, Mien::Smug}); break;
        case D_GREET: in.wish = scum > 0.5f ? Mien::Smug : Mien::Smile; break;
        case D_PLOT: in.plot = 0.8f, in.wish = one({Mien::Scheming, Mien::Thinking}); break;
        case D_TRAP: in.plot = 1, in.wish = a.will.step == 0 ? Mien::Innocent : a.will.step == 1 ? Mien::Scheming : Mien::Gloat; break;
        case D_OFFER: in.wish = a.will.step < 2 ? Mien::Begging : Mien::Innocent; break;
        case D_SHIELD: in.wish = one({Mien::Glare, Mien::Roar, Mien::Indignant}); break;
        case D_HELP: case D_COMFORT: case D_NURSE: case D_DRAG: case D_SHARE: in.wish = Mien::Tender; break;
        case D_FIGHT: case D_STAB: case D_STRIKE: case D_WALL: in.wish = one({Mien::Furious, Mien::Roar, Mien::Glare}); break;
        case D_GLARE: in.wish = one({Mien::Grudge, Mien::Glare}); break;
        case D_SULK: in.wish = one({Mien::Sad, Mien::Jealous, Mien::Annoyed}); break;
        case D_MOURN: in.wish = m.trait[EMPATHY] > 0.35f ? Mien::Grief : Mien::Greedy; break;
        case D_PLAY: in.wish = Mien::Beam; break;
        case D_HUM: in.wish = Mien::Smile; break;
        case D_RALLY: in.wish = Mien::Proud; break;
        case D_LOOK: in.wish = Mien::Curious; break;
        case D_SWAT: in.wish = Mien::Annoyed; break;
        case D_BEG: in.wish = Mien::Begging; break;
        case D_RUMOUR: in.wish = one({Mien::Scheming, Mien::Smug, Mien::Curious}); break;
        case D_STRUT: in.wish = one({Mien::Proud, Mien::Smug, Mien::Gloat}); break;
        case D_PANT: in.wish = Mien::Winded; break;
        case D_CHECKUP: case D_LICKWOUND: in.wish = one({Mien::Wince, Mien::Grimace}); break;
        case D_DRESS: case D_PUTTY: in.wish = now.who >= 0 ? Mien::Tender : Mien::Teeth; break;
        case D_SOB: in.wish = Mien::Weeping; break;
        case D_TELLON: in.wish = one({Mien::Indignant, Mien::Weeping, Mien::Sad}); break;
        case D_MEDIATE: in.wish = one({Mien::Uneasy, Mien::Indignant}); break;
        case D_COMMAND: in.wish = one({Mien::Proud, Mien::Glare, Mien::Roar}); break;
        case D_NEGOTIATE: in.wish = one({Mien::Thinking, Mien::Calm}); break;
        case D_RETREAT: in.wish = one({Mien::Wary, Mien::Teeth}); break;
        case D_WATCH: in.wish = scum > 0.45f ? Mien::Gloat : one({Mien::Dread, Mien::Curious, Mien::Shocked}); break;
        case D_SORRY: in.wish = one({Mien::Mortified, Mien::Sad}); break;
        case D_BURGLE: case D_STASH: in.wish = one({Mien::Scheming, Mien::Greedy, Mien::Wary}); break;
        case D_STRIPROB: case D_LOOT: in.wish = one({Mien::Greedy, Mien::Smug}); break;
        case D_GOUGE: case D_HUMILIATE: in.wish = one({Mien::Gloat, Mien::Sneer, Mien::Laugh}); break;
        case D_FREE: case D_ATTEND: in.wish = one({Mien::Teeth, Mien::Dread, Mien::Tender}); break;
        case D_APPEAL: case D_ASKLEAD: case D_SEEKHAND: in.wish = one({Mien::Begging, Mien::Hopeful}); break;
        case D_BOARD: in.wish = one({Mien::Hopeful, Mien::Teeth}); break;
        case D_HUG: in.wish = one({Mien::Tender, Mien::Relieved}); break;
        case D_ADVENTURE: case D_STROLL: in.wish = one({Mien::Smile, Mien::Curious, Mien::Calm}); break;
        case D_EXPLORE: case D_PATROL: in.wish = one({Mien::Curious, Mien::Wary, Mien::Thinking}); break;
        case D_CHECK: in.wish = one({Mien::Horror, Mien::Shocked}); break;
        case D_HAUL: in.wish = one({Mien::Grief, Mien::Hollow}); break;
        case D_VOW: in.wish = one({Mien::Grudge, Mien::Furious}); break;
        case D_CONSOLE: in.wish = Mien::Tender; break;
        case D_SHOOT: in.wish = one({Mien::Glare, Mien::Scheming, Mien::Gloat}); break;
        case D_CRAFT: case D_INVENT: case D_TEACH: in.wish = one({Mien::Thinking, Mien::Proud}); break;
        case D_WARN: in.wish = one({Mien::Panic, Mien::Dread}); break;
        default: break;
    }
}

void Stage::perceive(Actor& a, float dt, const Hand& hand, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    vec3 f = foot(a), c = f + a.upAxis * 0.045f;
    auto every = [&](float s) { return a.e.mind.why.builds(dt / s); };
    float hd = hand.there ? length(hand.p - c) : 10;
    if (a.held) hd = 0;
    if (hand.there && !a.held && a.place != AT_BOX) {
        float toward = hd > 1e-3f ? dot(hand.v, c - hand.p) / hd : 0;
        // only a hand that does something frightens; one that is merely there is looked at, whatever it may have done before
        if (menaced(a)) { if (hd < 0.17f && toward > 0.05f && every(0.35f)) feel(a, S_HAND_NEAR, sat(1.2f - hd / 0.17f) * sat(0.4f + toward), -1, hand.p); }
        else if (hd < 0.16f && a.talking < 0 && a.order.left <= 0 && every(1.8f)) a.regard = hand.p, a.regardT = a.e.mind.why.pause(0.7f, 1.4f);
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
    if ((e.bleeding() > 0.05f || m.painTotal() > 0.35f) && every(2.4f)) feel(a, S_WOUND_THROB, sat(0.3f + e.bleeding() + m.painTotal() * 0.5f), -1, f, Part(std::max_element(m.pain.begin(), m.pain.end()) - m.pain.begin()));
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
        if (s.shift < -30) strip(a, fx, false, a.held ? -1 : -2);
    }
}


// ---------------------------------------------------------------------------------------------------- bleeding
void Stage::bleeding(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    bool was = e.dead;
    const float lost = e.bleed(dt);
    if (!was) {
        e.toil(dt, std::max({m.emo[PANIC], m.emo[DESPAIR], 0.9f * m.emo[GRIEF], 0.9f * m.emo[FEAR], std::min(m.torment, 1.f)}), a.will.busy && (will::stanceOf(a.will.now.deed) == will::Stance::Hostile || will::stanceOf(a.will.now.deed) == will::Stance::Scared) ? 1.f : a.gait.kind == Gait::Walk ? 0.5f : 0.2f);
        uint16_t why = 0;
        const float end = e.doom(&why);
        // too much of it is gone, or its head is broken: at once. Anything else takes a while, and it knows
        if (e.dead) e.dead = false, e.toll.cause = why | C_LOSS, kill(a, fx);
        else if (e.organs.gone >= 1) e.toll.cause = why | e.organs.why, kill(a, fx);
        // the heart stands still, or there is no more breath: what the head has left is enough for its life to pass by once
        else if (a.dying <= 0 && e.organs.why && e.organs.oxygen < 0.12f) e.toll.cause = why | e.organs.why, a.dying = 9, a.farewell = true;
        else if (end >= 1 && a.dying <= 0) {
            e.toll.cause = why;
            if (e.toll.brain >= 1.15f || end > 1.55f) kill(a, fx);
            else a.dying = why & (C_AGE | C_SEPSIS | C_GRIEF | C_WORN | C_SPENT) ? a.e.mind.why.range(9, 18) : a.e.mind.why.range(5, 12), a.farewell = false;
        }
        // whoever is carried off, tied up or shut in dies like anybody else
        else if (a.dying > 0 && a.fading < lived_ - 0.5) passing(a, dt, fx);
    }
    if (e.dead) a.dying = 0;
    // ---- What its wounds let go in this moment, ml; no more of it is shown anywhere than that. A part leaves in jets with every
    // beat, a part runs down the skin, the rest gathers where it sits.
    float all = e.bleeding();
    if (all > 0.02f && a.tile < 0) a.tile = tiles->take(e.id, fx);
    const Body& b = phys.bodies[size_t(a.body)];
    const vec3 vel = b.v, c = e.centre();
    struct Spring { vec3 rest, n, at, out; float q, width; int key; };
    std::vector<Spring> springs;
    float sum = 0;
    auto open = [&](vec3 rest, vec3 n, float q, float width, int key) { if (q > 0.02f) springs.push_back({rest, n, restToWorld(a, rest), body::dirWorld(a.g, n), q, width, key}), sum += q; };
    for (size_t i = 0; i < 4; i++) if (const Wound& w = e.wound[i]; w.on()) open(c + w.n * (w.d - dot(w.n, c)), w.n, w.bleed, 12, int(i));
    for (size_t i = 0; i < 6; i++) if (const Nick& n = e.nick[i]; n.r > 0) open(n.c, normalize(n.c - vec3{0, n.c.y, 0} + vec3{0, 0.01f, 0}), n.bleed * 0.6f, n.r, 10 + int(i));
    for (size_t i = 0; i < 6; i++) if (const Gash& g = e.gash[i]; g.half > 0) open(g.c, g.n, g.bleed * 0.7f, g.half, 20 + int(i));
    for (size_t i = 0; i < e.hole.size(); i++) open(e.hole[i].at, e.hole[i].n, e.hole[i].bleed * 0.55f, 0.6f, 40 + int(i));
    for (int s = 0; s < 2; s++) {
        Limb& l = e.arm[size_t(s)];
        if (l.cut < 0.999f && l.bleed > 0.02f) {
            springs.push_back({{s ? -15.f : 15.f, 40, 0}, {s ? -1.f : 1.f, 0, 0}, l.cut < 0.05f ? a.arms[s].s : lerp(a.arms[s].s, a.arms[s].w, l.cut), normalize(a.arms[s].w - a.arms[s].s), l.bleed * 0.8f, 1.6f, 900 + s}), sum += l.bleed * 0.8f;
            l.blood = sat(l.blood + dt * 0.2f * l.bleed);
        }
        if (l.blood > 0) { float t = std::min(l.blood, dt * 0.02f); l.blood -= t, l.dried = sat(l.dried + 0.8f * t); }
    }
    const float beat = std::max(0.f, a.a.pulse), force = std::sqrt(sat(all)) * (0.35f + 0.65f * m.phys[HEART]) * smooth(rules::BLOOD_FATAL * 0.7f, 0.75f, e.blood);
    const float jets = springs.empty() || was ? 0.f : 0.55f * smooth(0.10f, 0.45f, all);
    a.flow[0] += lost * jets, a.flow[1] += lost * (1 - jets) * 0.6f, a.flow[2] += lost * (1 - jets) * 0.4f;
    for (float& f : a.flow) if (f > 0.06f) e.drain(f - 0.06f), f = 0.06f;         // what nobody gets to see is lost all the same
    const float heartAt = restToWorld(a, {0, 36, 0}).y;                  // what lies lower is under more pressure
    auto which = [&]() -> const Spring& { float x = a.e.mind.why.range(0, 1) * sum; for (const Spring& s : springs) if ((x -= s.q) <= 0) return s; return springs.back(); };
    if (!springs.empty()) {
        // Arterial: driven out with every beat, a thin line that bends as it falls and draws its path where it lands
        while (a.flow[0] > 0 && beat > 0.25f) {
            const Spring& s = which();
            const uint32_t sd = uint32_t(e.id * 31 + s.key * 7);
            const float r = a.e.mind.why.range(0.00022f, 0.00050f), sp = nature::outflow(1300 * (0.25f + 0.75f * beat) * force + nature::column(nature::of(nature::BLOOD), heartAt - s.at.y) * force - 2 * nature::of(nature::BLOOD).tension / r, nature::of(nature::BLOOD)) + 0.06f;      // the pressure of its heart, less what the skin of the jet holds back
            const vec3 dir = normalize(s.out + vec3{0.30f * noise1(time * 1.1f, sd), 0.28f + 0.20f * noise1(time * 0.9f, sd + 5), 0.30f * noise1(time * 1.0f, sd + 9)});
            int link = -1;
            for (size_t k = fluids.drops.size(); k-- > 0 && k + 12 > fluids.drops.size();) if (fluids.drops[k].owner == e.id && fluids.drops[k].age < 0.03f && fluids.drops[k].stream == int(sd)) { link = int(k); break; }
            fluids.emit(s.at + a.e.mind.why.dir() * 0.0003f, vel + dir * (sp * a.e.mind.why.range(0.92f, 1.05f)) + a.e.mind.why.dir() * 0.022f, r, 0, e.id, link, int(sd));
            a.flow[0] -= 4.18879e6f * r * r * r;
        }
        // the rest wells up and runs down the skin
        while (a.flow[1] > 0) {
            const Spring& s = which();
            vec3 best = s.rest, bn = s.n;
            float bd = 1e9f;
            for (int k = 0; k < 6; k++) {
                vec3 r{a.e.mind.why.range(e.lo.x, e.hi.x), a.e.mind.why.range(e.lo.y, e.hi.y), a.e.mind.why.range(e.lo.z, e.hi.z)}, rn;
                const int f = a.e.mind.why.turn(8);
                if (f < 5) r.z = 8, rn = {0, 0, 1};
                else if (f == 5) r.x = 15, rn = {1, 0, 0};
                else if (f == 6) r.x = -15, rn = {-1, 0, 0};
                else r.z = -8, rn = {0, 0, -1};
                if (const float d = len2(r - s.rest) - s.width * s.width * 0.2f; e.holds(r * 0.98f) && d < bd) bd = d, best = r, bn = rn;
            }
            const float size = a.e.mind.why.range(0.7f, 1.5f) * (0.8f + 0.8f * s.q), bead = a.e.mind.why.range(0.5f, 2.2f) * 0.001f;
            if (bd > sq(s.width + 9) || a.tile < 0) { a.flow[1] -= 0.001f, e.drain(0.001f); continue; }
            fluids.ooze(e.id, a.tile, best, bn, size, 5, {0.12f, 0, 0, 0}), a.flow[1] -= 0.12f * 3.1416f * size * size * 0.00045f;
            // and what the spot cannot hold becomes a bead, and runs
            if (a.e.mind.why.due(0.4f)) if (const float ml = fluids.ask(e.id, bead); ml > 0) fluids.well({e.id, a.tile, boxOf(a), e.lo, &e}, best, bn, ml * 1000), a.flow[1] -= bead;
        }
        // what has run down the body gathers underneath, for as long as it keeps coming
        while (a.flow[2] > 0.0025f) {
            const Spring& s = which();
            const float ml = a.e.mind.why.range(0.0020f, 0.0060f);
            a.flow[2] -= ml;
            vec2 uv;
            const vec3 under = a.lying ? vec3{s.at.x, boxOf(a).c.y - 0.012f, s.at.z} : foot(a) + vec3{a.e.mind.why.range(-0.012f, 0.012f), 0, a.e.mind.why.range(-0.008f, 0.008f)};
            int on = -1;
            if (!a.air && !a.held) for (size_t k = 0; k < fluids.patches.size() && on < 0; k++) if (fluids.patches[k].n.y > 0.7f && fluids.patches[k].at(under, 0.020f, uv)) on = int(k);
            if (on >= 0) { if (const float got = fluids.ask(e.id, ml); got > 0) fluids.pour(on, uv, got); }
            else fluids.emit(s.at + vec3{0, -0.001f, 0}, vel * 0.8f + s.out * 0.05f, std::cbrt(ml / 4.18879e6f), 0, e.id);
        }
    }
    // ---- from inside: out of the mouth, out of the eyes, and now and then it comes up in a gush
    if (e.ill > 0.55f && a.e.mind.why.builds(dt * 0.010f * e.ill)) e.inner = sat(e.inner + 0.25f);
    if (e.mouth > 0.04f || e.eyes > 0.04f || a.retch > 0 || e.inner > 0.12f) {
        if (a.tile < 0) a.tile = tiles->take(e.id, fx);
        const float lip = 47.6f + e.look.faceY;
        if (a.tile >= 0 && a.e.mind.why.builds(e.mouth * dt * 26)) fluids.ooze(e.id, a.tile, {a.e.mind.why.range(-3.4f, 3.4f), lip, 8}, {0, 0, 1}, a.e.mind.why.range(0.7f, 1.4f), 5, {0.060f * e.mouth, 0, 0, 0});
        if (a.tile >= 0 && a.e.mind.why.builds(e.eyes * dt * 22)) fluids.ooze(e.id, a.tile, {(a.e.mind.why.due(0.5f) ? 1.f : -1.f) * (e.look.spacing + a.e.mind.why.range(-1.2f, 1.2f)), 55.2f + e.look.faceY, 8}, {0, 0, 1}, a.e.mind.why.range(0.6f, 1.0f), 5, {0.055f * e.eyes, 0, 0, 0});
        if (e.mouth > 0.4f && a.e.mind.why.builds(e.mouth * dt * 5)) fluids.emit(restToWorld(a, {a.e.mind.why.range(-2, 2), lip - 1, 9.4f}), vel + body::dirWorld(a.g, {0, 0, 0.10f}), a.e.mind.why.range(0.0008f, 0.0013f), 0, e.id);
        if (!e.dead && e.inner > 0.12f) {
            a.retchT -= dt * (0.4f + e.inner);
            if (a.retchT <= 0 && m.phys[AWAKE] > 0.1f) {
                a.retchT = a.e.mind.why.pause(3, 7.5f), a.retch = a.e.mind.why.range(0.45f, 0.95f) * (0.5f + 0.5f * e.inner);
                e.inner *= 0.78f, e.mouth = 1, a.a.gore = a.retch + 1.1f;
                a.gait.press = 0.13f, a.gait.daze = std::max(a.gait.daze, 0.3f), a.a.reel = std::max(a.a.reel, 0.5f);
                if (a.speaking <= 0.3f) cry(a, Voice::Disgust, 0.7f, fx);
                fx.play(Snd::Splat, foot(a), 0.35f, 1.35f), fx.play(Snd::Pour, foot(a), 0.22f, 1.5f);
            }
        }
        if (a.retch > 0) {
            a.retch -= dt;
            const vec3 mouth = restToWorld(a, {0, lip + 1.4f, 9}), dir = body::dirWorld(a.g, {0.12f * noise1(time * 5, uint32_t(e.id)), -0.10f, 1});
            const float push = 0.32f + 0.42f * sat(a.retch * 2) + 0.12f * std::sin(time * 31);
            for (int k = 0; k < 2; k++) fluids.emit(mouth + a.e.mind.why.dir() * 0.0014f, vel + dir * (push * a.e.mind.why.range(0.8f, 1.15f)) + a.e.mind.why.dir() * 0.07f, a.e.mind.why.range(0.0004f, 0.0009f), 0, e.id, k && !fluids.drops.empty() ? int(fluids.drops.size()) - 1 : -1, e.id * 31 + 990);
        }
    }
    // it stands in what has been spilt
    if (!a.air && !a.held && a.upAxis.y > 0.6f) {
        vec2 uv;
        for (const Patch& p : fluids.patches) if (p.n.y > 0.7f && p.at(foot(a), 0.012f, uv)) { a.sole = std::max(a.sole, sat(1.3f * p.wetAt(uv))); break; }
    }
    // tears
    float cry = e.dead ? 0 : m.phys[TEARS];
    if (cry > 0.25f) {
        if (a.tile < 0) a.tile = tiles->take(e.id, fx);
        a.tearT -= dt * (cry - 0.2f);
        if (a.tearT <= 0 && a.tile >= 0) {
            const float flood = smooth(0.55f, 0.95f, cry);          // in floods: they no longer run, they fly
            a.tearT = a.e.mind.why.pause(0.015f, 0.05f) * (1 - 0.55f * flood);
            float s = a.e.mind.why.due(0.5f) ? 1.f : -1.f;
            fluids.onBody(a.tile, {s * (e.look.spacing + a.e.mind.why.range(-0.8f, 1.6f)), 55.0f + e.look.faceY, 8}, {0, 0, 1}, 0.75f + 0.35f * flood, 5, {0, (0.05f + 0.04f * flood) * cry, 0, 0});
            if (a.e.mind.why.due(0.04f + 0.66f * flood)) {
                const bool far = a.e.mind.why.due(0.55f * flood);
                fluids.emit(restToWorld(a, {s * (e.look.spacing + a.e.mind.why.range(-1, 2.5f)), 55 + e.look.faceY, 9.5f}), vel + body::dirWorld(a.g, far ? vec3{s * a.e.mind.why.range(0.06f, 0.20f), a.e.mind.why.range(0.10f, 0.32f), a.e.mind.why.range(0.10f, 0.26f)} : vec3{s * 0.02f, 0, 0.10f}), a.e.mind.why.range(0.0006f, 0.0010f), 1, e.id);
            }
        }
        e.sleeve.wet = sat(e.sleeve.wet + dt * 0.006f * cry);
    }
    // blood smeared wherever it sits
    if (all > 0.08f && !a.air && !a.held && a.e.mind.why.builds(dt * 1.2f)) fluids.shed(e.id, foot(a), {0, 1, 0}, 0.012f, 0.010f + 0.008f * rng.f(), 5, {0.02f * sat(all), 0, 0, 0});
}

// ------------------------------------------------------------------------------------------------------- flies
void Stage::flyTick(Fly& f, float dt, const Hand& hand, Fx& fx) {
    f.t -= dt;
    vec3 g{0, -9.81f, 0};
    if (f.held) return;
    if (f.state == Fly::Dead || f.state == Fly::Feign) {
        f.v += g * dt, f.v *= std::exp(-1.5f * dt), f.p += f.v * dt;
        float floorY = site == PIT ? -0.004f : site == HOME ? (storeyOf(f.p) >= 0 ? planAt(f.p).level(storeyOf(f.p)) : lo.y) : 0.f;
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
    // his hand is solid for them too: a quick one crushes, a slow one drives them off
    if (hand.there && length(hand.p - f.p) < 0.015f) {
        if (length(hand.v) > 0.55f) {
            f.state = Fly::Dead, f.t = 0, f.hp = 0, f.prey = -1, f.v = hand.v * 0.25f;
            fluids.spray(f.p, {0, 0.6f, 0}, 0.35f, 0.9f, 14, 0.0006f, 0, -1), fx.play(Snd::Squish, f.p, 0.22f, 1.9f), fx.haptic(0.12f, 0);
            return;
        }
        f.state = Fly::Flee, f.t = why.range(1.5f, 3), f.prey = -1, f.v = normalize(f.p - hand.p + vec3{0, 0.004f, 0}) * 0.9f;
    }
    if (hand.there && length(hand.p - f.p) < 0.05f && length(hand.v) > 0.25f && f.state != Fly::Flee) f.state = Fly::Flee, f.t = why.range(1, 2.5f), f.prey = -1;
    if (f.state == Fly::Roam || f.state == Fly::Flee) {
        f.wing = 1;
        if (length(f.goal - f.p) < 0.03f || why.builds(dt * 0.8f)) f.goal = {why.range(lo.x, hi.x), why.range(0.03f, std::min(hi.y, 0.35f)), why.range(lo.z, hi.z)};
        if (f.prey >= 0) {
            Actor* a = find(f.prey);
            if (!a || a->held) f.prey = -1;
            else if (f.detour <= 0) f.goal = restToWorld(*a, f.perch);
        }
        f.detour = std::max(0.f, f.detour - dt);
        vec3 want = normalize(f.goal - f.p) * (f.state == Fly::Flee ? 1.1f : 0.55f);
        want += vec3{noise1(time * 5, uint32_t(f.size * 65536)), noise1(time * 6, uint32_t(f.size * 65536) + 1), noise1(time * 5, uint32_t(f.size * 65536) + 2)} * 0.45f;
        f.v = approach(f.v, want, 7, dt);
        const vec3 from = f.p;
        f.p += f.v * dt;
        // glass, walls and lids stop it
        static thread_local std::vector<int> round;
        round.clear(), phys.near((from + f.p) * 0.5f, 0.5f * length(f.p - from) + 0.004f, [&](int i) { round.push_back(i); });
        for (int i : round) {
            const phys::Static& w = phys.statics[size_t(i)];
            if (!w.on) continue;
            const vec3 h = w.h + vec3{0.0022f, 0.0022f, 0.0022f};
            auto in = [&](vec3 p) { const vec3 q = p - w.c; return vec3{dot(q, w.r.c[0]), dot(q, w.r.c[1]), dot(q, w.r.c[2])}; };
            const vec3 p = in(from), q = in(f.p), d = q - p;
            float t0 = 0, t1 = 1;
            int axis = -1;
            bool miss = false;
            for (int k = 0; k < 3 && !miss; k++) {
                const float pk = k == 0 ? p.x : k == 1 ? p.y : p.z, dk = k == 0 ? d.x : k == 1 ? d.y : d.z, hk = k == 0 ? h.x : k == 1 ? h.y : h.z;
                if (std::fabs(dk) < 1e-9f) { miss = std::fabs(pk) > hk; continue; }
                const float a0 = (-sgn(dk) * hk - pk) / dk, a1 = (sgn(dk) * hk - pk) / dk;
                if (a0 > t0) t0 = a0, axis = k;
                t1 = std::min(t1, a1), miss = t0 > t1;
            }
            if (miss || (axis < 0 && t0 <= 0 && t1 <= 0)) continue;
            if (axis < 0) {                                          // it touches the pane: away from it, on the side it is on
                const float over[3] = {h.x - std::fabs(p.x), h.y - std::fabs(p.y), h.z - std::fabs(p.z)}, at[3] = {p.x, p.y, p.z};
                const int k = over[0] <= over[1] && over[0] <= over[2] ? 0 : over[1] <= over[2] ? 1 : 2;
                f.p = from + w.r.c[size_t(k)] * ((at[k] < 0 ? -1.f : 1.f) * (over[k] + 1e-4f));
                continue;
            }
            const vec3 n = w.r.c[size_t(axis)] * -sgn(axis == 0 ? d.x : axis == 1 ? d.y : d.z);
            f.p = from + (f.p - from) * std::max(t0 - 0.02f, 0.f), f.v -= n * (1.4f * dot(f.v, n));
            // along the pane and up, looking for a way round
            f.detour = why.range(0.5f, 1.4f), f.goal = f.p + n * 0.05f + vec3{why.range(-0.15f, 0.15f), why.range(0.0f, 0.16f), why.range(-0.10f, 0.10f)};
        }
        f.p = vmin(vmax(f.p, lo), hi);
        if (site == HOME && houseOf(f.p) != houseOf(from)) if (const Cage& c = cageAt(houseOf(f.p) >= 0 ? f.p : from); !c.door && !c.window) f.p = from, f.v *= -0.5f;      // squeezed into a corner: shut is shut
        if (len2(f.v) > 1e-4f) f.q = slerp(f.q, fromTo({0, 0, 1}, normalize(vec3{f.v.x, f.v.y * 0.4f, f.v.z})), 1 - std::exp(-12 * dt));
        if (f.state == Fly::Flee) {
            if (f.t > 0) return;
            if (f.full && (site != HOME || houseOf(f.p) < 0)) { f.t = 1e9f; return; }                      // has had enough and goes home
            f.state = Fly::Roam, f.t = f.full ? why.range(40, 90) : why.range(0.5f, 2.5f), f.full = false, f.sips = 0;
            return;
        }
        if (f.prey >= 0 && length(f.goal - f.p) < 0.006f) f.state = Fly::Peck, f.t = why.range(3, 10), f.wing = 0;
        if (f.t <= 0 && f.prey < 0 && !actors.empty()) {
            // open wounds and the helpless draw them
            float best = 0;
            for (auto& a : actors) {
                if (a->held || a->place == AT_BOX) continue;
                if (site == HOME && houseOf(foot(*a)) != houseOf(f.p)) { const Cage& c = cageAt(houseOf(f.p) >= 0 ? f.p : foot(*a)); if (!c.door && !c.window) continue; }     // shut is shut
                float s = a->e.mind.why.range(0, 1) + 2.2f * sat(a->e.bleeding() * 3) + (a->lying ? 0.6f : 0.f) + 0.8f * a->e.rot + (a->e.dead ? 0.8f : 0.f) + 0.5f * a->e.damage() * 4 - 1.2f * length(foot(*a) - f.p);
                if (s > best) best = s, f.prey = a->e.id;
            }
            if (Actor* a = f.prey >= 0 ? find(f.prey) : nullptr) {
                f.perch = {why.range(-13, 13), why.range(44, 68), 8.6f};
                float worst = 0.05f;
                for (const Nick& n : a->e.nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.5f && n.bleed + 0.1f > worst) worst = n.bleed + 0.1f, f.perch = n.c * 1.03f;
                for (const Wound& w : a->e.wound) if (w.on() && w.healed < 0.5f && why.due(0.6f)) f.perch = a->e.centre() + w.n * (w.d - dot(w.n, a->e.centre()) + 0.5f);
                if (why.due(0.3f)) f.perch = {why.range(-13, 13), 70.8f, why.range(-6, 6)};
            }
            f.t = 3;
        }
        return;
    }
    if (f.state == Fly::Peck) {
        Actor* a = f.prey >= 0 ? find(f.prey) : nullptr;
        if (!a || a->held || f.t <= 0) { f.state = Fly::Roam, f.t = why.range(1, 4), f.prey = -1; return; }
        f.p = restToWorld(*a, f.perch);
        f.v = {};
        vec3 n = f.perch.y > 70 ? vec3{0, 1, 0} : std::fabs(f.perch.x) > 14 ? vec3{sgn(f.perch.x), 0, 0} : vec3{0, 0, 1};
        vec3 up = body::dirWorld(a->g, n);
        f.q = slerp(f.q, fromTo({0, 1, 0}, up), 1 - std::exp(-10 * dt));
        f.wing = 0;
        if (why.builds(dt * 1.1f)) {
            if (!a->e.dead) feel(*a, S_FLY_PECK, 0.5f + 0.4f * why.range(0, 1), -1, f.p, P_FACE);
            if (why.due(0.45f)) {
                // it eats what it finds: skin, then what lies beneath
                vec3 r = f.perch;
                r.y = std::min(r.y, 70.f), r.z = clampf(r.z, -8, 8), r.x = clampf(r.x, -15, 15);
                if (a->e.gouge(r, why.range(0.55f, 0.95f), true)) { if (a->tile < 0) a->tile = tiles->take(a->e.id, fx); refit(*a); }
                fx.play(Snd::Squish, f.p, 0.14f, 1.9f);
                if (f.ill && !a->e.dead && a->e.health.load[plague::Wing] <= 0 && why.due(0.30f * (1.2f - a->e.mind.phys[IMMUNITY]))) dose(*a, plague::Wing, 1.2f), feel(*a, S_VIRUS, 0.4f);
                if (++f.sips >= 2) { f.full = true, f.state = Fly::Flee, f.t = 2.5f, f.prey = -1, f.goal = f.p + vec3{why.range(-0.3f, 0.3f), 0.3f, why.range(-0.3f, 0.1f)}; return; }
            }
            if (a->e.hands() && !a->e.dead && a->guide.kind == Guide::None && why.due(0.55f + a->e.mind.emo[ANGER]) && !(a->will.busy && a->will.now.deed == will::D_FIGHT)) a->think = std::min(a->think, 0.15f);
        }
    }
}

// --------------------------------------------------------------------------------------------------- one step
void Stage::tick(float dt, const Hand& hand, Fx& fx, const std::function<Mouth(int)>& level) {
    if (!fluids.skin) fluids.skin = [this](int id, vec3 rest, vec3& n) {
        if (const Actor* a = find(id)) { n = body::dirWorld(a->g, n); return restToWorld(*a, rest); }
        n = {};
        return vec3{};
    };
    if (!fluids.form) fluids.form = [this](int body, Form& f) {
        for (const Bit& b : bits) if (b.body == body && b.s.kind == 0) { f = {b.s.wound.data(), b.s.nick.data(), b.s.lo, (b.s.hi - b.s.lo) * 0.5f}; return true; }
        return false;
    };
    if (!fluids.vein) fluids.vein = [this](int owner, float ml) {
        if (Actor* a = find(owner)) return a->e.drain(ml);
        if (Bit* b = bit(owner)) { const float all = std::max(b->s.volume, 0.002f) * rules::BLOOD_ML, got = std::min(ml, all * b->wet); b->wet -= got / all; return got; }
        return 0.f;
    };
    boltT = std::max(0.f, boltT - dt);
    time += dt;
    if (heads == &ownHeads) heads->fill(dt);
    for (auto& a : actors) heads->next += claims(*a);
    {
        if (!why.ready()) why.born(uint64_t(site + 1) * 7919 + uint64_t(day));
        why.state({}, 0, float(time));
    }
    const size_t heard = fx.sounds.size();
    harm_ = std::max(0.f, harm_ - dt / 9);
    threat_ = hand.there && (hand.tool == 1 || hand.tool == 3 || length(hand.v) > 0.75f || harm_ > 0.3f);
    quiet_ = std::max(0.f, quiet_ - dt);
    {
        // whom is he looking at? It is heard; the others murmur
        const vec3 ax = normalize(lens - eye);
        float best = 0.55f * 6 + 2;
        int id = -1, crowd = 0;
        for (auto& a : actors) {
            if (a->hidden || a->e.dead) continue;
            crowd++;
            const vec3 v = shoulder(*a) - eye;
            const float d = length(v), s = a->held ? -1 : std::acos(clampf(dot(v, ax) / std::max(d, 1e-4f), -1, 1)) * 6 + 0.8f * d - (a->e.id == focus ? 0.22f : 0.f);
            if (s < best) best = s, id = a->e.id;
        }
        focus = id;
        chatter_ = std::min(2.f, chatter_ + dt / (crowd > 5 ? 0.6f : crowd > 2 ? 1.3f : 3.5f));
    }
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
    lived_ += dt;
    if (dayWas_ != day) dayWas_ = day, dayT_ = 0;
    dayT_ += dt, handSeen_ = hand.there, handAt_ = hand.p;
    for (float& t : lately_) t = std::max(0.f, t - dt);
    for (size_t i = 0; i < answers_.size();) {
        answers_[i].t -= dt;
        if (answers_[i].t <= 0) {
            Answer k = answers_[i];
            answers_[i] = answers_.back(), answers_.pop_back();
            if (Actor* a = find(k.who); a && !a->e.dead && a->e.mind.phys[AWAKE] > 0.3f && !a->held) {
                // an answer waits until there is silence; after a while it is too late for it
                a->breath = 0;
                if (hasFloor(*a, 1)) {
                    Actor* o = k.odd >= 0 && k.to >= 0 ? find(k.to) : nullptr;
                    if (o && !o->e.dead) { if (a->talking < 0) takeUp(*a, *o, answer(*a, *o, k.topic, k.odd), fx); }
                    else if (k.odd < 0) say(*a, k.topic, k.force, fx, k.to);
                }
                else if (k.late < 3.5f) k.t = 0.15f, k.late += 0.15f, answers_.push_back(k);
            }
        } else i++;
    }
    // ---- the conveyor starts and stops gently
    if (belt >= 0 && site == FACTORY) phys.statics[size_t(belt)].surfaceVel = vec3{0.8f, 0, 0.6f} * beltSpeed;
    hand_ = hand;
    if (site == HOME) {
        for (int h = 0; h < 2; h++) {
            Cage& c = cages[h];
            if ((h ? second.w > 0 : true) && doorStatic_[h] >= 0) phys.statics[size_t(doorStatic_[h])].on = !c.door, phys.statics[size_t(roofStatic_[h])].on = !c.window;
            c.doorA = approach(c.doorA, c.door ? 1.f : 0.f, 6, dt), c.windowA = approach(c.windowA, c.window ? 1.f : 0.f, 6, dt), c.clothA = approach(c.clothA, c.cloth ? 1.f : 0.f, 7, dt);
        }
        for (int& o : cage.owner) if (o >= 0) if (Actor* k = find(o); !k || k->e.dead || storeyOf(foot(*k)) < 0) o = -1;
        for (int h = 0; h < 2; h++) {
            if (int& o = cages[h].hoarder; o >= 0) if (Actor* k = find(o); !k || k->e.dead || !feeders[h].there || length(foot(*k) - feeders[h].at) > 0.16f) o = -1;
            feeders[h].wait = std::max(0.f, feeders[h].wait - dt);
        }
    }
    belongings(dt);
    podTick(dt, fx);
    if (site == HOME && houseBody_ >= 0) { Body& k = phys.bodies[size_t(houseBody_)]; if (len2(shakeTo) + len2(shakeP) > 0) k.target = vec3{0, plan().h() * 0.5f, 0} + shakeTo, k.wake(); }
    fluids.wind = [this](vec3 p) { return airAt(p); };
    phys.windy = this, phys.wind = [](const void* s, vec3 p) { return static_cast<const Stage*>(s)->airAt(p); };
    phys.advance(dt);
    if (site == HOME) shaking(dt, fx);
    vessels(dt);
    for (auto& a : actors) transform(*a);
    impacts(fx);

    targets_.clear();
    for (auto& a : actors) targets_.push_back({a->e.id, a->tile, boxOf(*a), a->e.lo, &a->e});
    underfoot(), weather(dt, fx), fluids.world = &phys, fluids.advance(dt, targets_), fluids.run(dt), drying(dt), airs(dt, fx), contagion(dt, fx), ringing(dt, fx), crewing(dt, fx), muster(dt, fx), turfAnswers(dt, fx), outlaws(dt, fx), joined(dt, fx), yearning(dt, fx);
    for (const Fluids::Landing& l : fluids.landed) {
        if (l.target < 0 && din_ < 1.5f && why.due(0.06f)) din_ += 0.7f, fx.play(Snd::Drip, l.p, 0.07f, rng.range(0.85f, 1.25f));
        if (l.owner == Fluids::JET && l.target >= 0) if (Actor* a = find(l.target)) doused(*a, l, fx);
        if (l.target >= 0 && l.kind == 0)
            if (Actor* a = find(l.target)) {
                if (a->tile < 0) a->tile = tiles->take(a->e.id, fx);
                if (lived_ - a->splashed > 2 && why.due(0.12f)) a->splashed = float(lived_), feel(*a, S_BLOOD_ON_ME, 0.6f, -1, l.p);
            }
    }

    for (size_t i = 0; i < actors.size(); i++) {
        Actor& a = *actors[i];
        Eraser& e = a.e;
        Body& b = phys.bodies[size_t(a.body)];
        b.friction = (a.tugT -= dt) > 0 ? 0.03f : Body{}.friction;
        const bool packed = a.place == AT_BOX && a.slot >= 0 && !a.held;                       // lies in its place between the others
        bool sup = phys.supported(a.body) || b.asleep || a.guide.kind != Guide::None || (packed && length(b.p - b.target) < 0.015f);
        a.airT = sup || a.held ? 0 : a.airT + dt;
        a.air = a.airT > 0.07f;
        bool wasLying = a.lying;
        a.lying = !a.held && !a.air && !packed && a.guide.kind == Guide::None && a.upAxis.y < 0.55f;
        if (a.lying && !wasLying && !e.dead && a.guide.kind == Guide::None && a.gait.kind != Gait::Lower && !(a.will.busy && a.order.left > 0 && a.order.act == Act::Crawl)) feel(a, S_TOPPLED, (a.place == AT_HOME ? 0.25f : a.bolted ? 0.3f : 0.55f) * (corners(a) ? 0.6f : 1.2f), a.struckT > 0 ? a.struckBy : -1, foot(a));
        a.thrown = std::max(0.f, a.thrown - dt);
        if (!e.dead) perceive(a, dt, hand, fx);
        Context c = e.context(a.place);
        c.dt = dt, c.held = a.held, c.lying = a.lying, c.watched = hand.there || a.held, c.day = day;
        c.now = now(), c.spot = a.spotNow;
        c.dirt = filthAt(foot(a)), c.dark = a.e.sees() ? dark : 1.f, c.company = float(actors.size() - 1);
        c.asleep = a.will.nap > 0 && a.lying;
        // a room with a door of one's own, or at least a cloth between oneself and the giant
        bool own = site == HOME && ((cage.owner[0] == e.id && plan().room(foot(a)) == 1) || (cage.owner[1] == e.id && plan().room(foot(a)) == 2));
        c.privacy = site != HOME ? 0.f : (own ? 0.75f : 0.f) + (cageAt(foot(a)).cloth ? (own ? 0.25f : 0.5f) : 0.f);
        c.handDistance = a.held ? 0 : hand.there ? length(hand.p - (foot(a) + a.upAxis * 0.045f)) : 10, c.handPos = hand.p, c.handThreat = menaced(a);
        if (!e.dead) e.mind.tick(c);
        e.innards(dt);
        if (e.struck) opened(a);
        if (e.organs.works(anat::O_BALANCE) < 0.9f) a.a.dizzy = std::max(a.a.dizzy, 0.9f * (1 - e.organs.works(anat::O_BALANCE)));
        cosy(a, dt, fx), society(a, dt, fx), laws(a, dt, fx);
        if (a.body < 0) continue;
        gait(a, dt, fx);
        a.struckT = std::max(0.f, a.struckT - dt);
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
        in.dt = dt, in.eye = eye, in.held = a.held, in.lying = a.lying, in.airborne = a.air && !a.held && a.gait.kind != Gait::Air, in.boxed = a.place == AT_BOX;
        in.hand = hand.there ? hand.p : eye;
        float hd = c.handDistance;
        in.handNear = a.held ? 1.f : menaced(a) ? sat(1.25f - hd / 0.16f) : 0;
        in.vel = b.v;
        in.stretch = a.stretch + a.gait.spring, in.stride = a.gait.swing, in.neckY = a.neckY, in.neck = a.neck;
        in.sleeveTug = a.tug;
        in.order = a.order, in.talking = a.speaking > 0, in.place = a.place;
        in.quietTime = c.asleep;
        if (Thing* t = a.item >= 0 ? thing(a.item) : nullptr; t && t->holder == e.id) in.armed = t->side;
        vec3 ha = b.h;
        mat3 br = toMat(b.q);
        in.floor = a.held || a.air ? -1e9f : b.p.y - std::fabs(br.c[0].y) * ha.x - std::fabs(br.c[1].y) * ha.y - std::fabs(br.c[2].y) * ha.z;
        // attention: the focus of the mind decides where the eyes go
        const Traffic::Episode& fo = e.mind.traffic.focus();
        in.look = eye, in.lookPull = 0.35f;
        if (fo.ev.type != S_NONE && len2(fo.ev.where) > 0) in.look = fo.ev.where, in.lookPull = 0.75f;
        if (hand.there && hd < 0.25f) in.look = a.held ? eye : hand.p, in.lookPull = 0.85f;
        if (a.foe >= 0) if (Actor* o = find(a.foe)) in.look = restToWorld(*o, {0, 56, 8}), in.lookPull = 0.8f;
        if (e.mind.need[N_SHIPPING] > 0.5f && in.lookPull < 0.5f && e.mind.emo[HOPE] > 0.3f) in.look = foot(a) + exitDir * 0.5f, in.lookPull = 0.45f;
        if (a.regardT > 0) in.look = a.regard, in.lookPull = 0.75f;
        if (a.order.left > 0 && a.order.act != Act::Punch && a.order.act != Act::Climb && a.order.act != Act::Crawl && a.regardT <= 0) in.look = a.order.target, in.lookPull = std::max(in.lookPull, 0.6f);
        // what stands about it: neither hand nor head may enter
        phys::Box around[13];
        if (a.place != AT_BOX && !a.hidden) {
            const vec3 mid = b.p;
            for (auto& o : actors) {
                if (o.get() == &a || o->hidden || in.nears >= 9) continue;
                const phys::Box x = boxOf(*o);
                if (len2(x.c - mid) < 0.092f * 0.092f) around[in.nears++] = x;
            }
            phys.near(mid, 0.034f, [&](int i) {
                const phys::Static& w = phys.statics[size_t(i)];
                if (in.nears >= 13 || !w.on || w.h.y < 0.004f) return;
                const vec3 q = mid - w.c, l{dot(q, w.r.c[0]), dot(q, w.r.c[1]), dot(q, w.r.c[2])}, d = vmax(vabs(l) - w.h, vec3{});
                if (len2(d) < 0.034f * 0.034f) around[in.nears++] = {w.c, w.r, w.h};
            });
            in.near = around;
        }
        mood(a, in);
        a.a.mouth = level ? level(e.id) : Mouth{}, a.a.voiceLevel = a.a.mouth.level;
        a.a.update(e, a.g, in);
        const bool fast = a.pinned && a.bind == 1 && a.pinT > 0;
        a.a.finish(e, a.g, a.arms, fast ? a.nail : nullptr, a.nailed);
        if (a.a.say != Voice::None && !e.dead && (a.talking < 0 || a.a.sayForce > 0.62f)) {
            // a sentence is only broken off by something that hurts
            float f = a.a.sayForce;
            bool words = a.a.about != Topic::Count && a.e.mind.why.due(a.a.words);
            if (hasFloor(a, words ? 1 : a.a.say == Voice::Scream || a.a.say == Voice::Death ? 3 : a.a.say == Voice::Yelp ? 2 : 0) && mayTalk(a, words ? a.a.about : Topic::Count, f)) {
                if (words) say(a, a.a.about, f, fx);
                else cry(a, a.a.say, f, fx);
                if (a.a.say == Voice::Scream && f > 0.6f) tell(S_SCREAM, foot(a), 0.6f, 0.5f * f, e.id, e.id);
            }
        }
        agony(a, dt, fx), shame(a, dt, fx), oaths(a, dt, fx), aware(a, dt, fx);
        speech(a, dt, fx);
        a.speaking = std::max(0.f, a.speaking - dt);
        a.a.say = Voice::None, a.a.sayForce = 0;
        a.tug = std::max(0.f, a.tug - dt * 3);
    }
    dialogue(dt, fx), serverTick(dt, fx), roam(dt, fx), hunting(dt, fx), counselling(dt, fx), community(dt, fx), storming(dt, fx), address(dt, fx), repartee(dt, fx), tidingsTick(dt);
    for (Bit& b : bits) {
        b.wet = std::max(0.f, b.wet - dt * 0.02f);
        // nothing stays lying on top of somebody who sways and bends: it slides off
        if (b.held || b.body < 0) continue;
        Body& k = phys.bodies[size_t(b.body)];
        for (auto& a : actors) {
            const Body& u = phys.bodies[size_t(a->body)];
            vec3 d = k.p - u.p;
            const float up = d.y;
            d.y = 0;
            if (up < 0.012f || up > 0.075f || length(d) > 0.034f) continue;
            const vec3 to = length(d) > 0.002f ? normalize(d) : normalize(vec3{std::sin(float(b.id)), 0, std::cos(float(b.id))});
            k.impulse(to * (k.invM > 0 ? 7.f * dt / k.invM : 0.f), k.p + vec3{0, 0.004f, 0});
        }
    }
    for (Fly& f : flies) flyTick(f, dt, hand, fx);
    std::erase_if(flies, [](const Fly& f) { return f.t > 1e8f; });
    std::erase_if(crumbs, [](const Crumbs& c) { return c.ml <= 0.02f; });
    // flies come where things are filthy
    nextFly_ -= dt;
    if (nextFly_ <= 0) {
        nextFly_ = why.range(2, 6.5f);
        float filth = age;
        for (const Patch& p : fluids.patches) filth += 0.8f * p.bloody() + 0.3f * p.dirty();
        for (auto& a : actors) filth += a->e.dead ? 0.1f : 0.02f * a->e.rot;
        int cap = site == PIT ? 5 + int(17 * sat(filth)) : site == FACTORY ? int(13 * sat(filth - 0.10f)) : int(11 * sat(filth - 0.25f));
        if (int(flies.size()) < cap) {
            Fly f;
            f.p = {why.due(0.5f) ? lo.x : hi.x, 0.25f, why.range(lo.z, 0)};
            f.t = why.range(0.5f, 3), f.size = why.range(0.85f, 1.15f), f.hp = why.range(0.7f, 1.1f);
            f.goal = {0, 0.1f, -0.2f}, f.ill = why.due(site == PIT ? 0.09f : 0.05f), f.germ = f.ill ? int(plague::Wing) : -1;
            flies.push_back(f);
        }
    }
    thin(dt, heard, fx);
}
// However many of them go at each other, the ear takes in only so many blows at a time: the loud ones go first, the rest is part of them.
void Stage::thin(float dt, size_t from, Fx& fx) {
    auto blow = [](Snd s) {
        switch (s) {
            case Snd::Thud: case Snd::Slap: case Snd::Punch: case Snd::Fall: case Snd::BodyFall: case Snd::Clank: case Snd::Knock: case Snd::Guard: return true;
            default: return false;
        }
    };
    din_ = std::max(0.f, din_ - 16 * dt);
    // (the words and everything else stay where they are)
    std::vector<size_t> at;
    for (size_t i = from; i < fx.sounds.size(); i++) if (blow(fx.sounds[i].id)) at.push_back(i);
    std::vector<SoundReq> loud;
    for (size_t i : at) loud.push_back(fx.sounds[i]);
    std::stable_sort(loud.begin(), loud.end(), [](const SoundReq& a, const SoundReq& b) { return a.gain > b.gain; });
    for (size_t i = 0; i < at.size(); i++) fx.sounds[at[i]] = loud[i];
    for (size_t i = from; i < fx.sounds.size();) {
        const SoundReq& q = fx.sounds[i];
        if (!blow(q.id)) { i++; continue; }
        if (din_ >= (q.gain < 0.12f ? 2.f : q.gain < 0.4f ? 4.f : 5.f)) { fx.sounds.erase(fx.sounds.begin() + long(i)); continue; }
        din_ += 1, i++;
    }
}

Stage::Pick Stage::pick(vec3 o, vec3 d, float slack, const std::function<bool(vec3)>& ok) const {
    Pick best;
    auto test = [&](const phys::Box& b0, int kind, int id, float bias) {
        phys::Box b = b0;
        b.h += vec3{slack, slack, slack};
        float t = phys::rayBox(o, d, b);
        if (t >= 0 && t + bias < best.t && (!ok || ok(o + d * t))) best = {kind, id, t + bias, o + d * t};
    };
    for (auto& a : actors) test(boxOf(*a), 1, a->e.id, 0);
    for (const Bit& b : bits)
        if (b.body >= 0) test({phys.bodies[size_t(b.body)].p, toMat(phys.bodies[size_t(b.body)].q), vmax(phys.bodies[size_t(b.body)].h, vec3{0.004f, 0.004f, 0.004f})}, 2, b.id, 0.004f);
    for (const Thing& t : things)
        if (t.body >= 0) { const Body& b = phys.bodies[size_t(t.body)]; test({b.p, toMat(b.q), vmax(b.h, vec3{0.005f, 0.005f, 0.005f})}, 10, t.id, t.holder >= 0 ? -0.006f : 0.f); }
    for (const Loose& l : loose)
        if (l.body >= 0) test({phys.bodies[size_t(l.body)].p, toMat(phys.bodies[size_t(l.body)].q), phys.bodies[size_t(l.body)].h}, 3, l.id, 0.002f);
    return best;
}

void Stage::pass(int kind, int id, Stage& to, vec3 d) {
    auto over = [&](auto& from, auto& into) {
        for (size_t i = 0; i < from.size(); i++) {
            if (from[i].id != id) continue;
            auto k = from[i];
            if (k.body >= 0) {
                phys::Body b = phys.bodies[size_t(k.body)];
                removeBody(from[i].body);
                b.p += d, b.p0 += d, b.target += d, k.body = to.phys.add(b);
            }
            from.erase(from.begin() + long(i)), into.push_back(std::move(k));
            return;
        }
    };
    if (kind == 2) over(bits, to.bits);
    else if (kind == 3) over(loose, to.loose);
    else if (kind == 10) over(things, to.things);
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
        for (int k = 0; k < rules::LIFE_SPEED && !(k && a->e.dead); k++) a->e.night(a->place, filth, w, b, int(actors.size()) - 1);      // their week is his day
        a->order = {}, a->foe = -1, a->talked = 0, a->gossip = {}, a->marks = 0;
        a->bladder = 0, a->belly *= 0.3f;
        a->e.mind.hunger += 6, a->e.mind.eat(9 * (w + b));           // what it found in the night has to last
        if (nestOf(*a)) a->e.life = std::min(a->e.life + 2.f, rules::LIFE_MAX), a->e.healthy = std::min(a->e.healthy + 2.f, rules::HEALTHY_MAX);      // sleeps well, lives longer
        refit(*a);
    }
    tiesNight(), outlawsNight(), needsNight(), dearNight(), hearsayNight();
    for (auto& a : actors) ponders(*a);
    familyNight();
    if (Fx quiet; site == HOME) roamNight(quiet);
    eatenWhite.clear(), eatenBlack.clear(), eatenJunk.clear();
    for (Bit& b : bits) b.days += 1, b.s.rot = sat(b.s.rot + 0.09f), b.wet = 0;
    fluids.night(site == PIT ? 0.0f : 0.01f);
    flies.clear();
}

// ------------------------------------------------------------------------------------------------- drawing
void Stage::draw(SceneView& v) {
    fluids.world = &phys, fluids.look(targets_); vec3 down{0, -1, 0};      // taken up again, it may be drawn before the first step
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
        if (a.lantern > 0 && a.dying > 0) {                        // light wanders over it, and sparks rise from it
            d.g.flags |= 64u;
            const vec3 mid = b.c;
            const float on = sat(a.lantern * 0.8f) * sat(a.dying);
            for (int i = 0; i < 16; i++) {
                const float ph = float(i) * 0.618f + a.g.seed * 7, life = std::fmod(v.time * 0.16f + ph, 1.f), w = ph * 6.283f + v.time * (0.5f + 0.2f * float(i % 3)), rr = 0.020f + 0.012f * float(i % 4) * 0.5f + 0.010f * life;
                const vec3 q = mid + vec3{std::cos(w) * rr, -0.030f + 0.105f * life, std::sin(w) * rr};
                const float r = on * std::sin(life * PI) * (0.00028f + 0.00022f * float(i % 3));
                if (r > 0.00004f) v.strands.push_back({q, r, q + vec3{0, r * 2.5f, 0}, r * 0.4f, 4, float(i)});
            }
        }
        const float flat = 1 - a.squash, wide = 1 / std::sqrt(std::max(flat, 0.12f)), ground = b.c.y - (std::fabs(b.r.c[0].y) * b.h.x + std::fabs(b.r.c[1].y) * b.h.y + std::fabs(b.r.c[2].y) * b.h.z);
        const vec3 centre = b.c;
        auto flatten = [&](vec3 p) { return vec3{centre.x + (p.x - centre.x) * wide, ground + (p.y - ground) * flat, centre.z + (p.z - centre.z) * wide}; };
        if (a.squash > 0) {                                        // pushed together from above, whichever way it lies; the rubber goes sideways
            for (vec3* r : {&d.g.r0, &d.g.r1, &d.g.r2}) *r = {r->x * wide, r->y * flat, r->z * wide};
            const vec3 t = flatten({a.g.tx, a.g.ty, a.g.tz});
            d.g.tx = t.x, d.g.ty = t.y, d.g.tz = t.z;
            const int up = std::fabs(b.r.c[0].y) > 0.7f ? 0 : std::fabs(b.r.c[1].y) > 0.7f ? 1 : 2;
            (up == 0 ? b.h.x : up == 1 ? b.h.y : b.h.z) *= flat, b.c = flatten(b.c);
        }
        d.box = boxGpu(b);
        int idx = int(v.erasers.size());
        v.erasers.push_back(d);
        for (int s = 0; s < 2; s++) if (a.e.arm[size_t(s)].cut > 0.02f) {
            v.arms.push_back({a.arms[s], idx});
            ArmGpu& g = v.arms.back().g;
            if (a.squash > 0) g.s = flatten(g.s), g.e = flatten(g.e), g.w = flatten(g.w);
        }
        if (a.tile >= 0) v.tileFlow.push_back({a.tile, body::dirLocal(a.g, down), a.g.seed});
        for (const Band& k : a.e.band) if (k.on()) {               // strips of sleeve tied round it
            EraserDraw q = d;
            q.showBody = q.showFace = false, q.showSleeve = true, q.filmTile = -1, q.g.flags |= 32u, q.g.seed += 0.13f + k.y * 0.01f;
            q.g.def0 = {k.y - 0.5f * k.h, k.h, k.tilt, 0}, q.g.rim = {0, 0, k.soak, 0};
            q.g.sleeve = {0, k.y - 0.5f * k.h < 42 + a.e.sleeve.shift && !a.e.naked() ? a.e.sleeve.loose + 1.1f : 0.35f, 0.12f, float(k.pattern)}, q.g.sleeveB = {0.35f, 0.10f + 0.03f * k.days, 0.2f * k.soak, 0};
            v.erasers.push_back(q);
        }
    }
    for (Bit& b : bits) {
        const Body k = phys.seen(phys.bodies[size_t(b.body)]);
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
        const Body k = phys.seen(phys.bodies[size_t(l.body)]);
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
    fluids.threads(v.strands), fluids.clouds(v.puffs);
    fluids.beads(v.strands);
    for (const Splat& s : fluids.splats) v.splats.push_back(s);
}
