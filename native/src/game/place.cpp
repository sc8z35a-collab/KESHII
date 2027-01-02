// The world he walks through, as far as it is hard, and the man who walks.
#include "game/place.h"
#include "render/world.h"

#include <array>

using phys::Static;

int siteAt(vec3 p, int was) {
    const float e = was == FACTORY || was == PIT ? 0.12f : -0.02f;
    if (p.x < HALL_LO.x - e || p.x > HALL_HI.x + e || p.z < HALL_LO.z - e || p.z > HALL_HI.z + e || p.y > HALL_HI.y + e) return HOME;
    return p.y < HALL_Y - (was == PIT ? -0.10f : was == FACTORY ? 0.10f : 0.f) ? PIT : FACTORY;
}

static Static solid(const world::Solid& q, vec3 origin) {
    static constexpr phys::Material MAT[8] = {phys::M_CONCRETE, phys::M_CONCRETE, phys::M_CONCRETE, phys::M_WOOD, phys::M_MAT, phys::M_METAL, phys::M_PLASTIC, phys::M_METAL};
    Static s;
    s.c = q.c - origin, s.r = q.r, s.h = q.h, s.mat = MAT[q.kind & 7], s.id = q.kind == world::FLOOR ? ST_FLOOR : ST_WALL, s.ground = true;
    if (q.kind == world::SOFT) s.friction = 0.9f, s.restitution = 0.05f;
    return s;
}
static float tall(const Static& s) { return std::fabs(s.r.c[0].y) * s.h.x + std::fabs(s.r.c[1].y) * s.h.y + std::fabs(s.r.c[2].y) * s.h.z; }

std::vector<Static> scenery(int site) {
    std::vector<Static> v;
    auto add = [&](world::Sector k, auto&& wanted) {
        for (const world::Solid& q : world::place(k).solids) if (Static s = solid(q, ORIGIN[site]); wanted(s, s.c.y - tall(s), s.c.y + tall(s))) v.push_back(s);
    };
    if (site == HOME) {
        // the top of the table is the stage's own
        add(world::FLAT, [](const Static& s, float, float) { return length(s.c - vec3{0, -0.14f, 0}) > 0.03f; });
        add(world::TOWN, [](const Static&, float, float) { return true; });
        add(world::PLANT, [](const Static& s, float, float) { return s.c.z + ORIGIN[HOME].z > HALL_HI.z - 0.6f; });
    } else if (site == FACTORY)
        // the plate of the bench is the stage's own as well
        add(world::PLANT, [](const Static& s, float, float hi) { return hi > HALL_Y - ORIGIN[FACTORY].y - 0.8f && !(std::fabs(hi) < 0.02f && std::fabs(s.c.x) < 0.9f && std::fabs(s.c.z) < 0.6f); });
    else
        add(world::PLANT, [](const Static& s, float lo, float hi) { return lo < HALL_Y - ORIGIN[PIT].y + 0.4f && !(std::fabs(hi) < 0.03f && std::fabs(s.c.x) < 0.9f && std::fabs(s.c.z) < 0.7f); });
    if (v.empty()) {                                       // a rehearsal without a world: a bare floor to fall on
        Static f;
        f.c = {0, site == HOME ? -0.945f : site == FACTORY ? HALL_Y - ORIGIN[FACTORY].y - 0.1f : CELLAR_Y - ORIGIN[PIT].y - 0.1f, 0}, f.h = {3, 0.1f, 3}, f.mat = phys::M_CONCRETE, f.id = ST_FLOOR, f.ground = true;
        v.push_back(f);
    }
    return v;
}

