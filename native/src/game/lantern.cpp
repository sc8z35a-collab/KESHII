// The revolving lantern: what passes before the eyes of a dying eraser, shown to whoever looks.
#include "game/game.h"

using namespace mind;
constexpr float STEP = Moment::STEP, SHOW = 3.1f;         // seconds each is shown

// ------------------------------------------------------------------------------------------------ looking over its shoulder
Actor* Game::lantern(vec2* at) {
    Actor* best = nullptr;
    float d = 9;
    for (auto& a : stage().actors) {
        if (a->dying <= 0 || a->e.dead || a->hidden || a->past.empty()) continue;
        vec2 p;
        if (!project(stage().boxOf(*a).c, p) || p.x < 0 || p.x > aspect() || p.y < 0 || p.y > 1) continue;
        if (const float k = length(p - vec2{aspect() * 0.5f, 0.5f}); k < d) d = k, best = a.get(), at ? void(*at = p) : void();
    }
    return best;
}
void Game::startReel(Fx& fx) {
    Actor* a = lantern(nullptr);
    if (!a || held.kind) return;
    reel_ = {}, reel_.on = true, reel_.who = a->e.id, reel_.scenes = a->past;
    a->dying = std::max(a->dying, 6.f);                    // the world waits, and there is time for a farewell afterwards
    fx.play(Snd::Swish, ear, 0.3f, 0.5f), fx.haptic(0.35f, 1);
}
void Game::reel(float dt, Fx& fx) {
    if (!reel_.on || paused) return;
    if (reel_.t == 0) {
        const Moment& m = reel_.scenes[size_t(reel_.k)];
        fx.haptic(0.25f, 1);
        if (m.clip >= 0) { SoundReq r; r.id = Snd::Count, r.clip = m.clip, r.at = ear + cam.fwd * 0.25f, r.gain = 0.9f, r.pitch = m.pitch, r.who = reel_.who, r.rasp = 0; fx.sounds.push_back(r); }
    }
    reel_.t += dt;
    if (reel_.t > SHOW) { reel_.t = 0; if (++reel_.k >= int(reel_.scenes.size())) reel_.on = false, reel_.after = 1; }
}
// One moment, moving slowly to and fro, in the place where it happened.
void Game::project(SceneView& v) {
    const Moment& m = reel_.scenes[size_t(reel_.k)];
    Stage& now = stage();
    if (int(m.site) != now.site) {                         // what drips here meanwhile is not lost
        owed_[now.site].insert(owed_[now.site].end(), v.splats.begin(), v.splats.end());
        v.splats.clear(), v.sceneFlow = false;
    }
    const Stage& then = m.site == FACTORY ? factory : m.site == PIT ? pit : home;
    v.erasers.clear(), v.arms.clear(), v.extraBoxes.clear(), v.props.clear(), v.strands.clear(), v.tileFlow.clear();
    v.scene = m.site, v.age = then.age, v.unstained = true, v.handBox = -1, v.lamp = {0, 0, 0, 0};
    const float t = reel_.t, n = float(m.frames.size() - 1);
    float u = n > 0 ? std::fmod(t * 0.55f / STEP, 2 * n) : 0;
    if (u > n) u = 2 * n - u;
    const size_t i = std::min(size_t(u), m.frames.size() - 1), j = std::min(i + 1, m.frames.size() - 1);
    const float k = smooth(0, 1, u - float(i));
    for (const Moment::Pose& a : m.frames[i]) {
        const Moment::Pose* b = &a;
        for (const Moment::Pose& q : m.frames[j]) if (q.id == a.id) b = &q;
        EraserDraw d;
        d.g = a.g, d.face = a.face, d.box = a.box, d.showFace = true, d.showSleeve = !a.naked, d.filmTile = -1, d.g.flags &= ~64u;
        d.g.r0 = normalize(lerp(a.g.r0, b->g.r0, k)), d.g.r1 = normalize(lerp(a.g.r1, b->g.r1, k)), d.g.r2 = normalize(lerp(a.g.r2, b->g.r2, k));
        d.g.tx = lerp(a.g.tx, b->g.tx, k), d.g.ty = lerp(a.g.ty, b->g.ty, k), d.g.tz = lerp(a.g.tz, b->g.tz, k);
        d.g.def0 = lerp(a.g.def0, b->g.def0, k), d.g.pose0 = lerp(a.g.pose0, b->g.pose0, k), d.g.pose1 = lerp(a.g.pose1, b->g.pose1, k);
        static_assert(sizeof(FaceGpu) % 4 == 0);
        float fa[sizeof(FaceGpu) / 4], fb[sizeof(FaceGpu) / 4];
        memcpy(fa, &a.face, sizeof fa), memcpy(fb, &b->face, sizeof fb);
        for (size_t q = 0; q < sizeof(FaceGpu) / 4; q++) fa[q] = lerp(fa[q], fb[q], k);
        memcpy(&d.face, fa, sizeof fa);
        d.box.c = lerp(a.box.c, b->box.c, k);
        const int idx = int(v.erasers.size());
        v.erasers.push_back(d);
        for (int s = 0; s < 2; s++) if (a.has[s]) {
            ArmGpu q = a.arm[s];
            const ArmGpu& w = b->arm[s];
            q.s = lerp(q.s, w.s, k), q.e = lerp(q.e, w.e, k), q.w = lerp(q.w, w.w, k), q.spread = lerp(q.spread, w.spread, k);
            q.hx = normalize(lerp(q.hx, w.hx, k)), q.hy = normalize(lerp(q.hy, w.hy, k)), q.hz = normalize(lerp(q.hz, w.hz, k));
            for (int c = 0; c < 5; c++) q.curl[c] = lerp(q.curl[c], w.curl[c], k);
            v.arms.push_back({q, idx});
        }
    }
    v.gain = {1, 1, 1}, v.exposure = 1.18f, v.fear = 0;
    if (m.site == FACTORY) drawFactory(v);
    else if (m.site == PIT) drawPit(v), v.exposure = 1.5f;
    else drawHome(v);
    // ---- seen from close by, drifting
    const Moment::Pose& me = m.frames[i][0];
    const vec3 to = v.erasers[0].box.c + vec3{0, 0.010f, 0};
    const vec3 eyes = m.site == FACTORY ? vec3{0, 0.16f, 0.47f} : m.site == PIT ? vec3{0, 0.30f, 0.46f} : to + normalize(vec3{me.g.r2.x + 0.25f, 0.30f, me.g.r2.z});
    vec3 back = normalize(eyes - to);
    const float side = reel_.k % 2 ? 1.f : -1.f, drift = (t / SHOW - 0.5f) * side;
    back = normalize(back + normalize(cross(vec3{0, 1, 0}, back)) * (0.35f * drift + 0.12f * side));
    vec3 at = to + back * (0.215f - 0.030f * t / SHOW);
    at.y = std::max(at.y, to.y - 0.01f);
    const vec3 f = normalize(to - at);
    v.cam.pos = at, v.cam.look(std::atan2(f.x, -f.z), std::asin(f.y), 0.03f * drift), v.cam.tanX = 0.52f;
    v.focus = length(to - at), v.aperture = 0.10f, v.focusPoint = to;
    // ---- through a haze, one after the other out of the light
    v.haze = {0.34f, 0.26f, 0.15f, 0.9f}, v.vignette = 1, v.grain = 0.075f, v.bloom = 0.34f;
    const float a = std::max(1 - smooth(0, 0.7f, t), smooth(SHOW - 0.45f, SHOW, t));
    v.fade = {1.5f, 1.25f, 0.92f, a};
}
