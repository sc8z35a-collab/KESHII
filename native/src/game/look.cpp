// What the inspector sees. His eyes are in his head and nowhere else: he stands, walks, climbs and leaps on his own two feet (Earth::go), or he
// bends over a piece of work (the bench, the basin, the glass house, the desk) and looks at it more closely. Two fingers never move him.
#include "game/game.h"
#include "render/living.h"
#include "render/world.h"

using namespace rules;
constexpr float DEG = PI / 180;
constexpr float LENS = 0.70f, CLOSEST = 2.8f;              // tangent of half the width: 70 degrees; how closely he looks at his work at most
constexpr float WALK = 2.3f, RUN = 4.6f;                   // m/s with the stick all the way out; and when it stays there

void Game::ray(vec2 p, vec3& o, vec3& d) const {
    float a = aspect();
    o = cam.pos;
    d = normalize(cam.fwd + cam.right * ((p.x / a * 2 - 1) * cam.tanX) + cam.up * ((1 - p.y * 2) * cam.tanX / a));
}
bool Game::project(vec3 w, vec2& p) const {
    vec3 r = w - cam.pos;
    float z = dot(r, cam.fwd), a = aspect();
    if (z < 0.01f) return false;
    p = {(dot(r, cam.right) / (z * cam.tanX) * 0.5f + 0.5f) * a, 0.5f - dot(r, cam.up) / (z * cam.tanX / a) * 0.5f};
    return true;
}
// The distance at which an eraser stands this much of the screen high.
float Game::armsLength(float share) const { return 0.070f * aspect() / (2 * cam.tanX * share); }
// How far away whatever lies under that point of the screen is.
float Game::depthAt(vec2 p) const {
    vec3 o, d;
    ray(p, o, d);
    const Stage& s = stage();
    float t = s.phys.cast(o, d, 24, [](int) { return true; });
    // a stage knows only its own surroundings, and leaves out what it brings along itself: whatever is nearer counts
    if (const float e = earth.there() ? earth.ray(o + ORIGIN[s.site], d, 60) : t < 0 ? 0.6f : -1.f; e >= 0 && (t < 0 || e < t)) t = e;
    if (t < 0) t = 60;
    if (const Stage::Pick k = s.pick(o, d, 0.004f, [](vec3) { return true; }); k.kind) t = std::min(t, k.t);
    return std::max(t, 0.02f);
}

static Viewpoint facing(vec3 at, vec3 to) {
    const vec3 f = normalize(to - at);
    return {at, std::atan2(f.x, -f.z), std::asin(clampf(f.y, -0.9995f, 0.9995f))};
}
static float turned(float from, float to) { return from + std::remainder(to - from, 2 * PI); }

// The basin: how far its walls reach from its origin, and the nearest place at them to stand at (the back wall is too high and too near to the pipes).
static constexpr vec2 BRIM{1.68f, 0.99f};
static vec2 brim(vec3 foot) {
    const vec3 p = foot - ORIGIN[PIT];
    constexpr float off = 0.25f;
    const vec2 front{clampf(p.x, -1.40f, 1.40f), BRIM.y + off}, side{(p.x > 0 ? 1.f : -1.f) * (BRIM.x + off), clampf(p.z, -0.45f, 0.75f)};
    return length(vec2{p.x, p.z} - front) <= length(vec2{p.x, p.z} - side) ? front : side;
}

