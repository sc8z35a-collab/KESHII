// The eye: one gaze for everything on the bench, turned by a finger, drawn nearer by two.
#include "game/game.h"

using namespace rules;
constexpr float DEG = PI / 180;

struct Reach { float yaw0, yaw1, down, up; };              // how far the head turns; up: the highest thing that can come into sight
static const Reach REACH[2] = {{-52 * DEG, 82 * DEG, -62 * DEG, 49 * DEG}, {-58 * DEG, 58 * DEG, -44 * DEG, 27 * DEG}};      // over the pit's rim there is only darkness
static const Gaze REST[2] = {{8.0f * DEG, -13.0f * DEG, 0.6745f}, {0, -21.5f * DEG, 0.750f}};
constexpr float LENS_NEAR = 0.115f, LENS_FAR = 0.92f;      // tangent of half the width: 13 to 85 degrees

Gaze Game::restGaze(bool below) { return REST[below]; }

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

// One finger turns the head, and what lies under it stays under it. Two fingers also draw things nearer.
void Game::turnEye(const Touch& t, float dt) {
    const Touch* o = nullptr;
    for (const Touch& k : touches) if (k.role == Touch::Look && k.id != t.id && !k.up) o = &k;
    vec2 from = t.last, to = t.p;
    float grow = 1;
    if (o) {
        grow = std::max(length(t.last - o->last), 0.04f) / std::max(length(t.p - o->last), 0.04f);
        from = (t.last + o->last) * 0.5f, to = (t.p + o->last) * 0.5f;
    }
    glide_ = 0;
    vec2 d = to - from;
    if (atHome()) {
        dist_ = clampf(dist_ * grow, 0.11f, 1.30f);
        if (o) {                                           // two fingers also shift what is looked at
            float k = 2 * cam.tanX / aspect() * dist_;
            pan_.y = clampf(pan_.y + d.y * k, -0.22f, 0.30f);
            vec3 side = cam.right * (-d.x * k);
            pan_.x = clampf(pan_.x + side.x, -0.34f, 0.34f), pan_.z = clampf(pan_.z + side.z, -0.10f, 0.34f);
            orbitV_ = tiltV_ = 0;
            return;
        }
        float turn = -d.x * 2.4f, nod = -d.y * 1.9f;
        orbit_ += turn, tilt_ = clampf(tilt_ + nod, -1.48f, 1.05f);
        if (dt > 0) orbitV_ = lerp(orbitV_, turn / dt, 0.3f), tiltV_ = lerp(tiltV_, nod / dt, 0.3f);
        return;
    }
    if (ghost_ && o) {                                     // only looking on: two fingers walk, apart they step closer
        const float k = 2 * cam.tanX / aspect() * std::max(focus_, 0.15f);
        stray_ = stray_ + cam.right * (-d.x * k) + cam.up * (d.y * k) + cam.fwd * ((1 / grow - 1) * std::max(focus_, 0.12f));
        yawV_ = pitchV_ = 0;
        return;
    }
    Gaze& g = gaze();
    const Reach& r = REACH[view == View::Pit];
    const float was = g.lens, a = aspect();
    if (length(d) > 0.004f || std::fabs(grow - 1) > 0.01f) lean_ = false;      // he looks where he likes now
    g.lens = clampf(g.lens * grow, LENS_NEAR, LENS_FAR);
    auto across = [&](float x, float k) { return std::atan((x / a * 2 - 1) * k); };
    auto along = [&](float y, float k) { return std::atan((1 - y * 2) * k / a); };
    float gain = o ? 1.f : lerp(1.f, 1.35f, sat((g.lens - 0.25f) / 0.42f));
    float turn = (across(from.x, was) - across(to.x, g.lens)) * gain / std::max(std::cos(g.pitch), 0.5f);
    float nod = (along(from.y, was) - along(to.y, g.lens)) * gain;
    // the neck stiffens beyond its reach
    float top = r.up - std::atan(g.lens / a);
    if ((g.yaw > r.yaw1 && turn > 0) || (g.yaw < r.yaw0 && turn < 0)) turn *= 0.25f;
    if ((g.pitch > top && nod > 0) || (g.pitch < r.down && nod < 0)) nod *= 0.25f;
    g.yaw += turn, g.pitch += nod;
    if (o) yawV_ = pitchV_ = 0;
    else if (dt > 0) yawV_ = lerp(yawV_, turn / dt, 0.35f), pitchV_ = lerp(pitchV_, nod / dt, 0.35f);
}
// Two quick taps on nothing in particular: a closer look at that spot, and back again.
void Game::tapEye(vec2 p) {
    if (since_ < 0.36f && length(p - tapP_) < 0.10f) {
        since_ = 9;
        if (atHome()) { distTo_ = dist_ > 0.30f ? dist_ * 0.5f : restDist(); glide_ = 1; return; }
        const Gaze &g = gaze(), &rest = REST[view == View::Pit];
        goal_ = g;
        if (g.lens > rest.lens * 0.7f) {
            float a = aspect();
            goal_.lens = rest.lens * 0.40f;
            goal_.yaw += std::atan((p.x / a * 2 - 1) * g.lens) * 0.95f, goal_.pitch += std::atan((1 - p.y * 2) * g.lens / a) * 0.95f;
        } else goal_.lens = rest.lens;
        glide_ = 1, yawV_ = pitchV_ = 0;
    } else since_ = 0, tapP_ = p;
}
// Whoever carries something toward the edge of what he sees turns his head that way.
void Game::edgePan(vec2 p, float dt) {
    float x = p.x / aspect(), push = 0, nod = 0;
    const float m = 0.15f, n = 0.07f;
    if (!buttonAt(p)) {
        push = x < m ? -(m - x) / m : x > 1 - m ? (x - 1 + m) / m : 0;
        nod = p.y < n ? (n - p.y) / n : p.y > 1 - n ? -(p.y - 1 + n) / n : 0;
    }
    edge_ = push != 0 || nod != 0 ? edge_ + dt : 0;
    float k = smooth(0.06f, 0.40f, edge_) * dt;
    if (atHome()) {
        // at home the hand moves on to the desk or back up to the glass house
        pan_.y = clampf(pan_.y + nod * k * 0.22f, -0.22f, 0.30f), pan_.z = clampf(pan_.z - nod * k * 0.22f, -0.10f, 0.34f);
        orbit_ += push * k * 1.1f;
        return;
    }
    Gaze& g = gaze();
    const Reach& r = REACH[view == View::Pit];
    g.yaw = clampf(g.yaw + push * std::sqrt(std::fabs(push)) * k * 1.7f, r.yaw0, r.yaw1);
    g.pitch = clampf(g.pitch + nod * k * 0.7f, r.down, r.up - std::atan(g.lens / aspect()));
}

