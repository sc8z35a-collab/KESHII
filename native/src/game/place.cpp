// The world he walks through, as far as it is hard.
#include "game/place.h"
#include "render/world.h"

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

void Earth::build() {
    w_.statics.clear();
    for (int k : {int(world::FLAT), int(world::TOWN), int(world::PLANT)}) for (const world::Solid& q : world::place(world::Sector(k)).solids) w_.statics.push_back(solid(q, {}));
    if (w_.statics.empty()) return;
    Static d;
    d.c = HOME_DOOR, d.h = {0.43f, 1.05f, 0.025f}, door_[0] = int(w_.statics.size()), w_.statics.push_back(d);
    d.c = {GATE.x, HALL_Y + 1.6f, GATE.z}, d.h = {2.0f, 1.6f, 0.03f}, door_[1] = int(w_.statics.size()), w_.statics.push_back(d);
}
vec3 Earth::push(vec3 p, float r) const {
    for (int turn = 0; turn < 5; turn++) {
        vec3 out;
        float deep = 0;
        w_.near(p, r, [&](int i) {
            const Static& s = w_.statics[size_t(i)];
            if (!s.on) return;
            const vec3 d = p - s.c, l{dot(d, s.r.c[0]), dot(d, s.r.c[1]), dot(d, s.r.c[2])};
            const vec3 q{clampf(l.x, -s.h.x, s.h.x), clampf(l.y, -s.h.y, s.h.y), clampf(l.z, -s.h.z, s.h.z)}, e = l - q;
            const float far = length(e);
            if (far >= r) return;
            vec3 n;
            float in;
            if (far > 1e-5f) n = e / far, in = r - far;
            else {                                         // its middle is inside: out through the nearest side
                int k = 0;
                float least = 1e9f;
                for (int j = 0; j < 3; j++) if (const float x = s.h[j] - std::fabs(l[j]); x < least) least = x, k = j;
                n = {}, n[k] = l[k] < 0 ? -1.f : 1.f, in = least + r;
            }
            if (in > deep) deep = in, out = (s.r.c[0] * n.x + s.r.c[1] * n.y + s.r.c[2] * n.z) * in;
        });
        if (deep < 1e-5f) break;
        p += out;
    }
    return p;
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