// Where one stands for the bench, the basin, the glass house, the desk.
Viewpoint Game::pose(View v) const {
    switch (v) {
        case View::Bench: return {ORIGIN[FACTORY] + vec3{0, 0.20f, 0.47f}, 8 * DEG, -13 * DEG};
        case View::Pit: {                                       // over the kerb wherever he stands at it: in front or at one of the sides
            const vec3 in = std::fabs(rim_.x) > BRIM.x ? vec3{rim_.x > 0 ? -1.f : 1.f, 0, 0} : vec3{0, 0, -1};
            return {ORIGIN[PIT] + vec3{rim_.x, 0.46f, rim_.y} + in * 0.34f, std::atan2(in.x, -in.z), -29 * DEG};
        }
        case View::Desk: { const vec3 at{0.05f, DESK_Y + 0.032f, 0.225f}; return facing(at + vec3{0.10f, 0.17f, 0.26f}, at); }
        case View::Street: return {{-14, HALL_Y - 0.15f + man::EYES, -14}, -90 * DEG, 2 * DEG};
        case View::Gate: return {GATE + vec3{1.5f, 0.35f, 9}, -8 * DEG, 2 * DEG};
        case View::Room: return {{1.9f, -0.845f + man::EYES, 2.2f}, -38 * DEG, -12 * DEG};
        default: break;
    }
    const TankPlan& tp = home.plan(here_);
    const vec3 at{tp.x0, tp.size().y * 0.42f, 0};
    return facing(at + vec3{0.415f, 0.296f, 0.860f} * restDist(), at);
}
float Game::restDist() const { return clampf(std::max(0.30f + 0.26f * tankSize().x, tankSize().y / 0.46f), 0.24f, 0.90f); }

// ------------------------------------------------------------------------------------------- where he is
// Where his feet are while he bends over that piece of work: as near as the furniture lets him.
vec3 Game::footAt(View v) const {
    const Viewpoint e = pose(v);
    const vec3 f{std::sin(e.yaw), 0, -std::cos(e.yaw)};
    vec3 p{e.p.x - f.x * 0.17f, e.p.y, e.p.z - f.z * 0.17f};
    const float g = earth.there() ? earth.floor(p, 0, 2.6f) : -1e9f;
    p.y = g > -1e8f ? g : e.p.y - man::EYES;
    for (int i = 0; i < 12 && earth.there() && !earth.fits(p); i++) p = earth.aside({p.x - f.x * 0.04f, p.y, p.z - f.z * 0.04f}, man::STEP);
    return p;
}
// Which piece of work is within his reach from here; -1: none.
int Game::workNear(float far) const {
    if (watch_ || !earth.there()) return -1;
    int best = -1;
    for (const View v : {View::Bench, View::Pit, View::Tank, View::Desk}) {
        if (v == View::Bench ? site_ != FACTORY : v == View::Pit ? site_ != PIT : site_ != HOME || !house) continue;
        const vec3 d = footAt(v) - hero_.s.foot;
        const float l = std::hypot(d.x, d.z);
        if (std::fabs(d.y) > 0.5f || l > far) continue;
        if (v == View::Desk && best == int(View::Tank) && l > far * 0.5f) continue;
        far = l, best = int(v);
    }
    return best;
}
// He bends over it, or sits up and stands again: always the whole way, with his own body.
void Game::settle(int to, bool now) {
    if (to == hero_.at && !now) return;
    from_ = eye_, hero_.at = to, hero_.k = now ? 1.f : 0.f, hero_.hop = 0, walkV_ = {}, yawV_ = pitchV_ = 0, aiming_ = false;
    if (to >= 0) {
        const View v = View(to);
        const Viewpoint e = pose(v);
        hero_.from = hero_.s.foot, hero_.to = footAt(v), hero_.s.vy = 0, hero_.s.air = false;
        if (now) hero_.s.foot = hero_.to, eye_ = seen_ = e, zoom_ = 1;
        else aimAt(e.yaw, e.pitch, 1, 0.55f);
    } else if (!now) aimAt(eye_.yaw, clampf(eye_.pitch, -14 * DEG, 10 * DEG), 1, 0.45f);
}
// On his feet at that place, at once (the first morning, a script, a saved game).
void Game::putHim(const Viewpoint& e) {
    eye_ = seen_ = e, zoom_ = 1, aiming_ = false, walkV_ = {}, hero_ = {}, hero_.k = 1, site_ = siteAt(e.p), watch_ = false;
    for (const View v : {View::Bench, View::Pit, View::Tank, View::Desk})
        if ((int(v) < 2 || house) && length(pose(v).p - e.p) < 0.05f) { hero_.at = int(v), hero_.s.foot = hero_.to = footAt(v), safe_ = hero_.s.foot; return; }
    vec3 p = e.p;
    const float g = earth.there() ? earth.floor({p.x, p.y - 0.35f, p.z}, 0, 3.0f) : -1e9f;
    p.y = g > -1e8f ? g : e.p.y - man::EYES;
    if (earth.there()) p = earth.aside(p, man::STEP);
    hero_.s.foot = p;
    if (!earth.there() || earth.fits(p)) { eye_.p = seen_.p = p + vec3{0, man::EYES, 0}, safe_ = p; return; }
    settle(int(phase == Phase::Home && house ? View::Tank : View::Bench), true), site_ = siteAt(eye_.p), safe_ = hero_.s.foot;
}

