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
    r.on = true, r.who = a->e.id, r.plan = s.planReel(*a), r.pitch = 1.05f + 0.5f * (a->e.look.voice - 1) + 0.06f * float(a->e.look.throat >> 1);
    for (size_t k = 0; k < r.plan.shots.size();) {
        P::Shot& q = r.plan.shots[k];
        std::vector<std::vector<Slots>> roll;
        if (!film::open(a->past[size_t(q.scene)], a->album, roll)) { r.plan.shots.erase(r.plan.shots.begin() + long(k)); continue; }
        r.scenes.push_back(a->past[size_t(q.scene)]), r.film.push_back(std::move(roll));
        Murmurs w;
        float sec = 0.5f;                                  // nothing is cut off: the picture waits for the words
        for (int i = 0; i < q.says; i++) {
            const int c = s.fresh(*a, audio::TALK, says::BASE[q.say[size_t(i)][0]] + q.say[size_t(i)][1]);
            if (c < 0) continue;
            const SoundReq in = s.inward(*a, s.words(c), c);
            w.of[size_t(i)] = {s.words(c), c, in.line->sec / in.pitch}, sec += w.of[size_t(i)].sec + 0.45f;
        }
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
        if (!m.says.empty()) if (const Actor* a = stage().find(r.who)) { SoundReq s = stage().inward(*a, m.says, -1); s.at = ear + cam.fwd * 1.1f, s.gain = 0.16f, s.who = 100000 + r.who, s.wall = 1; fx.sounds.push_back(s); }      // from far away
        if (q.cut == P::Burn) fx.play(Snd::Swish, ear, 0.16f, 0.45f);
    }
    // it talks to itself about what it sees
    if ((r.hush -= dt) <= 0 && r.said < 3) {
        const Murmur& m = r.words[size_t(r.k)].of[size_t(r.said++)];
        if (const Actor* a = stage().find(r.who); a && !m.text.empty()) {
            SoundReq s = stage().inward(*a, m.text, m.clip);
            s.at = ear + cam.fwd * 0.22f, s.gain = 0.95f, fx.sounds.push_back(s);
            r.hush = m.sec + 0.5f;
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
        v.splats.clear();
    }
    const Stage& then = m.site == FACTORY ? factory : m.site == PIT ? pit : home;
    v.erasers.clear(), v.arms.clear(), v.extraBoxes.clear(), v.props.clear(), v.strands.clear(), v.puffs.clear(), v.tileFlow.clear();
    v.origin = ORIGIN[m.site], v.age = then.age, v.unstained = true, v.handBox = -1, v.lamp = {0, 0, 0, 0};
    // ---- how the time runs in it: as it was. If the words take longer, it is seen once more from the other place, slower, from where it matters
    const float n = float(strip.size() - 1), len = q.sec, x = sat(reel_.t / len), secs = std::max(n * Moment::STEP, 0.1f);
    const float rate = secs / len, cut0 = rate > 0.62f ? 0.52f : clampf(secs / 0.85f / len, 0.30f, 0.60f);      // where the second place takes over
    const bool second = x >= cut0;
    const float y = second ? (x - cut0) / (1 - cut0) : x / cut0;     // 0..1 within the one that is on
    float u = 0;
    if (rate > 0.62f) u = x;
    else if (!second) u = y;
    else {
        const float from = std::max(0.30f, 1 - 0.62f * (1 - cut0) * len / secs);      // six tenths of the speed
        u = from + (1 - from) * (y - 0.10f * std::sin(2 * PI * y) / PI);
    }
    u = clampf(u, 0, 1) * n;
    const float t = v.time;
    // ---- the camera follows them as somebody would who carries it: a little late, never jerking
    auto spot = [&](size_t who, float at) { const Moment::Pose p = film::between(strip, who, clampf(at, 0, n), m.org); return p.box.c; };
    auto calm = [&](size_t who) { vec3 s; float w = 0; for (int k = -4; k <= 2; k++) { const float g = std::exp(-0.12f * float((k + 1) * (k + 1))); s = s + spot(who, u + float(k) * 1.1f) * g, w += g; } return s * (1 / w); };
    for (size_t who = 0; who < m.cast.size(); who++) {
        Moment::Pose p = film::between(strip, who, u, m.org);
        EraserDraw d;
        d.g = p.g, d.face = p.face, d.box = p.box, d.showFace = true, d.showSleeve = !p.naked, d.filmTile = -1, d.g.flags &= ~64u;
        const float ph = float(who) * 2.1f, breath = 0.012f * std::sin(t * 2.2f + ph);
        d.g.beat = 0.6f * std::pow(std::max(0.f, std::sin(t * 6.5f + ph)), 6.f);
        d.g.pose0.x += 0.25f * breath;                     // even where time stands still something is alive
        for (vec2& g : d.face.gaze) g = g + vec2{0.012f * std::sin(t * 1.7f + ph), 0.008f * std::sin(t * 2.9f + ph)};
        const int idx = int(v.erasers.size());
        v.erasers.push_back(d);
        for (int s = 0; s < 2; s++) if (p.has[s]) v.arms.push_back({p.arm[s], idx});
    }
    v.exposure = 1.18f, v.fear = 0;
    if (m.site == FACTORY) drawFactory(v);
    else if (m.site == PIT) drawPit(v), v.exposure = 1.5f;
    else drawHome(v);
    // ---- where it is seen from
    const vec3 mid = calm(0), other = m.cast.size() > 1 ? calm([&] { for (size_t k = 1; k < m.cast.size(); k++) if (m.cast[k].id == m.other) return k; return size_t(1); }()) : mid;
    const Moment::Pose me = film::between(strip, 0, second ? cut0 * n : 0, m.org);                              // which way it stood then: the place does not turn with it
    const vec3 front = normalize(vec3{me.g.r2.x, 0, me.g.r2.z + 1e-4f}), to = mid + vec3{0, 0.010f, 0};
    const vec3 wall = m.site == FACTORY ? vec3{0, 0.16f, 0.47f} - to : m.site == PIT ? vec3{0, 0.30f, 0.46f} - to : vec3{0};
    const bool two = m.cast.size() > 1 && length(other - mid) < 0.16f;
    vec3 back = normalize(front + normalize(vec3{wall.x, 0, wall.z} + front * 0.01f) * 0.9f + vec3{0, 0.30f, 0});       // from the side where there is room and where its face is
    const vec3 across = normalize(cross(vec3{0, 1, 0}, back));
    const float e = smooth(0, 1, y), c = y - 0.5f, s1 = q.side * (second ? -1.f : 1.f);
    float yaw = 0.16f * s1, up = 0, far = 0.185f, roll = 0, tan = 0.50f;
    vec3 aim = to;
    switch (second ? q.turn : q.lens) {
        case P::Orbit: yaw += 0.60f * c * s1; break;
        case P::Push: far = lerp(0.215f, 0.120f, e); break;
        case P::Pull: far = lerp(0.115f, 0.270f, e), up = 0.15f * e; break;
        case P::Crane: up = lerp(0.95f, 0.02f, e), far = lerp(0.30f, 0.165f, e), yaw += 0.25f * c * s1; break;
        case P::Low: up = -0.26f, far = 0.135f, yaw += 0.22f * c * s1, tan = 0.62f; break;
        case P::Shoulder: if (two) { const vec3 l = normalize(vec3{other.x - to.x, 0.0001f, other.z - to.z}); back = normalize(l + across * (0.34f * s1) + vec3{0, 0.22f, 0}), far = length(other - to) + 0.085f, yaw = 0.10f * c * s1, tan = 0.55f; } break;       // past the other one's head
        case P::Pair: if (two) {                             // both of them, from the side, as wide as they stand apart
            const vec3 l = normalize(vec3{other.x - to.x, 0.0001f, other.z - to.z});
            vec3 side = cross(vec3{0, 1, 0}, l);
            if (dot(side, back) < 0) side = side * -1.f;
            back = normalize(side + vec3{0, 0.24f, 0}), aim = (to + other + vec3{0, 0.010f, 0}) * 0.5f, far = std::max(0.150f, 1.25f * length(other - to) + 0.075f) * lerp(1.06f, 0.94f, e), yaw = 0.30f * c * s1;
        } break;
        case P::Above: up = 1.1f, far = lerp(0.235f, 0.190f, e), roll = 0.10f * c * s1; break;
        case P::Track: aim = two ? lerp(to, other, 0.35f) : to, yaw += 0.50f * c * s1, up = -0.08f, far = 0.165f + (two ? 0.5f * length(other - to) : 0.f); break;
        case P::Tilt: roll = 0.12f * s1 * (1 - 0.7f * e), far = lerp(0.18f, 0.150f, e); break;
        case P::Hand: yaw += 0.035f * std::sin(t * 1.9f) + 0.018f * std::sin(t * 3.3f), up = 0.02f * std::sin(t * 2.6f), roll = 0.018f * std::sin(t * 2.1f), far = 0.145f; break;
        default: { const Moment::Pose p = film::between(strip, 0, u, m.org); aim = lerp(to, p.box.c, 0.6f) + p.box.ay * (0.55f * p.box.hy), far = lerp(0.098f, 0.084f, e), tan = 0.44f, up = -0.12f; }           // the face
    }
    back = normalize(back + across * yaw + vec3{0, up, 0});
    // nothing stands between: what is in the way brings it nearer
    if (const float g = then.phys.cast(aim, back, far + 0.02f, [&](int i) { return then.phys.statics[size_t(i)].id != ST_GLASS; }); g > 0) far = std::max(g - 0.02f, 0.055f);
    vec3 at = aim + back * far;
    at.y = std::max(at.y, m.org.y + 0.012f);
    if (m.site == HOME && then.storeyOf(m.org) >= 0) {     // not from inside the floor above
        const TankPlan& tp = then.planAt(m.org);
        const float roof = tp.level(then.storeyOf(m.org) + 1) - 0.012f;
        if (at.y > roof) at.y = roof;
    }
    const vec3 f = normalize(aim - at);
    v.cam.pos = at, v.cam.look(std::atan2(f.x, -f.z), std::asin(f.y), roll), v.cam.tanX = tan;
    v.focusPoint = aim;
    // ---- the colour of remembering
    static const vec4 HAZE[P::TONES] = {{0.34f, 0.26f, 0.15f, 0.10f}, {0.42f, 0.30f, 0.10f, 0.09f}, {0.20f, 0.25f, 0.31f, 0.10f}, {0.38f, 0.22f, 0.21f, 0.09f}, {0.33f, 0.33f, 0.30f, 0.13f}, {0.25f, 0.21f, 0.16f, 0.05f}};      // the colour of it, without a veil: it is seen clearly
    v.haze = HAZE[reel_.plan.tone];
    if (m.kind == Moment::Afraid || m.kind == Moment::Sad) v.exposure *= 0.82f, v.haze.w *= 1.1f;
    if (m.kind == Moment::Glad) v.exposure *= 1.10f;
    v.vignette = 0.7f, v.grain = reel_.plan.tone == P::Faint ? 0.05f : 0.030f, v.bloom = 0.12f;
    // ---- from one to the next
    const bool first = reel_.k == 0, last = reel_.k + 1 == int(reel_.scenes.size());
    const float in = first ? reel_.plan.door == P::Hush ? 1.3f : 0.9f : 0.5f, out = last ? 1.1f : 0.4f;
    float a = std::max(1 - smooth(0, in, reel_.t), smooth(len - out, len, reel_.t));
    vec3 hue{1.5f, 1.25f, 0.92f};
    const int cut = first && reel_.t < in ? reel_.plan.door == P::White ? int(P::Light) : reel_.plan.door == P::Eye ? int(P::Blink) : int(P::Dark) : last && reel_.t > len - out ? reel_.plan.close == P::White ? int(P::Light) : reel_.plan.close == P::Eye ? int(P::Blink) : int(P::Dark) : int(q.cut);
    if (cut == P::Dark) hue = {0.02f, 0.015f, 0.01f};
    else if (cut == P::Burn) hue = {2.4f, 0.95f, 0.25f};
    else if (cut == P::Blink) hue = {0.05f, 0.02f, 0.015f}, a = std::max(a, 0.9f * std::max(0.f, 1 - std::fabs(reel_.t - in - 0.25f) * 9));      // lids close once more
    else if (cut == P::Melt) hue = {HAZE[reel_.plan.tone].x * 2, HAZE[reel_.plan.tone].y * 2, HAZE[reel_.plan.tone].z * 2};
    if ((first && reel_.plan.door == P::Pulse) || (last && reel_.plan.close == P::Pulse)) v.exposure *= 1 - 0.22f * std::pow(std::max(0.f, std::sin(t * 6.5f)), 6.f);
    v.fade = {hue.x, hue.y, hue.z, a};
}
