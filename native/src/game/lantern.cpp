// The revolving lantern: what passes before the eyes of a dying eraser, shown to whoever looks.
#include "game/game.h"

using namespace mind;
using P = ReelPlan;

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
    Stage& s = stage();
    Reel r;
    r.on = true, r.who = a->e.id, r.plan = planReel(*a, s.now(), rng), r.pitch = 1.05f + 0.5f * (a->e.look.voice - 1) + 0.06f * float(a->e.look.throat >> 1);
    for (size_t k = 0; k < r.plan.shots.size();) {
        P::Shot& q = r.plan.shots[k];
        std::vector<std::vector<Slots>> roll;
        if (!film::open(a->past[size_t(q.scene)], a->album, roll)) { r.plan.shots.erase(r.plan.shots.begin() + long(k)); continue; }
        r.scenes.push_back(a->past[size_t(q.scene)]), r.film.push_back(std::move(roll));
        std::array<int, 3> w{-1, -1, -1};
        float sec = 0.5f;                                  // nothing is cut off: the picture waits for the words
        for (int i = 0; i < q.says; i++) if ((w[size_t(i)] = s.fresh(*a, audio::TALK, says::BASE[q.say[size_t(i)][0]] + q.say[size_t(i)][1])) >= 0) sec += bank[w[size_t(i)]].sec / r.pitch + 0.35f, a->clip = w[size_t(i)];
        q.sec = std::max(q.sec, sec + 0.3f), r.words.push_back(w), k++;
    }
    if (r.scenes.empty()) return;
    reel_ = std::move(r);
    a->dying = std::max(a->dying, 6.f);                    // the world waits, and there is time for a farewell afterwards
    fx.play(Snd::Swish, ear, 0.3f, 0.5f), fx.haptic(0.35f, 1);
}
void Game::reel(float dt, Fx& fx) {
    if (!reel_.on || paused) return;
    Reel& r = reel_;
    const P::Shot& q = r.plan.shots[size_t(r.k)];
    if (r.t == 0) {
        const Moment& m = r.scenes[size_t(r.k)];
        fx.haptic(0.25f, 1), r.said = 0, r.hush = r.k ? 0.35f : 0.9f;
        if (m.clip >= 0) { SoundReq s; s.id = Snd::Count, s.clip = m.clip, s.at = ear + cam.fwd * 1.1f, s.gain = 0.16f, s.pitch = m.pitch, s.who = 100000 + r.who, s.wall = 1; fx.sounds.push_back(s); }      // from far away
        if (q.cut == P::Burn) fx.play(Snd::Swish, ear, 0.16f, 0.45f);
    }
    // it talks to itself about what it sees
    if ((r.hush -= dt) <= 0 && r.said < 3) {
        const int clip = r.words[size_t(r.k)][size_t(r.said++)];
        if (clip >= 0) {
            SoundReq s;
            s.id = Snd::Count, s.clip = clip, s.at = ear + cam.fwd * 0.22f, s.gain = 0.95f, s.pitch = r.pitch, s.who = r.who, fx.sounds.push_back(s);
            r.hush = bank[clip].sec / r.pitch + 0.35f;
        }
    }
    r.t += dt;
    if (r.t > q.sec) { r.t = 0; if (++r.k >= int(r.scenes.size())) r.on = false, r.after = 1; }
}
// One moment, moving, in the place where it happened.
void Game::project(SceneView& v) {
    const P::Shot& q = reel_.plan.shots[size_t(reel_.k)];
    const Moment& m = reel_.scenes[size_t(reel_.k)];
    const auto& strip = reel_.film[size_t(reel_.k)];
    Stage& now = stage();
    if (int(m.site) != now.site) {                         // what drips here meanwhile is not lost
        owed_[now.site].insert(owed_[now.site].end(), v.splats.begin(), v.splats.end());
        v.splats.clear(), v.sceneFlow = false;
    }
    const Stage& then = m.site == FACTORY ? factory : m.site == PIT ? pit : home;
    v.erasers.clear(), v.arms.clear(), v.extraBoxes.clear(), v.props.clear(), v.strands.clear(), v.puffs.clear(), v.tileFlow.clear();
    v.scene = m.site, v.age = then.age, v.unstained = true, v.handBox = -1, v.lamp = {0, 0, 0, 0};
    // ---- how the time runs in it
    const float n = float(strip.size() - 1), len = q.sec, x = sat(reel_.t / len), secs = n * Moment::STEP;
    float u = 0;
    switch (q.play) {
        case P::Once: u = smooth(0, 1, x) * 0.6f + 0.4f * x; break;
        case P::PingPong: u = std::fmod(reel_.t * 0.5f / secs, 2.f), u = u > 1 ? 2 - u : u; break;
        case P::Freeze: u = x < 0.45f ? smooth(0, 0.45f, x) * 0.62f : 0.62f + 0.05f * (x - 0.45f) + 0.36f * smooth(0.82f, 1, x); break;      // it stands still where it matters
        case P::Twice: u = x < 0.42f ? x / 0.42f : (x - 0.42f) / 0.58f; break;
        case P::Breathe: u = x + 0.09f * std::sin(x * 12.57f); break;
        default: u = 1 - x * 0.98f;
    }
    u = clampf(u, 0, 1) * n;
    // ---- a tremble runs through every memory
    const float t = v.time;
    vec3 mid;
    for (size_t who = 0; who < m.cast.size(); who++) {
        Moment::Pose p = film::between(strip, who, u, m.org);
        EraserDraw d;
        d.g = p.g, d.face = p.face, d.box = p.box, d.showFace = true, d.showSleeve = !p.naked, d.filmTile = -1, d.g.flags &= ~64u;
        const float ph = float(who) * 2.1f, breath = 0.012f * std::sin(t * 2.2f + ph);
        d.g.beat = 0.6f * std::pow(std::max(0.f, std::sin(t * 6.5f + ph)), 6.f);
        d.g.pose0.x += 0.25f * breath;                     // even where time stands still something is alive
        for (vec2& g : d.face.gaze) g = g + vec2{0.012f * std::sin(t * 1.7f + ph), 0.008f * std::sin(t * 2.9f + ph)};
        const int idx = int(v.erasers.size());
        if (who == 0) mid = p.box.c;
        v.erasers.push_back(d);
        for (int s = 0; s < 2; s++) if (p.has[s]) v.arms.push_back({p.arm[s], idx});
    }
    v.gain = {1, 1, 1}, v.exposure = 1.18f, v.fear = 0;
    if (m.site == FACTORY) drawFactory(v);
    else if (m.site == PIT) drawPit(v), v.exposure = 1.5f;
    else drawHome(v);
    // ---- seen from close by, never the same way twice
    const EraserGpu& me = v.erasers[0].g;
    const vec3 to = mid + vec3{0, 0.010f, 0};
    const vec3 eyes = m.site == FACTORY ? vec3{0, 0.16f, 0.47f} : m.site == PIT ? vec3{0, 0.30f, 0.46f} : to + normalize(vec3{me.r2.x + 0.25f, 0.30f, me.r2.z});
    vec3 back = normalize(eyes - to);
    const vec3 across = normalize(cross(vec3{0, 1, 0}, back));
    float yaw = 0.12f * q.side, up = 0, far = 0.205f, roll = 0, tan = 0.52f;
    vec3 aim = to;
    const float e = smooth(0, 1, x), c = x - 0.5f;
    switch (q.lens) {
        case P::Orbit: yaw += 0.75f * c * q.side; break;
        case P::Push: far = lerp(0.240f, 0.135f, e); break;
        case P::Pull: far = lerp(0.125f, 0.250f, e); break;
        case P::Crane: up = lerp(0.55f, -0.10f, e), yaw += 0.2f * c * q.side; break;
        case P::Low: up = -0.24f, far = 0.150f, yaw += 0.2f * c * q.side, tan = 0.62f; break;
        case P::Shoulder: if (v.erasers.size() > 1) { const vec3 o = v.erasers[1].box.c, l = normalize(vec3{o.x - to.x, 0, o.z - to.z}); back = normalize(back * 0.6f + l * 0.8f + across * (0.25f * q.side)), up = 0.10f, far = 0.17f; } break;
        case P::Above: up = 0.9f, far = 0.215f, roll = 0.35f * c * q.side; break;
        case P::Track: aim = aim + across * (0.055f * c * q.side), yaw += 0.35f * c * q.side; break;
        case P::Tilt: roll = 0.13f * q.side * (1 - 0.6f * e), far = lerp(0.19f, 0.165f, e); break;
        case P::Hand: yaw += 0.03f * std::sin(t * 1.9f) + 0.02f * std::sin(t * 3.3f), up = 0.02f * std::sin(t * 2.6f), roll = 0.015f * std::sin(t * 2.1f); break;
        default: aim = to + vec3{0, 0.014f, 0}, far = lerp(0.100f, 0.088f, e), tan = 0.44f;           // the face
    }
    back = normalize(back + across * yaw + vec3{0, up, 0});
    vec3 at = aim + back * far;
    at.y = std::max(at.y, m.org.y + 0.012f);
    if (m.site == HOME && then.storeyOf(m.org) >= 0) {     // not from inside the glass or the floor above
        const TankPlan& tp = then.plan();
        const float roof = tp.level(then.storeyOf(m.org) + 1) - 0.012f;
        if (at.y > roof) at.y = roof;
    }
    const vec3 f = normalize(aim - at);
    v.cam.pos = at, v.cam.look(std::atan2(f.x, -f.z), std::asin(f.y), roll), v.cam.tanX = tan;
    v.focus = length(aim - at), v.aperture = q.lens == P::Close ? 0.16f : 0.10f, v.focusPoint = aim;
    // ---- the colour of remembering
    static const vec4 HAZE[P::TONES] = {{0.34f, 0.26f, 0.15f, 0.9f}, {0.42f, 0.30f, 0.10f, 0.75f}, {0.20f, 0.25f, 0.31f, 0.85f}, {0.38f, 0.22f, 0.21f, 0.8f}, {0.33f, 0.33f, 0.30f, 1.15f}, {0.25f, 0.21f, 0.16f, 0.45f}};
    static const vec3 GAIN[P::TONES] = {{1.05f, 1, 0.88f}, {1.12f, 1.02f, 0.80f}, {0.90f, 0.98f, 1.10f}, {1.10f, 0.95f, 0.95f}, {1, 1, 0.96f}, {1.05f, 1.02f, 0.98f}};
    v.haze = HAZE[reel_.plan.tone], v.gain = GAIN[reel_.plan.tone];
    if (m.kind == Moment::Afraid || m.kind == Moment::Sad) v.exposure *= 0.82f, v.haze.w *= 1.1f;
    if (m.kind == Moment::Glad) v.exposure *= 1.10f;
    v.vignette = 1, v.grain = reel_.plan.tone == P::Faint ? 0.10f : 0.070f, v.bloom = 0.34f;
    // ---- from one to the next
    const bool first = reel_.k == 0, last = reel_.k + 1 == int(reel_.scenes.size());
    const float in = first ? reel_.plan.door == P::Hush ? 1.3f : 0.9f : 0.5f, out = last ? 1.1f : 0.4f;
    float a = std::max(1 - smooth(0, in, reel_.t), smooth(len - out, len, reel_.t));
    vec3 hue{1.5f, 1.25f, 0.92f};
    const int cut = first && reel_.t < in ? reel_.plan.door == P::White ? int(P::Light) : reel_.plan.door == P::Eye ? int(P::Blink) : int(P::Dark) : last && reel_.t > len - out ? reel_.plan.close == P::White ? int(P::Light) : reel_.plan.close == P::Eye ? int(P::Blink) : int(P::Dark) : int(q.cut);
    if (cut == P::Dark) hue = {0.02f, 0.015f, 0.01f};
    else if (cut == P::Burn) hue = {2.4f, 0.95f, 0.25f};
    else if (cut == P::Blink) hue = {0.05f, 0.02f, 0.015f}, a = std::max(a, 0.9f * std::max(0.f, 1 - std::fabs(reel_.t - in - 0.25f) * 9));      // lids close once more
    else if (cut == P::Melt) hue = {HAZE[reel_.plan.tone].x * 2, HAZE[reel_.plan.tone].y * 2, HAZE[reel_.plan.tone].z * 2}, v.focus *= 1 - 0.45f * a, v.aperture += 0.3f * a;
    if ((first && reel_.plan.door == P::Pulse) || (last && reel_.plan.close == P::Pulse)) v.exposure *= 1 - 0.22f * std::pow(std::max(0.f, std::sin(t * 6.5f)), 6.f);
    v.fade = {hue.x, hue.y, hue.z, a};
}