// ------------------------------------------------------------------------------------------- looking
void Game::aimAt(float yaw, float pitch, float zoom, float sec) {
    lookFrom_ = {{zoom_, 0, 0}, eye_.yaw, eye_.pitch}, lookTo_ = {{zoom, 0, 0}, turned(eye_.yaw, yaw), pitch}, look_ = 0, lookFor_ = sec, aiming_ = true, yawV_ = pitchV_ = 0;
}
// One finger turns his head. At his work two fingers that spread let him look more closely, at whatever is between them: his eyes narrow, he
// himself stays where he is. On his way through the world they do nothing.
void Game::turnEye(const Touch& t, float dt) {
    const Touch* o = nullptr;
    bool first = true;
    for (const Touch& k : touches) if (k.role == Touch::Look && k.id != t.id && !k.up) { o = &k; if (&k < &t) first = false; }
    const float a = aspect();
    auto across = [&](float x) { return std::atan((x / a * 2 - 1) * LENS / zoom_); };
    auto along = [&](float y) { return std::atan((1 - y * 2) * LENS / (zoom_ * a)); };
    if (o) {
        const vec2 from = (t.last + o->last) * 0.5f, to = (t.p + o->last) * 0.5f;
        if (hero_.at < 0) { if (!first) return; }
        else {
            const float grow = std::max(length(t.p - o->last), 0.05f) / std::max(length(t.last - o->last), 0.05f);
            if (std::fabs(grow - 1) + length(to - from) < 0.0004f) return;
            const float x = across(from.x), y = along(from.y);
            aiming_ = false, zoom_ = clampf(zoom_ * grow, 1, CLOSEST);
            eye_.yaw += (x - across(to.x)) / std::max(std::cos(eye_.pitch), 0.35f), eye_.pitch = clampf(eye_.pitch + y - along(to.y), -88 * DEG, 88 * DEG);
            yawV_ = pitchV_ = 0;
            return;
        }
    }
    const vec2 from = t.last, to = t.p;
    if (length(to - from) > 0.004f) aiming_ = lean_ = false;       // he looks where he likes now
    // on his feet a short way of the thumb has to take him round a corner; over his work what lies under the finger nearly stays there
    const float k = sense * (hero_.at < 0 ? 2.1f : 1.25f);
    const float turn = (across(from.x) - across(to.x)) * k / std::max(std::cos(eye_.pitch), 0.35f), nod = (along(from.y) - along(to.y)) * k;
    eye_.yaw += turn, eye_.pitch = clampf(eye_.pitch + nod, -88 * DEG, 88 * DEG);
    if (dt > 0) yawV_ = lerp(yawV_, turn / dt, 0.35f), pitchV_ = lerp(pitchV_, nod / dt, 0.35f);
}
// A tap on his work while he stands beside it: he bends over it. Two quick taps there: a closer look at that spot, and back again.
void Game::tapEye(vec2 p) {
    vec3 o, d;
    ray(p, o, d);
    if (hero_.at < 0) {
        if (const int w = workNear(1.3f); w >= 0 && length(o + d * depthAt(p) + ORIGIN[site_] - pose(View(w)).p) < 1.1f) settle(w);
        return;
    }
    if (since_ >= 0.36f || length(p - tapP_) >= 0.10f) { since_ = 0, tapP_ = p; return; }
    since_ = 9;
    if (zoom_ > 1.15f) { aimAt(back_.yaw, back_.pitch, 1, 0.35f); return; }
    back_ = eye_, aimAt(std::atan2(d.x, -d.z), std::asin(clampf(d.y, -0.999f, 0.999f)), 2.2f, 0.35f);
}
// Whoever carries something toward the edge of what he sees turns his head that way.
void Game::edgePan(vec2 p, float dt) {
    float x = p.x / aspect(), push = 0, nod = 0;
    const float m = 0.13f, n = 0.07f;
    if (!buttonAt(p)) {
        push = x < m ? -(m - x) / m : x > 1 - m ? (x - 1 + m) / m : 0;
        nod = p.y < n ? (n - p.y) / n : p.y > 1 - n ? -(p.y - 1 + n) / n : 0;
    }
    edge_ = push != 0 || nod != 0 ? edge_ + dt : 0;
    const float k = smooth(0.06f, 0.40f, edge_) * dt;
    if (k <= 0) return;
    aiming_ = false;
    eye_.yaw += push * std::sqrt(std::fabs(push)) * k * 1.7f, eye_.pitch = clampf(eye_.pitch + nod * k * 0.8f, -88 * DEG, 88 * DEG);
}

