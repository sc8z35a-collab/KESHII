// The room: the tank, the desk in front of it, and those who live there.
#include "game/game.h"

using namespace mind;
using namespace rules;

void Game::rebuildTank() {
    home.buildHome(house);
    if (feeder) {
        vec3 s = tankSize();
        phys::Static f;
        f.c = {s.x / 2 - 0.028f, 0.045f, -s.z / 2 + 0.024f}, f.h = {0.025f, 0.045f, 0.019f}, f.mat = phys::M_PLASTIC, f.id = ST_FEEDER;
        home.phys.statics.push_back(f);
    }
    phys::Static b;
    b.c = HOME_BIN + vec3{0, 0.05f, 0}, b.h = {0.05f, 0.05f, 0}, b.disc = true, b.id = ST_BIN;
    home.phys.statics.push_back(b);
    for (const vec3& j : {JAR_WHITE, JAR_BLACK}) b.c = j + vec3{0, 0.026f, 0}, b.h = {0.0265f, 0.026f, 0}, b.id = ST_WALL, home.phys.statics.push_back(b);
}
void Game::moveIn(std::unique_ptr<Actor> a) {
    vec3 s = tankSize();
    // the least crowded spot
    vec3 best{};
    float far = -1;
    for (int i = 0; i < 60; i++) {
        vec3 p{rng.range(-s.x / 2 + 0.022f, s.x / 2 - 0.022f), 0, rng.range(-s.z / 2 + 0.016f, s.z / 2 - 0.016f)};
        if (feeder && p.x > s.x / 2 - 0.070f && p.z < -s.z / 2 + 0.056f) continue;
        float d = 1;
        for (auto& o : home.actors) d = std::min(d, length(vec3{home.boxOf(*o).c.x, 0, home.boxOf(*o).c.z} - p));
        if (d > far) far = d, best = p;
    }
    bool thrown = homeCount() >= HOUSE_CAP[house];                 // no room: it has to live on the desk
    if (thrown) best = {rng.range(-0.3f, -0.18f), DESK_Y, rng.range(0.18f, 0.36f)};
    a->place = AT_HOME, a->homeOwned = true, a->escapee = a->passed = false, a->slot = -1, a->order = {};
    a->e.joined = day;
    int id = a->e.id;
    Actor& b = home.spawn(std::move(a), best + vec3{0, 0.001f, 0}, rng.range(-0.7f, 0.7f));
    home.feel(b, S_HOME, 1);
    (void)id;
}

void Game::living(float dt, Fx& fx) {
    slides(dt, fx);
    carry(dt, fx);
    home.age = std::min(home.age, 0.6f), home.dark = 0.25f;
    // the crumbs that fall into the feeder's dish
    if (feeder && feederWhite + feederBlack > 0.05f) {
        vec3 s = tankSize(), at{s.x / 2 - 0.028f, 0.002f, -s.z / 2 + 0.052f};
        bool there = false;
        for (Crumbs& c : home.crumbs) there |= length(c.p - at) < 0.012f && !c.food;
        // a mouthful now and then, never more: one litre has to last
        if (!there && rng.f() < dt * 0.10f) {
            bool black = feederBlack > feederWhite;
            float& from = black ? feederBlack : feederWhite;
            float ml = std::min(0.35f, from);
            from -= ml;
            home.crumbs.push_back({at, ml + 0.021f, black, 0});
            fx.play(Snd::Rub, at, 0.12f, 1.6f);
        }
    }
    // heaps on the desk are brushed into the jars by a tap, or when the desk is left alone
    bool rubbingNow = held.kind == 1 && held.turnT > -1.5f;
    for (Crumbs& c : home.crumbs) {
        if (c.food || c.p.y > DESK_Y + 0.02f || rubbingNow) continue;
        vec3 to = (c.black ? JAR_BLACK : JAR_WHITE);
        vec3 d = to - c.p;
        float l = length(vec3{d.x, 0, d.z});
        if (l > 0.03f) c.p += normalize(vec3{d.x, 0, d.z}) * std::min(l, dt * 0.16f);
        else { (c.black ? jarBlack : jarWhite) += c.ml, c.ml = 0; fx.play(Snd::Pour, to, 0.25f, 1.5f), fx.haptic(0.15f); }
    }
    // a full jar emptied into the feeder: tap the jar
    for (Touch& t : touches) {
        if (t.role != Touch::Look || t.t > dt * 1.5f || !feeder) continue;
        vec3 o, d;
        ray(t.p, o, d);
        for (int k = 0; k < 2; k++) {
            phys::Box b{(k ? JAR_BLACK : JAR_WHITE) + vec3{0, 0.026f, 0}, {}, {0.027f, 0.027f, 0.027f}};
            if (phys::rayBox(o, d, b) < 0) continue;
            float &jar = k ? jarBlack : jarWhite, &to = k ? feederBlack : feederWhite;
            float ml = std::min(jar, DISPENSER_ML - feederWhite - feederBlack);
            if (ml > 0.1f) jar -= ml, to += ml, fx.play(Snd::Pour, b.c, 0.6f, 1), fx.haptic(0.4f, 1);
            t.role = Touch::Idle;
        }
    }
    // smears on the glass of the tank follow the liquids of the floor; nobody leaves the desk
    home.tick(dt, hand_, fx, level_);
    home.misdeeds.clear();
    // those who look on when one of them is taken to the desk
    if (held.kind == 1 && held.t < dt * 1.5f) home.tell(S_SEE_CHOSEN, held.at, 0.6f, 0.4f, held.id, held.id);
}

