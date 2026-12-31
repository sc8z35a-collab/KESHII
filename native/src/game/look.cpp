// The eye: it stands somewhere in the world and goes where it likes. One finger turns it, two draw it nearer or push it aside,
// the ring at the lower left walks.
#include "game/game.h"
#include "render/living.h"
#include "render/world.h"

using namespace rules;
constexpr float DEG = PI / 180;
constexpr float EYE = 0.025f, UPRIGHT = 1.50f, LENS = 0.70f, REACH = 1.7f;       // how near it may come to a wall; standing; tangent of half the width: 70 degrees; how far back he steps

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

static vec3 toward(float yaw, float pitch) { return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}; }
static Viewpoint facing(vec3 at, vec3 to) {
    const vec3 f = normalize(to - at);
    return {at, std::atan2(f.x, -f.z), std::asin(clampf(f.y, -0.9995f, 0.9995f))};
}
static float turned(float from, float to) { return from + std::remainder(to - from, 2 * PI); }

// Where one stands for the bench, the basin, the glass house, the desk.
Viewpoint Game::pose(View v) const {
    switch (v) {
        case View::Bench: return {ORIGIN[FACTORY] + vec3{0, 0.20f, 0.47f}, 8 * DEG, -13 * DEG};
        case View::Pit: return {ORIGIN[PIT] + vec3{0, 0.34f, 0.46f}, 0, -21.5f * DEG};
        case View::Desk: { const vec3 at{0.05f, DESK_Y + 0.032f, 0.225f}; return facing(at + vec3{0.10f, 0.17f, 0.26f}, at); }
        case View::Street: return {{-14, HALL_Y - 0.15f + UPRIGHT, -14}, -90 * DEG, 2 * DEG};
        case View::Gate: return {GATE + vec3{1.5f, 0.35f, 9}, -8 * DEG, 2 * DEG};
        case View::Room: return {{1.9f, -0.845f + UPRIGHT, 2.2f}, -38 * DEG, -12 * DEG};
        default: break;
    }
    const TankPlan& tp = home.plan(here_);
    const vec3 at{tp.x0, tp.size().y * 0.42f, 0};
    return facing(at + vec3{0.415f, 0.296f, 0.860f} * restDist(), at);
}
float Game::restDist() const { return clampf(std::max(0.30f + 0.26f * tankSize().x, tankSize().y / 0.46f), 0.24f, 0.90f); }

void Game::glideTo(const Viewpoint& e, float sec) {
    from_ = eye_, goal_ = e, goal_.yaw = turned(eye_.yaw, e.yaw), glide_ = 0, glideFor_ = sec > 0 ? sec : clampf(0.35f + 0.16f * length(e.p - eye_.p), 0.35f, 1.8f), gliding_ = true;
    yawV_ = pitchV_ = 0, walkV_ = {}, backed_.clear();
}