// ------------------------------------------------------------------------------------------- walking
vec2 Game::stick() const {
    for (const Touch& t : touches) if (t.role == Touch::Stick) { vec2 d = (t.p - STICK) * (1 / STICK_R); const float l = length(d); return l > 1 ? d * (1 / l) : l < 0.10f ? vec2{} : d; }
    return {};
}
void Game::walk(float dt) {
    const vec2 s = stick();
    const float push = length(s);
    if (hero_.at >= 0) {
        // the stick gets him up; a thumb that only rests on it does not
        getUp_ = push > 0.3f ? getUp_ + dt : 0;
        if (getUp_ < 0.10f) return;
        settle(-1);
    }
    if (hero_.at == FREE) { if (push > 0) putHim(eye_); else return; }
    if (site_ == PIT) rim_ = brim(hero_.s.foot);
    stride_ = push > 0.94f ? stride_ + dt : std::max(0.f, stride_ - 4 * dt);
    const float v = lerp(WALK, RUN, smooth(0.5f, 1.1f, stride_)) * (push > 0 ? 0.25f + 0.75f * push : 0.f);
    const vec3 f{std::sin(eye_.yaw), 0, -std::cos(eye_.yaw)}, r{std::cos(eye_.yaw), 0, std::sin(eye_.yaw)};
    vec3 want = (f * -s.y + r * s.x) * (push > 0 ? v / push : 0.f);
    if (!earth.there()) want = {};
    walkV_ = approach(walkV_, want, hero_.s.air ? 2.5f : 12.f, dt);
    if (len2(walkV_) < 1e-5f) walkV_ = {};
    if (!earth.there()) return;
    const float was = hero_.s.foot.y;
    const bool flew = hero_.s.air;
    const float fell = hero_.s.vy;
    const vec3 p0 = hero_.s.foot;
    earth.go(hero_.s, walkV_, dt), stepAside();
    // a wall takes away what goes against it: he does not run on the spot
    const vec3 done = (hero_.s.foot - p0) * (1 / std::max(dt, 1e-4f));
    if (const float l = std::hypot(done.x, done.z); l + 0.05f < length(walkV_)) walkV_ = lerp(walkV_, vec3{done.x, 0, done.z}, 1 - std::exp(-18 * dt));
    if (!flew && !hero_.s.air) hero_.hop += was - hero_.s.foot.y;                              // a step up or down: the eyes come after it
    if (flew && !hero_.s.air) hero_.dip = std::min(0.16f, 0.035f * std::fabs(fell)), landed_ = std::fabs(fell);
    hero_.hop = clampf(hero_.hop, -0.5f, 0.5f) * std::exp(-11 * dt), hero_.dip = approach(hero_.dip, 0, 9, dt);
    // the edge of what has been built, and nobody falls out of the world
    vec3& q = hero_.s.foot;
    q.x = clampf(q.x, -178, 184), q.z = clampf(q.z, -102, 74.5f);
    if (q.y < CELLAR_Y - 1.5f || !std::isfinite(q.x + q.y + q.z)) q = safe_, hero_.s.vy = 0, hero_.s.air = false, walkV_ = {};
    else if (!hero_.s.air && (safeT_ -= dt) <= 0) { safeT_ = 0.5f; if (earth.fits(q)) safe_ = q; }
}
// People and cars are as solid as walls: he is kept a shoulder's width away from them.
void Game::stepAside() {
    vec3 q = hero_.s.foot;
    const vec3 was = q;
    for (const std::vector<Folk>* all : {&home.folk, &home.players, &home.keepers}) for (const Folk& f : *all) {
        const float dx = q.x - f.w.p.x, dz = q.z - f.w.p.z, d = std::hypot(dx, dz), r = 0.24f + 0.13f * f.tall;
        if (std::fabs(q.y - f.w.p.y) > 1.4f || d > r || d < 1e-4f) continue;
        q.x += dx / d * (r - d), q.z += dz / d * (r - d);
    }
    for (const Car& c : home.cars) {
        const vec3 f{std::cos(c.h), 0, -std::sin(c.h)}, s{-f.z, 0, f.x}, d = q - c.p;
        const float a = dot(d, f), b = dot(d, s), ia = 2.08f - std::fabs(a), ib = 1.05f - std::fabs(b);
        if (std::fabs(d.y) > 1.6f || ia <= 0 || ib <= 0) continue;
        q += ia < ib ? f * (a < 0 ? -ia : ia) : s * (b < 0 ? -ib : ib);
    }
    if (q.x == was.x && q.z == was.z) return;
    if (earth.fits(q)) hero_.s.foot = q;
}
void Game::leap(Fx& fx) {
    if (hero_.at != -1 || hero_.s.air || !earth.there()) return;
    hero_.s.air = true, hero_.s.vy = man::LEAP;
    fx.play(Snd::Swish, ear, 0.25f, 0.8f), fx.haptic(0.15f);
}