void Game::drawHome(SceneView& v) {
    vec3 s = tankSize();
    const float t = 0.003f, w = s.x / 2, d = s.z / 2;
    auto slab = [&](vec3 c, vec3 size) {
        PropDraw& p = prop(v, M_SLAB, trs(c, {}, size));
        p.clear = true;
    };
    slab({0, -t / 2, 0}, {s.x + 2 * t, t, s.z + 2 * t});
    slab({-w - t / 2, s.y / 2, 0}, {t, s.y, s.z}), slab({w + t / 2, s.y / 2, 0}, {t, s.y, s.z});
    slab({0, s.y / 2, -d - t / 2}, {s.x + 2 * t, s.y, t}), slab({0, s.y / 2, d + t / 2}, {s.x + 2 * t, s.y, t});
    // a wire stand carries it above the desk
    auto rod = [&](vec3 a, vec3 b, float r) {
        vec3 k = b - a;
        PropDraw& p = prop(v, M_ROD, trs(a, fromTo({0, 1, 0}, normalize(k)), {r, length(k), r}));
        p.tint = {0.16f, 0.16f, 0.17f, 0};
    };
    const float r = 0.0021f, y = -t - r, x1 = w - 0.004f, z1 = d - 0.004f, x0 = x1 + 0.012f, z0 = z1 + 0.012f;
    for (int k = 0; k < 4; k++) {
        float a = k & 1 ? 1.f : -1.f, b = k & 2 ? 1.f : -1.f;
        rod({a * x0, DESK_Y, b * z0}, {a * x1, y, b * z1}, r);
    }
    rod({-x1, y, -z1}, {x1, y, -z1}, r), rod({-x1, y, z1}, {x1, y, z1}, r), rod({-x1, y, -z1}, {-x1, y, z1}, r), rod({x1, y, -z1}, {x1, y, z1}, r);
    const float m = 0.35f;
    vec3 lo{lerp(-x0, -x1, m), lerp(DESK_Y, y, m), lerp(-z0, -z1, m)}, hi{-lo.x, lo.y, -lo.z};
    rod(lo, {hi.x, lo.y, lo.z}, r * 0.8f), rod({lo.x, lo.y, hi.z}, hi, r * 0.8f), rod(lo, {lo.x, lo.y, hi.z}, r * 0.8f), rod({hi.x, lo.y, lo.z}, hi, r * 0.8f);
    if (feeder) {
        vec3 at{w - 0.028f, 0.0004f, -d + 0.024f};
        prop(v, M_FEEDER, trs(at, {}));
        float fill = (feederWhite + feederBlack) / DISPENSER_ML;
        if (fill > 0.0005f) {
            PropDraw& h = prop(v, M_HEAP, trs(at + vec3{0, 0.021f, -0.006f}, {}, {0.0142f, 0.004f + 0.13f * fill, 0.0142f}));
            h.par.z = feederBlack / std::max(feederWhite + feederBlack, 1e-3f);
        }
        PropDraw& g = prop(v, M_HOPPER, trs(at, {}));
        g.clear = true, g.par.w = 2;
    }
    // ---- the desk
    prop(v, M_SHEET, trs(SHEET, axisAngle({0, 1, 0}, -0.03f)));
    for (int k = 0; k < 2; k++) {
        vec3 at = k ? JAR_BLACK : JAR_WHITE;
        float ml = k ? jarBlack : jarWhite, fill = sat(1 - std::exp(-ml / 160));
        if (ml > 0.2f) {
            PropDraw& h = prop(v, M_HEAP, trs(at + vec3{0, 0.003f, 0}, axisAngle({0, 1, 0}, float(k)), {0.0232f, 0.006f + 0.070f * fill, 0.0232f}));
            h.par.z = k ? 0.92f : 0.f;
        }
        PropDraw& g = prop(v, M_JAR, trs(at, {}));
        g.clear = true, g.par.w = 2;
    }
    prop(v, M_BIN, trs(HOME_BIN, {}));
    if (tool != T_KNIFE || !toolOn_) prop(v, M_KNIFE_, trs({-0.205f, DESK_Y + 0.0052f, 0.215f}, axisAngle({0, 1, 0}, 0.35f) * axisAngle({1, 0, 0}, PI / 2)));
}