// One finger turns the head, and what lies under it stays under it. Two fingers take hold of what lies between them.
void Game::turnEye(const Touch& t, float dt) {
    const Touch* o = nullptr;
    for (const Touch& k : touches) if (k.role == Touch::Look && k.id != t.id && !k.up) o = &k;
    const float a = aspect();
    if (o) {
        const float grow = std::max(length(t.last - o->last), 0.04f) / std::max(length(t.p - o->last), 0.04f);
        const vec2 from = (t.last + o->last) * 0.5f, to = (t.p + o->last) * 0.5f, d = to - from;
        if (length(d) + std::fabs(grow - 1) > 0.0004f) gliding_ = false;
        vec3 at, way;
        ray(to, at, way);
        const float k = 2 * cam.tanX / a * grasp_, on = grasp_ * (1 - grow);
        moveEye(cam.right * (-d.x * k) + cam.up * (d.y * k));
        if (on < 0) stepBack(way, -on); else moveEye(way * comeBack(on));
        grasp_ = clampf(grasp_ - on, 0.04f, 30);
        yawV_ = pitchV_ = 0;
        return;
    }
    const vec2 from = t.last, to = t.p;
    if (length(to - from) > 0.004f) gliding_ = lean_ = false;      // he looks where he likes now
    auto across = [&](float x) { return std::atan((x / a * 2 - 1) * cam.tanX); };
    auto along = [&](float y) { return std::atan((1 - y * 2) * cam.tanX / a); };
    const float turn = (across(from.x) - across(to.x)) * sense / std::max(std::cos(eye_.pitch), 0.35f), nod = (along(from.y) - along(to.y)) * sense;
    eye_.yaw += turn, eye_.pitch = clampf(eye_.pitch + nod, -88 * DEG, 88 * DEG);
    if (dt > 0) yawV_ = lerp(yawV_, turn / dt, 0.35f), pitchV_ = lerp(pitchV_, nod / dt, 0.35f);
}
// He steps back from what he looks at: not through the ceiling and not out of the room, no higher than his own eyes are, and never so far
// that nobody could tell the erasers apart.
void Game::stepBack(vec3 way, float by) {
    if (backed_.empty()) backed_.push_back(eye_);
    const vec3 from = backed_[0].p;
    const float floor = earth.there() ? earth.below(from, 6) : -1e9f, top = std::max(from.y + 0.02f, floor > -1e8f ? floor + UPRIGHT + 0.15f : from.y + 0.6f);
    const vec3 d = way * -by;
    vec3 to = eye_.p + d;
    if (const float l = length(to - from); l > REACH) to = from + (to - from) * (REACH / l);
    to.y = std::min(to.y, std::max(top, eye_.p.y));
    if (dot(to - eye_.p, d) <= 0) return;
    moveEye(to - eye_.p);
    if (length(eye_.p - backed_.back().p) > 0.012f && backed_.size() < 400) backed_.push_back(eye_);
}
// And back again the way he came, until he stands and looks exactly as he did. What is left of the movement takes him nearer.
float Game::comeBack(float by) {
    while (by > 0 && !backed_.empty()) {
        const Viewpoint& t = backed_.back();
        const vec3 d = t.p - eye_.p;
        const float l = length(d);
        float left = l;
        for (size_t i = backed_.size(); i-- > 1;) left += length(backed_[i].p - backed_[i - 1].p);
        const float go = std::min(by, l), k = left > 1e-4f ? sat(go / left) : 1.f;
        eye_.yaw += std::remainder(backed_[0].yaw - eye_.yaw, 2 * PI) * k, eye_.pitch += (backed_[0].pitch - eye_.pitch) * k;
        if (l > 1e-5f) eye_.p += d * (go / l);
        by -= go;
        if (go < l) return 0;
        if (backed_.size() == 1) eye_.p = backed_[0].p;
        backed_.pop_back();
        // there he stops for a moment, so that he does not overshoot
        if (backed_.empty()) { still_ = 0.35f; return 0; }
    }
    return still_ > 0 ? 0.f : by;
}
// Two quick taps on something: a closer look at it, and back again.
void Game::tapEye(vec2 p) {
    if (since_ >= 0.36f || length(p - tapP_) >= 0.10f) { since_ = 0, tapP_ = p; return; }
    since_ = 9;
    if (stepped_ && length(eye_.p - near_.p) < 0.06f) { glideTo(back_), stepped_ = false; return; }
    const float far = depthAt(p);
    if (far > 40) return;
    vec3 o, d;
    ray(p, o, d);
    Viewpoint to = facing(eye_.p + d * std::max(far * 0.55f, far - 0.9f), eye_.p + d * far);
    if (far < 0.10f) return;
    to.p = reached(to.p);
    if (!sound(to.p) || length(to.p - eye_.p) < 0.01f) return;
    back_ = eye_, near_ = to, stepped_ = true, glideTo(to);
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
    gliding_ = false;
    eye_.yaw += push * std::sqrt(std::fabs(push)) * k * 1.7f, eye_.pitch = clampf(eye_.pitch + nod * k * 0.8f, -88 * DEG, 88 * DEG);
}