void Game::turnTo(int h, Fx& fx) {
    if (!annex || h == here_) return;
    if (autoRoof_ > 0) autoRoof_ = 0, home.openWindow(false, fx, here_);
    here_ = h, latching_ = false;
    if (hero_.at >= 0) hero_.at = -1, settle(int(View::Tank));
    fx.play(Snd::Swish, ear, 0.25f, 1.2f);
}

// What he sees of himself when he looks down: his feet do the walking, and where they are the collision says.
void Game::myself(float dt, Fx& fx) {
    const bool had = body_;
    body_ = earth.there() && hero_.at != FREE && !watch_;
    if (!body_ || dt <= 0) return;
    constexpr float TALL = man::TALL;
    const vec3 foot = hero_.s.foot;
    const float under = foot.y, high = seen_.p.y - under;
    const float yaw = PI - seen_.yaw;                               // his eyes: 0 is north, clockwise
    // his trunk is under his eyes, whatever he bends over
    const vec3 f{std::sin(seen_.yaw), 0, -std::cos(seen_.yaw)}, at{seen_.p.x - f.x * 0.17f, under, seen_.p.z - f.z * 0.17f};
    const auto ground = [&](vec3 p) { if (hero_.s.air) return under; const float g = earth.below({p.x, under + 0.45f, p.z}, 1.2f); return std::fabs(g - under) < 0.5f ? g : under; };
    if (!had || std::hypot(me_.p.x - at.x, me_.p.z - at.z) > 0.8f) stride::put(me_, at, yaw, TALL, ground);
    const vec3 v = (at - me_.p) * (1 / dt);
    // turning on the spot moves the eyes round the body, that is no walking
    const vec3 go = len2(vec3{v.x, 0, v.z}) < 0.04f ? vec3{} : vec3{v.x, 0, v.z} * std::min(1.f, 3.4f / std::hypot(v.x, v.z));
    me_.p.x = at.x, me_.p.z = at.z;
    vec3 even = lerp(vel_, go, 1 - std::exp(-dt * 12));
    vel_ = even;
    stride::step(me_, 0, yaw, TALL, dt, ground, &even);
    me_.p.x = at.x, me_.p.z = at.z;
    me_.hip = std::clamp(high - man::EYES, -0.55f, 0.02f);
    me_.look = {f.x, std::tan(std::clamp(seen_.pitch, -1.2f, 1.2f)), f.z}, me_.seen = 1;
    if (me_.landed >= 0 && me_.v > 0.25f && !hero_.s.air) fx.play(Snd::Step, me_.foot[me_.landed].at - ORIGIN[site_], 0.16f + 0.10f * sat(me_.v / 2.5f), 0.96f + 0.07f * noise1(phaseT_ * 7, 3), 2.5f);
    if (landed_ > 0) fx.play(Snd::Step, foot - ORIGIN[site_], clampf(0.10f * landed_, 0.12f, 0.6f), 0.8f, 2.5f), fx.haptic(std::min(0.5f, 0.06f * landed_)), landed_ = 0;
}
void Game::drawMyself(SceneView& v) {
    static const int model = living::model("self");
    if (!body_ || model < 0) return;
    static const std::vector<vec3> rest = [] { std::vector<vec3> r; for (const living::Bone& b : living::models()[size_t(model)].bones) r.push_back(b.head); return r; }();
    living::Figure g;
    const vec3 mid = me_.p + vec3{0, 0.8f, 0};
    const world::Place& flat_ = world::place(world::FLAT);
    const bool in = mid.x > flat_.lo.x && mid.x < flat_.hi.x && mid.z > flat_.lo.z && mid.z < flat_.hi.z && mid.y > flat_.lo.y;
    g.model = model, g.sector = site_ != HOME ? world::PLANT : in ? world::FLAT : world::under(mid), g.at = mid, g.r = 1.3f, g.probe = world::probeAt(world::Sector(g.sector), mid);
    stride::pose(me_, rest, 1.63f, g.bones);
    v.figures.push_back(std::move(g));
    for (const stride::Foot& q : me_.foot) {
        const mat3 r = toMat(axisAngle({0, 1, 0}, q.yaw));
        BoxGpu b;
        b.c = q.at + r * vec3{0, 0.045f, 0.07f} - v.origin, b.hx = 0.045f, b.ax = r.c[0], b.hy = 0.042f, b.ay = r.c[1], b.hz = 0.125f, b.az = r.c[2], v.extraBoxes.push_back(b);
    }
}