// The ground of the town was laid in large plates, right over the cellar of the works and the stairs that lead down to it: there it is cut open.
static void plate(std::vector<Static>& to, Static s, size_t from = 0) {
    static constexpr float HOLE[2][4] = {{-94.60f, -86.40f, -43.40f, -38.20f}, {-94.50f, -89.90f, -38.20f, -35.40f}};      // x, z: the cellar; the stairs and the passage
    const bool flat = s.id == ST_FLOOR && std::max({std::fabs(s.r.c[0].x), std::fabs(s.r.c[1].x), std::fabs(s.r.c[2].x)}) > 0.9999f && std::max({std::fabs(s.r.c[0].y), std::fabs(s.r.c[1].y), std::fabs(s.r.c[2].y)}) > 0.9999f;
    if (flat && !from) {
        vec3 e;
        for (int j = 0; j < 3; j++) e += vec3{std::fabs(s.r.c[j].x), std::fabs(s.r.c[j].y), std::fabs(s.r.c[j].z)} * s.h[j];
        s.h = e, s.r = {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    }
    const bool low = s.c.y - s.h.y < HALL_Y - 0.03f && s.c.y + s.h.y > CELLAR_Y + 0.3f;
    for (size_t i = from; flat && low && i < 2; i++) {
        const auto& [x0, x1, z0, z1] = HOLE[i];
        const float a0 = s.c.x - s.h.x, a1 = s.c.x + s.h.x, b0 = s.c.z - s.h.z, b1 = s.c.z + s.h.z;
        if (a0 >= x1 || a1 <= x0 || b0 >= z1 || b1 <= z0) continue;
        const float m0 = std::max(a0, x0), m1 = std::min(a1, x1);
        for (const auto& [u0, u1, v0, v1] : {std::array<float, 4>{a0, x0, b0, b1}, {x1, a1, b0, b1}, {m0, m1, b0, z0}, {m0, m1, z1, b1}}) {
            if (u1 - u0 < 0.002f || v1 - v0 < 0.002f) continue;
            Static q = s;
            q.c.x = (u0 + u1) / 2, q.h.x = (u1 - u0) / 2, q.c.z = (v0 + v1) / 2, q.h.z = (v1 - v0) / 2, plate(to, q, i + 1);
        }
        return;
    }
    to.push_back(s);
}

void Earth::build() {
    w_.statics.clear();
    for (int k : {int(world::FLAT), int(world::TOWN), int(world::PLANT), int(world::OUTER)}) for (const world::Solid& q : world::place(world::Sector(k)).solids) if (k == world::TOWN) plate(w_.statics, solid(q, {})); else w_.statics.push_back(solid(q, {}));
    if (w_.statics.empty()) return;
    // the earth itself under everything that has been laid on it, and round the cellar of the works: nobody falls through a seam or walks out into the soil
    for (const auto& [x0, x1, z0, z1] : {std::array<float, 4>{-187, -94.70f, -123, 95}, {-86.30f, 118, -123, 95}, {118, 187, -123, 95}, {-94.70f, -86.30f, -123, -43.50f}, {-94.70f, -86.30f, -35.30f, 95}, {-89.80f, -86.30f, -38.10f, -35.30f}}) {
        Static g;
        const float top = STREET_Y - (x0 == 118 ? 1.9f : 0.06f), low = CELLAR_Y - 1;
        g.c = {(x0 + x1) / 2, (top + low) / 2, (z0 + z1) / 2}, g.h = {(x1 - x0) / 2, (top - low) / 2, (z1 - z0) / 2}, g.mat = phys::M_CONCRETE, g.id = ST_FLOOR, g.ground = true, w_.statics.push_back(g);
    }
    { Static g; g.c = {-90.5f, CELLAR_Y - 0.58f, -39.4f}, g.h = {4.6f, 0.5f, 4.6f}, g.mat = phys::M_CONCRETE, g.id = ST_FLOOR, g.ground = true, w_.statics.push_back(g); }
    Static d;
    d.c = HOME_DOOR, d.h = {0.43f, 1.05f, 0.025f}, door_[0] = int(w_.statics.size()), w_.statics.push_back(d);
    d.c = {GATE.x, HALL_Y + 1.6f, GATE.z}, d.h = {2.0f, 1.6f, 0.03f}, door_[1] = int(w_.statics.size()), w_.statics.push_back(d);
}
// A pile of balls from his knees to his crown; each is pushed out sideways, by the one thing it is deepest in, until nothing touches him.
vec3 Earth::aside(vec3 foot, float low, float tall, bool* stuck) const {
    using man::R;
    const int n = std::max(2, int(std::ceil((tall - low - 2 * R) / 0.19f)) + 1);
    const float mid = 0.5f * (low + tall), far = 0.5f * (tall - low) + R;
    for (int turn = 0; turn < 8; turn++) {
        float deep = 0.0004f;
        vec3 out;
        w_.near(foot + vec3{0, mid, 0}, far, [&](int i) {
            const Static& s = w_.statics[size_t(i)];
            if (!s.on) return;
            for (int k = 0; k < n; k++) {
                const vec3 p = foot + vec3{0, lerp(low + R, tall - R, float(k) / float(n - 1)), 0}, d = p - s.c, l{dot(d, s.r.c[0]), dot(d, s.r.c[1]), dot(d, s.r.c[2])};
                const vec3 q{clampf(l.x, -s.h.x, s.h.x), clampf(l.y, -s.h.y, s.h.y), clampf(l.z, -s.h.z, s.h.z)}, e = s.r * (l - q);
                const float l2 = len2(e);
                if (l2 >= R * R) continue;
                if (l2 > 1e-10f) {
                    const float h = std::hypot(e.x, e.z), want = std::sqrt(R * R - e.y * e.y);
                    if (h < 1e-5f || h < 0.25f * std::fabs(e.y)) continue;            // above or below him: the floor and the lintel are no walls
                    if (want - h > deep) deep = want - h, out = vec3{e.x, 0, e.z} * ((want - h) / h);
                } else {
                    float least = 1e9f;
                    vec3 by;
                    for (int j = 0; j < 3; j++) {
                        const vec3 a = s.r.c[j];
                        const float flat = std::hypot(a.x, a.z), x = (s.h[j] - std::fabs(l[j]) + R) / std::max(flat, 1e-3f);
                        if (flat > 0.6f && x < least) least = x, by = vec3{a.x, 0, a.z} * ((l[j] < 0 ? -x : x) / flat);
                    }
                    if (least < 1e8f && least > deep) deep = least, out = by;
                }
            }
        });
        if (deep <= 0.0005f) return foot;
        if (deep > 0.45f) break;                           // in the middle of something: the nearest side of it may be a street away
        foot += out;
    }
    if (stuck) *stuck = true;
    return foot;
}
float Earth::floor(vec3 foot, float up, float down) const {
    float best = -1e9f;
    // the whole sole carries him, not one point of it
    for (int k = 0; k < 9; k++) {
        const float a = float(k) * PI / 4, r = k == 8 ? 0.f : 0.11f;
        const vec3 o = foot + vec3{std::cos(a) * r, up + 0.01f, std::sin(a) * r};
        vec3 n{0, 1, 0};
        const float t = w_.cast(o, {0, -1, 0}, up + down + 0.01f, [&](int i) {
            const Static& s = w_.statics[size_t(i)];
            const vec3 d = o - s.c;
            return !(std::fabs(dot(d, s.r.c[0])) < s.h.x && std::fabs(dot(d, s.r.c[1])) < s.h.y && std::fabs(dot(d, s.r.c[2])) < s.h.z);      // not what it starts in
        }, &n);
        if (t >= 0 && n.y > 0.55f) best = std::max(best, o.y - t);
    }
    return best;
}
bool Earth::fits(vec3 foot, float tall) const {
    bool stuck = false;
    return there() && std::isfinite(foot.x + foot.y + foot.z) && floor(foot, 0.10f, 0.5f) > -1e8f && len2(aside(foot, man::STEP, tall, &stuck) - foot) < 1e-4f && !stuck;
}
void Earth::go(Stand& s, vec3 v, float dt) const {
    using namespace man;
    const float way = std::hypot(v.x, v.z) * dt;
    const int n = std::clamp(int(std::ceil(std::max(way / 0.05f, dt / 0.017f))), 1, 40);
    const float h = dt / float(n);
    for (int i = 0; i < n; i++) {
        const float knee = s.air ? 0.26f : STEP;
        const vec3 was = s.foot;
        bool stuck = false;
        vec3 to = aside({s.foot.x + v.x * h, s.foot.y, s.foot.z + v.z * h}, knee, TALL, &stuck);
        if (stuck) to = was;                               // squeezed from two sides: he does not get through there
        s.foot.x = to.x, s.foot.z = to.z;
        if (!s.air) {
            const float g = floor(s.foot, STEP, STEP);
            if (g > -1e8f) { s.foot.y = g; continue; }
            s.air = true, s.vy = 0;
        }
        s.vy = std::max(s.vy - 9.81f * h, -25.f);
        float dy = s.vy * h;
        if (dy > 0) if (const float t = w_.cast(s.foot + vec3{0, TALL - 0.02f, 0}, {0, 1, 0}, dy + 0.03f, [](int) { return true; }); t >= 0) dy = std::max(0.f, t - 0.02f), s.vy = std::min(s.vy, 0.f);
        const float g = floor(s.foot, s.vy <= 0.6f ? 0.26f : 0.02f, std::max(0.f, -dy) + 0.01f);
        if (s.vy <= 0.6f && g > -1e8f && s.foot.y + dy <= g + (s.vy > -1.f ? 0.26f : 0.f)) { s.foot.y = g, s.vy = 0, s.air = false; continue; }
        s.foot.y += dy;
    }
}
float Earth::below(vec3 p, float far, bool any) const {
    const float t = w_.cast(p, {0, -1, 0}, far, [&](int i) { return any || w_.statics[size_t(i)].id == ST_FLOOR; });
    return t < 0 ? -1e9f : p.y - t;
}
float Earth::room(vec3 p, float far) const {
    float best = far;
    w_.near(p, far, [&](int i) {
        const Static& s = w_.statics[size_t(i)];
        if (!s.on) return;
        const vec3 d = p - s.c, l{dot(d, s.r.c[0]), dot(d, s.r.c[1]), dot(d, s.r.c[2])}, q{clampf(l.x, -s.h.x, s.h.x), clampf(l.y, -s.h.y, s.h.y), clampf(l.z, -s.h.z, s.h.z)};
        best = std::min(best, length(l - q));
    });
    return best;
}