float Game::restDist() const { return view == View::Desk ? 0.44f : clampf(std::max(0.42f + 0.35f * tankSize().x, tankSize().y / 0.34f), 0.3f, 1.15f); }

void Game::turnTo(int h, Fx& fx) {
    if (!annex || h == here_) return;
    if (autoRoof_ > 0) autoRoof_ = 0, home.openWindow(false, fx, here_);
    here_ = h, latching_ = false, pan_ = {}, distTo_ = restDist(), glide_ = 1;
    fx.play(Snd::Swish, ear, 0.25f, 1.2f);
}

void Game::directCamera(float dt) {
    if (view == View::Watch) {
        // the small camera on the shelf: it neither turns nor zooms, and it never blinks
        const vec3 t = home.plan().size();
        const vec3 at{0.30f + 0.5f * t.x, 0.20f + 0.75f * t.y, 0.52f + 0.4f * t.y}, to{annex ? 0.45f * home.second.x0 : -0.02f, t.y * 0.34f, 0.05f}, f = normalize(to - at);
        cam.pos = pos_ = at;
        cam.look(std::atan2(f.x, -f.z), std::asin(f.y), 0);
        cam.tanX = tan_ = annex ? 0.80f : 0.62f, focus_ = length(to - at), aperture_ = 0;
        ear = at, earRight = cam.right;
        return;
    }
    int looking = 0;
    for (const Touch& t : touches) looking += t.role == Touch::Look;
    const float T = phaseT_ + shiftT_;
    since_ += dt;
    vec3 sway{0.0007f * noise1(T * 0.45f, 1), 0.0009f * std::sin(T * 1.55f) + 0.0006f * noise1(T * 0.6f, 2), 0};
    float roll = 0.0015f * noise1(T * 0.5f, 5), jig = shake_ * 0.010f;
    shake_ = approach(shake_, 0, 6, dt);
    float yaw = 0, pitch = 0, tanX = std::tan(27 * DEG), aim = 0.47f, open = 0;
    if (atHome()) {
        if (!looking) {
            orbit_ += orbitV_ * dt, orbitV_ = approach(orbitV_, 0, 3.0f, dt);
            tilt_ = clampf(tilt_ + tiltV_ * dt, -1.48f, 1.05f), tiltV_ = approach(tiltV_, 0, 4.0f, dt);
        }
        if (glide_ > 0) dist_ = approach(dist_, distTo_, 8, dt), glide_ = std::fabs(dist_ - distTo_) < 0.002f ? 0.f : glide_;
        vec3 at = (view == View::Desk ? vec3{0.05f, DESK_Y + 0.032f, 0.225f} : vec3{home.plan(here_).x0, tankSize().y * 0.42f, 0}) + pan_;
        look_ = approach(look_, at, looking || held.kind ? 16 : 6, dt);
        vec3 back{std::sin(orbit_) * std::cos(tilt_), -std::sin(tilt_), std::cos(orbit_) * std::cos(tilt_)};
        vec3 want = look_ + back * dist_;
        // the room has a floor and walls
        want = {clampf(want.x, -1.5f, 1.5f), clampf(want.y, -0.70f, 1.1f), clampf(want.z, -0.60f, 1.6f)};
        pos_ = approach(pos_, want, viewT_ < 0.05f ? 1000 : 18, dt);
        vec3 f = normalize(look_ - pos_);
        yaw = std::atan2(f.x, -f.z), pitch = std::asin(clampf(f.y, -0.999f, 0.999f));
        tanX = std::tan(26 * DEG), aim = length(look_ - pos_), open = 0.05f;
    } else {
        const bool pitView = view == View::Pit;
        Gaze& g = gaze();
        const Reach& r = REACH[pitView];
        float top = r.up - std::atan(g.lens / aspect());
        if (glide_ > 0) {
            g.yaw = approach(g.yaw, goal_.yaw, 8, dt), g.pitch = approach(g.pitch, goal_.pitch, 8, dt), g.lens = approach(g.lens, goal_.lens, 8, dt);
            if (std::fabs(g.lens - goal_.lens) < 0.002f && std::fabs(g.yaw - goal_.yaw) < 0.002f) glide_ = 0;
        }
        if (!looking) {
            // it coasts to a stop, and comes back from where it cannot stay
            g.yaw += yawV_ * dt, g.pitch += pitchV_ * dt;
            bool out = g.yaw < r.yaw0 || g.yaw > r.yaw1, off = g.pitch < r.down || g.pitch > top;
            yawV_ = approach(yawV_, 0, out ? 14 : 2.9f, dt), pitchV_ = approach(pitchV_, 0, off ? 14 : 3.6f, dt);
            if (out) g.yaw = approach(g.yaw, clampf(g.yaw, r.yaw0, r.yaw1), 10, dt);
            if (off) g.pitch = approach(g.pitch, clampf(g.pitch, r.down, top), 10, dt);
        }
        float quick = viewT_ < 0.05f ? 1000.f : 34.f;
        seen_.yaw = approach(seen_.yaw, g.yaw, quick, dt), seen_.pitch = approach(seen_.pitch, g.pitch, quick, dt), seen_.lens = approach(seen_.lens, g.lens, quick, dt);
        yaw = seen_.yaw, pitch = seen_.pitch, tanX = seen_.lens;
        pos_ = pitView ? vec3{0, 0.34f, 0.46f} : vec3{0, 0.2f, 0.47f};
        if (!ghost_) stray_ = approach(stray_, vec3{}, 9, dt);
        else {
            const vec3 lo = pitView ? vec3{-0.26f, 0.035f, -0.16f} : vec3{-0.62f, 0.035f, 0.10f}, hi = pitView ? vec3{0.26f, 0.42f, 0.50f} : vec3{0.62f, 0.42f, 0.60f};
            for (int i = 0; i < 3; i++) stray_[i] = clampf(pos_[i] + stray_[i], lo[i], hi[i]) - pos_[i];
        }
        pos_ = pos_ + stray_;
        // sharp where the bench or the wall behind it is met
        float down = std::sin(pitch), reach = down < -0.05f ? (0.03f - pos_.y) / down : 9;
        aim = clampf(reach, 0.15f, 1.1f);
    }
    if (held.kind) aim = lerp(aim, std::max(0.12f, dot(held.at - cam.pos, cam.fwd)), 0.9f), open = held.close > 0.5f ? 0.10f : 0.13f;
    // a far lens shows less that is out of focus than a near one only because of the size of the picture
    open *= std::min(1.f, tanX / 0.51f);
    tan_ = approach(tan_, tanX, viewT_ < 0.05f ? 1000 : 34, dt), focus_ = approach(focus_, aim, 9, dt), aperture_ = approach(aperture_, open, 5, dt);
    float calm = std::min(1.f, tanX / 0.45f);              // breathing must not shake a far lens
    cam.pos = pos_ + sway * calm + vec3{noise1(T * 31, 8), noise1(T * 29, 9), 0} * (jig * 0.3f * calm);
    cam.look(yaw + jig * calm * noise1(T * 27, 10), pitch + jig * calm * noise1(T * 25, 11), roll);
    cam.tanX = tan_;
    ear = cam.pos, earRight = cam.right;
}