void Game::directCamera(float dt, Fx& fx) {
    cam.tanX = LENS;
    since_ += dt, ghostAsk_ = std::max(0.f, ghostAsk_ - dt);
    if (hero_.at == -1) ghost_ = false;
    if (watch_) {
        // the small camera on the shelf: it neither turns nor zooms, and it never blinks
        const vec3 t = home.plan().size();
        const vec3 at{0.30f + 0.5f * t.x, 0.20f + 0.75f * t.y, 0.52f + 0.4f * t.y}, to{annex ? 0.45f * home.second.x0 : -0.02f, t.y * 0.34f, 0.05f};
        const Viewpoint e = facing(at, to);
        cam.pos = at, cam.look(e.yaw, e.pitch, 0);
        cam.tanX = annex ? 0.80f : 0.62f, focus_ = length(to - at);
        ear = at, earRight = cam.right;
        return;
    }
    const bool free = !paused && !reel_.on && !fading_ && (phase == Phase::Work || phase == Phase::Home);
    int looking = 0;
    for (const Touch& t : touches) looking += t.role == Touch::Look;
    if (free) walk(dt);
    if (aiming_) {
        look_ += dt / std::max(lookFor_, 1e-3f);
        const float k = smooth(0, 1, look_);
        eye_.yaw = lerp(lookFrom_.yaw, lookTo_.yaw, k), eye_.pitch = lerp(lookFrom_.pitch, lookTo_.pitch, k), zoom_ = lerp(lookFrom_.p.x, lookTo_.p.x, k);
        if (look_ >= 1) aiming_ = false;
    } else if (!looking) {
        // it coasts to a stop
        eye_.yaw += yawV_ * dt, eye_.pitch = clampf(eye_.pitch + pitchV_ * dt, -88 * DEG, 88 * DEG);
        yawV_ = approach(yawV_, 0, 5.5f, dt), pitchV_ = approach(pitchV_, 0, 6.5f, dt);
    }
    if (hero_.at < 0 && !aiming_) zoom_ = approach(zoom_, 1, 9, dt);
    if (eye_.yaw > 4 * PI) eye_.yaw -= 2 * PI, lookFrom_.yaw -= 2 * PI, lookTo_.yaw -= 2 * PI, seen_.yaw -= 2 * PI;
    if (eye_.yaw < -4 * PI) eye_.yaw += 2 * PI, lookFrom_.yaw += 2 * PI, lookTo_.yaw += 2 * PI, seen_.yaw += 2 * PI;
    // His eyes are where his body carries them: over his feet, or bent over his work, and on the way from one to the other in between.
    if (hero_.at != FREE) {
        hero_.k = std::min(1.f, hero_.k + dt / 0.55f);
        const float k = smooth(0, 1, hero_.k);
        if (hero_.at >= 0) hero_.s.foot = lerp(hero_.from, hero_.to, k);
        const vec3 head = hero_.at >= 0 ? pose(View(hero_.at)).p : hero_.s.foot + vec3{0, man::EYES + hero_.hop - hero_.dip, 0};
        eye_.p = hero_.k < 1 ? lerp(from_.p, head, k) : head;
    }
    cam.tanX = LENS / zoom_;
    // hands and feet are never quite still; the picture is
    const float quick = viewT_ < 0.05f ? 1000.f : 48.f;
    seen_.p = approach(seen_.p, eye_.p, quick, dt), seen_.yaw = approach(seen_.yaw, eye_.yaw, quick, dt), seen_.pitch = approach(seen_.pitch, eye_.pitch, quick, dt);
    if (len2(seen_.p - eye_.p) > 1) seen_ = eye_;
    if (const int s = siteAt(seen_.p, site_); s != site_) moveOver(s, fx);
    myself(dt, fx);
    const float T = phaseT_ + shiftT_, calm = sat(room_ / 0.5f), jig = shake_ * 0.010f;
    shake_ = approach(shake_, 0, 6, dt);
    room_ = approach(room_, earth.there() ? earth.room(seen_.p, 0.6f) : 0.4f, 6, dt);
    const vec3 sway = vec3{0.0006f * noise1(T * 0.45f, 1), 0.0007f * std::sin(T * 1.55f), 0} * (calm / zoom_);
    // the head goes up and down with the legs, twice in a double step, and a little from side to side
    const float gait_ = body_ && !hero_.s.air && hero_.at < 0 ? sat(me_.v / 1.3f) : 0;
    cam.pos = seen_.p - ORIGIN[site_] + sway + vec3{std::cos(seen_.yaw) * std::sin(me_.ph * 2 * PI) * 0.010f, -std::cos(me_.ph * 4 * PI + 0.5f) * 0.013f, std::sin(seen_.yaw) * std::sin(me_.ph * 2 * PI) * 0.010f} * gait_ + vec3{noise1(T * 31, 8), noise1(T * 29, 9), 0} * (jig * 0.3f);
    cam.look(seen_.yaw + jig * noise1(T * 27, 10), seen_.pitch + jig * noise1(T * 25, 11), 0);
    focus_ = approach(focus_, held.kind ? std::max(0.12f, dot(held.at - cam.pos, cam.fwd)) : std::min(depthAt({aspect() / 2, 0.5f}), 4.f), 9, dt);
    ear = cam.pos, earRight = cam.right;
    // doors are pushed open by whoever comes along, and fall shut behind him
    const vec3 w = seen_.p;
    const bool out = length(vec3{w.x - HOME_DOOR.x, 0, w.z - HOME_DOOR.z}) < 1.35f && std::fabs(w.y - HOME_DOOR.y) < 1.4f, gate = std::fabs(w.x - GATE.x) < 5 && std::fabs(w.z - GATE.z) < 6 && w.y < HALL_HI.y;
    for (int i = 0; i < 2; i++) {
        // whoever is in for the day stays in until his boxes are full: the gate opens to him from outside, and from within only then
        const bool shut = phase == Phase::Work && tally.boxes < MIN_BOXES && w.z < GATE.z;
        const bool want = i ? gate && !shut : out;
        if (i) { if (gate && shut && locked_ <= 0 && !fading_) fx.play(Snd::Rattle, GATE - ORIGIN[site_], 0.5f, 0.55f, 5), fx.haptic(0.4f, 1); locked_ = gate && shut ? 1.f : std::max(0.f, locked_ - dt * 0.5f); }
        if (want != doorWant_[i] && !fading_) fx.play(i ? Snd::Rattle : Snd::Door, (i ? GATE : HOME_DOOR) - ORIGIN[site_], i ? 0.9f : 0.7f, i ? 0.7f : 1.f, i ? 5.f : 2.5f);
        doorWant_[i] = want;
        spring(doorA_[i], doorV_[i], want ? 1.f : 0.f, i ? 7.f : 30.f, i ? 5.4f : 9.f, dt);
        earth.door(i, doorA_[i] < (i ? 0.55f : 0.30f));
    }
}