// Moves it as far as walls and floors allow, along them where they are in the way.
void Game::moveEye(vec3 d) {
    const float l = length(d);
    if (l < 1e-6f) return;
    if (!earth.there()) { eye_.p += d; return; }
    const int n = std::clamp(int(l / 0.018f) + 1, 1, 60);
    for (int i = 0; i < n; i++) eye_.p = earth.push(eye_.p + d / float(n), EYE);
    // the edge of what has been built
    eye_.p = {clampf(eye_.p.x, -118, 52), clampf(eye_.p.y, CELLAR_Y + 0.02f, 16), clampf(eye_.p.z, -62, 12)};
}

vec3 Game::reached(vec3 to) const {
    vec3 p = eye_.p;
    if (!earth.there()) return to;
    const vec3 d = to - p;
    const int n = std::clamp(int(length(d) / 0.018f) + 1, 1, 2500);
    for (int i = 0; i < n; i++) {
        const vec3 q = earth.push(p + d / float(n), EYE);
        if (dot(q - p, d) <= 0) break;                       // it is up against something
        p = q;
    }
    return p;
}
bool Game::sound(vec3 p) const {
    if (!std::isfinite(p.x + p.y + p.z)) return false;
    return !earth.there() || (earth.room(p, EYE) > 0.3f * EYE && earth.below(p, 40, true) > -1e8f);
}

vec2 Game::stick() const {
    for (const Touch& t : touches) if (t.role == Touch::Stick) { vec2 d = (t.p - STICK) * (1 / STICK_R); const float l = length(d); return l > 1 ? d * (1 / l) : l < 0.10f ? vec2{} : d; }
    return {};
}
void Game::walk(float dt) {
    const vec2 s = stick();
    const float push = length(s);
    float lift = 0;
    for (const Touch& t : touches) if (t.role == Touch::Button) lift += t.button == B_RISE ? 1.f : t.button == B_SINK ? -1.f : 0.f;
    const float room = earth.there() ? earth.room(eye_.p, 1.6f) : 0.5f;
    const bool wide = room > 1.1f;
    // slowly among small things, at a walk through rooms, at a run along the street
    stride_ = push > 0.92f && room > 0.35f ? stride_ + dt : 0;
    const float walkV = clampf(1.15f * room + 0.03f, 0.05f, 1.45f), run = wide ? lerp(1.f, 2.4f, smooth(0.8f, 2.2f, stride_)) : 1.f;
    const vec3 f{std::sin(eye_.yaw), 0, -std::cos(eye_.yaw)}, r{std::cos(eye_.yaw), 0, std::sin(eye_.yaw)};
    vec3 want = (f * -s.y + r * s.x) * (walkV * run * (0.35f + 0.65f * push));
    if (push <= 0) want = {};
    want.y = lift * clampf(0.8f * room + 0.05f, 0.06f, 0.9f);
    if (push > 0 || lift != 0) gliding_ = lean_ = false, backed_.clear();
    walkV_ = approach(walkV_, want, 11, dt);
    if (len2(walkV_) < 1e-7f) { walkV_ = {}; ground_ = -1e9f; return; }
    moveEye(walkV_ * dt);
    // the ground goes up and down under him, and whoever strides out stands upright
    const float under = earth.there() ? earth.below(eye_.p, 6) : -1e9f;
    if (push > 0 && under > -1e8f) {
        if (ground_ > -1e8f && lift == 0 && std::fabs(under - ground_) < 0.6f) rise_ += under - ground_;
        ground_ = under;
        if (lift == 0 && stride_ > 0.7f && room > 0.40f) rise_ += (under + UPRIGHT - (eye_.p.y + rise_)) * (1 - std::exp(-2.2f * dt));
    }
    if (std::fabs(rise_) > 1e-5f) { const float step = rise_ * (1 - std::exp(-9 * dt)); rise_ -= step, moveEye({0, step, 0}); }
}

void Game::turnTo(int h, Fx& fx) {
    if (!annex || h == here_) return;
    if (autoRoof_ > 0) autoRoof_ = 0, home.openWindow(false, fx, here_);
    here_ = h, latching_ = false, glideTo(pose(View::Tank));
    fx.play(Snd::Swish, ear, 0.25f, 1.2f);
}

// The inspector's own body: it stands where he looks from, on the floor there, and its feet do the walking.
void Game::myself(float dt, Fx& fx) {
    const bool had = body_;
    const float under = earth.there() ? earth.below(seen_.p, 2.4f) : -1e9f, high = seen_.p.y - under;
    body_ = under > -1e8f && high > 0.95f && high < 1.75f && !watch_ && !gliding_;
    if (!body_ || dt <= 0) return;
    constexpr float TALL = 1.63f;
    const float yaw = PI - seen_.yaw;                               // his eyes: 0 is north, clockwise
    const vec3 f{std::sin(seen_.yaw), 0, -std::cos(seen_.yaw)}, at{seen_.p.x - f.x * 0.17f, under, seen_.p.z - f.z * 0.17f};
    const auto ground = [&](vec3 p) { const float g = earth.below({p.x, under + 0.45f, p.z}, 1.2f); return std::fabs(g - under) < 0.5f ? g : under; };
    if (!had || std::hypot(me_.p.x - at.x, me_.p.z - at.z) > 0.8f) stride::put(me_, at, yaw, TALL, ground);
    const vec3 v = (at - me_.p) * (1 / dt);
    // turning on the spot moves the eyes round the body, that is no walking
    const vec3 go = len2(vec3{v.x, 0, v.z}) < 0.04f ? vec3{} : vec3{v.x, 0, v.z} * std::min(1.f, 2.4f / std::hypot(v.x, v.z));
    me_.p.x = at.x, me_.p.z = at.z;
    vec3 even = lerp(vel_, go, 1 - std::exp(-dt * 12));
    vel_ = even;
    stride::step(me_, 0, yaw, TALL, dt, ground, &even);
    me_.p.x = at.x, me_.p.z = at.z;
    me_.hip = std::clamp(high - 1.50f, -0.55f, 0.02f);
    me_.look = {f.x, std::tan(std::clamp(seen_.pitch, -1.2f, 1.2f)), f.z}, me_.seen = 1;
    if (me_.landed >= 0 && me_.v > 0.25f) fx.play(Snd::Step, me_.foot[me_.landed].at - ORIGIN[site_], 0.16f + 0.10f * sat(me_.v / 1.5f), 0.96f + 0.07f * noise1(phaseT_ * 7, 3));
}
void Game::drawMyself(SceneView& v) {
    static const int model = living::model("self");
    if (!body_ || model < 0) return;
    static const std::vector<vec3> rest = [] { std::vector<vec3> r; for (const living::Bone& b : living::models()[size_t(model)].bones) r.push_back(b.head); return r; }();
    living::Figure g;
    const vec3 mid = me_.p + vec3{0, 0.8f, 0};
    const world::Place& flat_ = world::place(world::FLAT);
    const bool in = mid.x > flat_.lo.x && mid.x < flat_.hi.x && mid.z > flat_.lo.z && mid.z < flat_.hi.z && mid.y > flat_.lo.y;
    g.model = model, g.sector = site_ != HOME ? world::PLANT : in ? world::FLAT : world::TOWN, g.at = mid, g.r = 1.3f, g.probe = world::probeAt(world::Sector(g.sector), mid);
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
    since_ += dt, still_ = std::max(0.f, still_ - dt);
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
    if (gliding_) {
        glide_ += dt / glideFor_;
        const float k = smooth(0, 1, glide_);
        eye_.p = lerp(from_.p, goal_.p, k), eye_.yaw = lerp(from_.yaw, goal_.yaw, k), eye_.pitch = lerp(from_.pitch, goal_.pitch, k);
        if (glide_ >= 1) { gliding_ = false; if (earth.there()) eye_.p = earth.push(eye_.p, EYE); }
    } else if (!looking) {
        // it coasts to a stop
        eye_.yaw += yawV_ * dt, eye_.pitch = clampf(eye_.pitch + pitchV_ * dt, -88 * DEG, 88 * DEG);
        yawV_ = approach(yawV_, 0, 5.5f, dt), pitchV_ = approach(pitchV_, 0, 6.5f, dt);
    }
    if (eye_.yaw > 4 * PI) eye_.yaw -= 2 * PI, from_.yaw -= 2 * PI, goal_.yaw -= 2 * PI, seen_.yaw -= 2 * PI;
    if (eye_.yaw < -4 * PI) eye_.yaw += 2 * PI, from_.yaw += 2 * PI, goal_.yaw += 2 * PI, seen_.yaw += 2 * PI;
    // Wherever a glide was broken off, or whatever has been moved over it: never out of a wall, and never from under the floor.
    if (!gliding_ && earth.there()) {
        if (sound(eye_.p)) safe_ = eye_.p, safeSet_ = true;
        else if (const vec3 q = earth.push(eye_.p, EYE); safeSet_ && length(safe_ - q) < 0.05f && sound(q)) eye_.p = safe_ = q;
        else if (safeSet_ && sound(safe_)) eye_.p = seen_.p = safe_, walkV_ = {}, rise_ = 0;
        else eye_ = seen_ = pose(phase == Phase::Home ? View::Tank : View::Bench), walkV_ = {}, rise_ = 0;
    }
    // hands and feet are never quite still; the picture is
    const float quick = viewT_ < 0.05f ? 1000.f : 42.f;
    seen_.p = approach(seen_.p, eye_.p, quick, dt), seen_.yaw = approach(seen_.yaw, eye_.yaw, quick, dt), seen_.pitch = approach(seen_.pitch, eye_.pitch, quick, dt);
    if (len2(seen_.p - eye_.p) > 1) seen_ = eye_;
    if (const int s = siteAt(seen_.p, site_); s != site_) moveOver(s, fx);
    myself(dt, fx);
    const float T = phaseT_ + shiftT_, calm = sat(room_ / 0.5f), jig = shake_ * 0.010f;
    shake_ = approach(shake_, 0, 6, dt);
    room_ = approach(room_, earth.there() ? earth.room(seen_.p, 0.6f) : 0.4f, 6, dt);
    const vec3 sway = vec3{0.0006f * noise1(T * 0.45f, 1), 0.0007f * std::sin(T * 1.55f), 0} * calm;
    // the head goes up and down with the legs, twice in a double step, and a little from side to side
    const float gait_ = body_ ? sat(me_.v / 1.3f) : 0;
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
        if (i) { if (gate && shut && locked_ <= 0 && !fading_) fx.play(Snd::Rattle, GATE - ORIGIN[site_], 0.5f, 0.55f), fx.haptic(0.4f, 1); locked_ = gate && shut ? 1.f : std::max(0.f, locked_ - dt * 0.5f); }
        if (want != doorWant_[i] && !fading_) fx.play(i ? Snd::Rattle : Snd::Door, (i ? GATE : HOME_DOOR) - ORIGIN[site_], i ? 0.9f : 0.7f, i ? 0.7f : 1.f);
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
// A second finger comes down: how far away is what the two of them take hold of?
void Game::grip(const Touch& t) {
    for (const Touch& k : touches) if (k.role == Touch::Look && k.id != t.id && !k.up) { grasp_ = clampf(depthAt((k.p + t.p) * 0.5f), 0.04f, 12); return; }
}