// Over a border between two stages. What he holds comes along.
void Game::moveOver(int to, Fx& fx) {
    if (to == site_) return;
    if (snip.id) liftBlade(fx);
    Stage &A = of(site_), &B = of(to);
    const vec3 d = ORIGIN[site_] - ORIGIN[to];
    if (held.kind == 1) {
        if (Actor* a = A.find(held.id)) {
            phys::Body b = A.phys.bodies[size_t(a->body)];
            const mind::Place at = to == FACTORY ? mind::AT_BELT : to == PIT ? mind::AT_PIT : mind::AT_HOME;
            const vec3 f = A.foot(*a) + d;
            Actor& n = B.spawn(A.take(held.id), f, 0);
            b.p += d, b.p0 += d, b.target += d, B.phys.bodies[size_t(n.body)] = b, n.held = true, n.place = at;
        } else held = {};
    } else if (held.kind == 2 || held.kind == 3 || held.kind == 10) A.pass(held.kind, held.id, B, d);
    else if (held.kind == 18) A.podPass(B, d, to == PIT ? mind::AT_PIT : to == HOME ? mind::AT_HOME : mind::AT_LOOSE);
    held.at += d, hand_.p += d, toolAt_ += d, wipeLast_ += d, aimAt_ += d, streakA_ += d, streakB_ += d, gunP_ += d, bladeP_ += d, bladeSpot_ += d, bladeGrip_ += d;
    for (Touch& t : touches) {
        t.hit += d;
        if (t.role == Touch::Part || t.role == Touch::Glass || t.role == Touch::Pod || t.role == Touch::Heat || t.role == Touch::Cord || (t.role == Touch::Grab && !t.lifted)) t.role = Touch::Idle;
    }
    site_ = to, shown_ = 0, wipePatch_ = -1, viewT_ = 1, ramPull_ = false;
    if (to == FACTORY && !returning.empty()) bringBack();
}
