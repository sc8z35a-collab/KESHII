// The park (REQUIREMENTS 693): children on the swings and the slide, at tag, with a ball and in the sand; their mothers, and the old ones on the benches.
// Nobody is there for decoration only: each has a body that does what it is doing, and it is there only while somebody is near enough to see it.
#include <algorithm>
#include <cmath>

#include "game/folk.h"
#include "game/road.h"
#include "game/stage.h"
#include "render/living.h"
#include "render/world.h"

namespace {
using namespace folk;
constexpr float G = road::LEVEL + 0.05f, GRAVITY = 9.81f;
float flat2(vec3 a, vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float wrap(float a) { return std::remainder(a, 2 * PI); }
vec3 at(float x, float y, float h = 0) { return {x, G + h, -y}; }                  // as the park was built: x east, y north
float facing(float x, float y) { return std::atan2(x, -y); }
vec3 ahead(float yaw) { return {std::sin(yaw), 0, std::cos(yaw)}; }
vec3 lefts(float yaw) { return {std::cos(yaw), 0, -std::sin(yaw)}; }
struct Role { Job job; int type; float small, x, y, yaw, t; };
constexpr float S = 0, N = PI, E = PI / 2, W = -PI / 2;                               // which way one looks
const Role ROLES[] = {
    {SWING, GIRL, .88f, 61.85f, 36.8f, S, 0}, {SWING, BOY, .84f, 63.35f, 36.8f, S, 1.1f}, {SWING, GIRL, .76f, 61.85f, 26.2f, N, .6f},
    {SLIDE, BOY, .80f, 55.6f, 33.0f, N, 0}, {SLIDE, GIRL, .84f, 53.6f, 39.4f, S, 9},
    {TAG, BOY, 1, 54, 76, 0, 0}, {TAG, GIRL, .96f, 61, 79, 0, 0}, {TAG, BOY, .90f, 58, 72, 0, 0}, {TAG, GIRL, .86f, 63, 74, 0, 0},
    {BALL, BOY, .97f, 54.5f, 62, 0, 0}, {BALL, BOY, .92f, 62.5f, 64.5f, 0, 0},
    {SAND, GIRL, .70f, 56.9f, 39.6f, facing(.6f, -.8f), 0}, {SAND, BOY, .68f, 57.9f, 38.9f, facing(-.7f, .7f), 1.7f},
    {RIDE, BOY, .70f, 57.5f, 22.6f, 0, 0},
    {BENCH, GRANDPA, 1, 66.9f, 34.0f, W, 0}, {BENCH, MOTHER, 1, 66.9f, 27.0f, W, 2}, {BENCH, GRANNY, 1, 60.5f, 20.4f, N, 1},
    {CHAT, MOTHER, 1, 64.9f, 30.2f, facing(.2f, .98f), 0}, {CHAT, NEIGHBOUR, 1, 65.1f, 31.2f, facing(-.2f, -.98f), 1.5f},
};
constexpr int ROLES_ = int(sizeof ROLES / sizeof *ROLES);
constexpr float CHAIN = 1.93f, BAR = 2.4f;
float swingOf(const Folk& f) { return f.tempo * std::sin(f.t * std::sqrt(GRAVITY / (CHAIN - 0.25f))); }
// The way round the slide: up the steps, down the chute, back along the side.
constexpr float CHUTE[][2] = {{34.58f, 2.30f}, {34.20f, 2.18f}, {31.90f, .55f}, {31.40f, .33f}, {30.70f, .28f}};
}  // namespace

void Stage::play(float dt, Fx& fx) {
    const vec3 mid = at(62, 45);
    const bool day = sunHour > 7.5f && sunHour < 18.2f;
    if (players.empty() ? !day || flat2(watcher, mid) > 95 || living::models().empty() : flat2(watcher, mid) > 110 || (!day && flat2(watcher, mid) > 60)) { players.clear(); return; }
    Rng& why = rng;
    if (players.size() != size_t(ROLES_)) {
        players.assign(size_t(ROLES_), {});
        for (int i = 0; i < ROLES_; i++) {
            const Role& r = ROLES[i];
            Folk& f = players[size_t(i)];
            f.id = r.type, f.model = living::model(TYPE[r.type].name), f.tall = TYPE[r.type].tall * r.small, f.job = r.job, f.turn = i * 7 + 1, f.t = r.t, f.pace = TYPE[r.type].pace, f.look = why.range(1, 5);
            f.tempo = r.job == SWING ? why.range(0.35f, 0.75f) : 1, f.goal = at(r.x, r.y), f.step = 0;
            stride::put(f.w, at(r.x, r.y), r.yaw, f.tall, groundAt);
        }
        ball = {}, ball.p = at(58, 63, 0.11f), ball.to = 9;
    }
    static const stride::Ground flatG = [](vec3) { return G; };
    // somebody runs: as fast as asked for, turning as fast as legs can
    const auto run = [&](Folk& f, vec3 want, float grip) {
        const vec3 now = ahead(f.w.yaw) * f.w.v;
        vec3 v = now + (want - now) * std::min(1.f, dt * grip);
        v.y = 0;
        f.w.p += v * dt;
        const float s = length(v);
        stride::step(f.w, s, s > 0.15f ? std::atan2(v.x, v.z) : f.w.yaw, f.tall, dt, f.job == SLIDE ? stride::Ground(groundAt) : flatG, &v);
        if (s > 0.15f) f.w.yaw = f.w.yaw + wrap(std::atan2(v.x, v.z) - f.w.yaw) * std::min(1.f, dt * 9);
        if (f.w.landed >= 0 && flat2(f.w.p, watcher) < 10 && s > 0.5f) fx.play(Snd::Step, f.w.foot[f.w.landed].at, 0.30f + 0.10f * s, why.range(1.1f, 1.35f), 2.2f);
    };
    const auto watch = [&](Folk& f, vec3 p, float much) {
        const float e = 1 - std::exp(-dt * 5);
        const vec3 d = p - (f.w.p + vec3{0, 0.9f * f.tall, 0});
        if (len2(d) > 1e-4f) f.w.look = normalize(f.w.look + (normalize(d) - f.w.look) * e);
        f.w.seen += (much - f.w.seen) * e;
    };
    for (int i = 0; i < int(players.size()); i++) {
        Folk& f = players[size_t(i)];
        f.t += dt, f.look -= dt;
        if (f.look < 0) f.look = why.range(3, 9);
        const bool sees = flat2(f.w.p, watcher) < 7 && f.look < 1.8f;                   // now and then a look at the stranger
        switch (f.job) {
            case SWING: {
                const float a = swingOf(f);
                if (why.chance(dt * 0.05f)) f.tempo = std::clamp(f.tempo + why.range(-0.2f, 0.2f), 0.18f, 0.85f);
                f.w.breath += dt;
                // the chains creak at the turning points
                if (const float v = std::cos(f.t * std::sqrt(GRAVITY / (CHAIN - 0.25f))); (v > 0) != (f.noise > 0)) { f.noise = v; if (flat2(f.goal, watcher) < 9) fx.play(Snd::Creak, f.goal + vec3{0, BAR, 0}, 0.22f + 0.2f * f.tempo, why.range(1.5f, 1.8f), 2.0f); }
                watch(f, sees ? watcher : f.goal + ahead(f.w.yaw) * 6 + vec3{0, 1.0f + a, 0}, 0.8f);
                break;
            }
            case SLIDE: {
                // 0 to the foot of the steps 1 up 2 sits down 3 slides 4 gets up 5 back
                const Folk* other = nullptr;
                for (const Folk& o : players) if (o.job == SLIDE && &o != &f) other = &o;
                const vec3 p = f.w.p;
                if (f.step == 0 || f.step == 5) {
                    const vec3 to = f.step == 5 ? at(55.3f, 31.0f) : p.z < -37.95f ? at(53.6f, 38.2f) : at(55.3f, 39.0f);
                    const bool queue = f.step == 0 && p.z < -38.4f && other && (other->step == 1 || other->step == 2);
                    vec3 d = to - p;
                    d.y = 0;
                    const float l = length(d);
                    run(f, queue || l < 0.05f ? vec3{} : d * (std::min(2.3f, 0.6f + l * 2) / l), 6);
                    if (l < 0.3f) { if (f.step == 5) f.step = 0; else if (p.z < -37.9f && flat2(to, at(53.6f, 38.2f)) < 0.1f && !queue) f.step = 1, f.t = 0; }
                    watch(f, sees ? watcher : queue && other ? other->w.p + vec3{0, 0.8f, 0} : p + ahead(f.w.yaw) * 3 + vec3{0, 0.5f, 0}, 0.7f);
                } else if (f.step == 1) {                                    // the steps, and the boards above
                    run(f, vec3{(53.6f - p.x) * 2, 0, 0.85f}, 7), watch(f, at(53.6f, 30, 2.0f), 0.5f);
                    if (p.z > -35.0f) f.step = 2, f.t = 0;
                } else if (f.step == 2) { run(f, {}, 8); if (f.t > 1.0f) f.step = 3, f.t = 0, f.along = 0, f.noise = 0.5f; }
                else if (f.step == 3) {
                    // downhill it gets faster, and the flat piece at the end brakes it
                    const float y = CHUTE[0][0] - f.along;
                    f.noise = std::clamp(f.noise + (y > 31.9f ? 3.2f : -6.5f) * dt, 0.35f, 4.2f), f.along += f.noise * dt;
                    if (f.along > CHUTE[0][0] - CHUTE[4][0]) { f.step = 4, f.t = 0, f.noise = 0; stride::put(f.w, at(53.6f, 30.35f), S, f.tall, flatG); }
                    else f.w.p = at(53.6f, y), f.w.yaw = S;
                } else if (f.t > 0.7f) f.step = 5;
                break;
            }
            case TAG: {
                const int it = 5 + int(ball.rest) % 4;                // (kept with the ball: whose turn it is)
                Folk& who = players[size_t(it)];
                const vec3 c = at(58.2f, 76);
                vec3 want{};
                if (i == it) {
                    const Folk* prey = nullptr;
                    for (int k = 5; k < 9; k++) if (k != it && (!prey || flat2(players[size_t(k)].w.p, f.w.p) < flat2(prey->w.p, f.w.p))) prey = &players[size_t(k)];
                    const float d = flat2(prey->w.p, f.w.p);
                    if (f.wait > 0) f.wait -= dt;
                    else {
                        vec3 to = prey->w.p + ahead(prey->w.yaw) * (prey->w.v * std::min(0.5f, d * 0.12f)) - f.w.p;
                        to.y = 0, want = normalize(to) * (3.55f * f.tall / 1.36f);
                        if (d < 0.62f) { ball.rest = float(int(prey - players.data()) - 5), players[size_t(prey - players.data())].wait = 1.6f; if (flat2(f.w.p, watcher) < 12) fx.play(Snd::Pat, prey->w.p + vec3{0, 1, 0}, 0.5f, 1.1f, 2.5f); }
                    }
                    watch(f, prey->w.p + vec3{0, 0.9f, 0}, 1);
                } else {
                    vec3 from = f.w.p - who.w.p;
                    from.y = 0;
                    const float d = length(from);
                    if (d < 6.5f) want = from * (3.3f * f.tall / 1.36f / std::max(d, 0.1f));
                    else if (d < 9) want = from * (1.2f / d);
                    // along the edge of the meadow instead of out of it, and round one another
                    vec3 in = c - f.w.p;
                    in.y = 0;
                    const float ex = smooth(5.0f, 7.4f, std::fabs(in.x)), ez = smooth(4.6f, 7.2f, std::fabs(in.z));
                    want += vec3{sgn(in.x) * ex * 4.2f, 0, sgn(in.z) * ez * 4.2f};
                    if (ex + ez > 0.8f && d < 4) want += vec3{from.z, 0, -from.x} * ((f.id + i) % 2 ? 1.f : -1.f) * (1.8f / std::max(d, 0.5f));
                    for (const Folk& o : players) if (&o != &f && flat2(o.w.p, f.w.p) < 1.2f) { const vec3 q = f.w.p - o.w.p; want += vec3{q.x, 0, q.z} * 1.5f; }
                    if (const float l = length(want), most = 3.5f * f.tall / 1.36f; l > most) want = want * (most / l);
                    watch(f, who.w.p + vec3{0, 0.9f, 0}, 0.9f);
                }
                run(f, want, 5);
                break;
            }
            case BALL: {
                // whoever it is rolling to goes to meet it, stops it and plays it back
                const bool mine = ball.to == i;
                const Folk& mate = players[size_t(i == 9 ? 10 : 9)];
                const vec3 home_ = f.goal;
                vec3 want{};
                if (mine) {
                    const float d = flat2(ball.p, f.w.p), v = length(ball.v);
                    const vec3 to = ball.p + ball.v * std::min(0.8f, d * 0.2f) - f.w.p;
                    if (d > 0.42f || f.wait <= 0) { want = vec3{to.x, 0, to.z}; const float l = length(want); want = l > 0.05f ? want * (std::min(3.0f, 0.5f + 2.2f * l) / l) : vec3{}; }
                    if (d < 0.45f) {
                        if (f.wait <= 0) { f.wait = why.range(0.5f, 1.3f), ball.v = ball.v * 0.1f; if (flat2(f.w.p, watcher) < 14) fx.play(Snd::Thud, ball.p, 0.25f + 0.05f * v, 1.7f, 3.0f); }
                        else if ((f.wait -= dt) <= 0) {
                            vec3 way = mate.w.p + lefts(mate.w.yaw) * why.range(-1.3f, 1.3f) - ball.p;
                            way.y = 0;
                            const float l = length(way);
                            ball.v = way * ((1.9f + 0.62f * l) / std::max(l, 0.5f)) + vec3{0, why.chance(0.35f) ? why.range(1.2f, 2.6f) : 0.f, 0}, ball.to = i == 9 ? 10 : 9, f.w.yaw = std::atan2(way.x, way.z), f.step = 1, f.t = 0;
                            if (flat2(f.w.p, watcher) < 18) fx.play(Snd::Punch, ball.p, 0.55f, 1.25f, 4.5f);
                        }
                    }
                } else { const vec3 d{home_.x - f.w.p.x, 0, home_.z - f.w.p.z}; if (length(d) > 1.2f) want = d * (1.3f / length(d)); }
                run(f, want, 7);
                if (f.w.v < 0.2f) f.w.yaw = f.w.yaw + wrap(std::atan2(ball.p.x - f.w.p.x, ball.p.z - f.w.p.z) - f.w.yaw) * std::min(1.f, dt * 4);
                watch(f, sees && !mine ? watcher : ball.p, 1);
                if (f.t > 0.45f) f.step = 0;
                break;
            }
            case SAND: case RIDE: case BENCH: case CHAT:
                f.w.sway += dt, f.w.breath += dt * 0.28f;
                if (f.job == CHAT) { const Folk& o = players[size_t(i == 17 ? 18 : 17)]; stride::step(f.w, 0, f.w.yaw, f.tall, dt, flatG); watch(f, sees ? watcher : o.w.p + vec3{0, 0.92f * o.tall, 0}, 1); }
                else if (f.job == BENCH) watch(f, sees ? watcher : std::fmod(f.t, 14.f) < 9 ? players[size_t(f.id == MOTHER ? 2 : 0)].w.p + vec3{0, 1.1f, 0} : f.w.p + ahead(f.w.yaw) * 4 + vec3{0, 0.3f, 0}, 1);
                else watch(f, sees ? watcher : f.w.p + ahead(f.w.yaw) * 0.6f, 1);
                break;
            default: break;
        }
    }
    // ---- the ball: it flies, bounces and rolls, and the grass brakes it
    const float R = 0.11f;
    ball.v.y -= GRAVITY * dt, ball.p += ball.v * dt;
    if (ball.p.y < G + R) {
        ball.p.y = G + R;
        if (ball.v.y < -0.8f) { if (length(ball.p - watcher) < 14) fx.play(Snd::Bounce, ball.p, sat(-ball.v.y * 0.12f), 0.9f, 3.0f); ball.v.y *= -0.55f; } else ball.v.y = 0;
        const float v = std::hypot(ball.v.x, ball.v.z), less = std::max(0.f, v - 1.15f * dt) / std::max(v, 1e-4f);
        ball.v.x *= less, ball.v.z *= less;
    }
    if (std::fabs(ball.p.x - 58.3f) > 9 || ball.p.z > -56 || ball.p.z < -71) ball.v.x = -sgn(ball.p.x - 58.3f) * std::fabs(ball.v.x) * 0.5f, ball.v.z = (ball.p.z > -56 ? -1 : 1) * std::max(std::fabs(ball.v.z) * 0.5f, 0.6f), ball.p.x = std::clamp(ball.p.x, 49.4f, 67.2f), ball.p.z = std::clamp(ball.p.z, -70.9f, -56.1f);
    if (const vec3 roll{ball.v.z, 0, -ball.v.x}; length(roll) > 0.01f) ball.q = normalize(axisAngle(normalize(roll), length(roll) * dt / R) * ball.q);
}

// The one behind the counter, and somebody who cannot make up his mind between the shelves.
void Stage::tend(float dt, Fx& fx) {
    const vec3 till{-36.95f, road::LEVEL + 0.11f, -1.45f};
    const float far = flat2(watcher, till);
    if (keepers.empty() ? far > 34 || living::models().empty() : far > 44) { keepers.clear(); return; }
    static const stride::Ground floor = [](vec3) { return road::LEVEL + 0.11f; };
    static constexpr float SPOT[8][3] = {{-48.6f, .62f, 0}, {-45.2f, .62f, 1}, {-42.0f, .62f, -1}, {-39.3f, .62f, 0}, {-39.3f, -1.30f, 0}, {-42.8f, -1.30f, 1}, {-46.0f, -1.30f, -1}, {-48.6f, -1.30f, 0}};      // x, y, which shelf is looked at (1: the one in the north)
    if (keepers.size() != 2) {
        keepers.assign(2, {});
        for (int i = 0; i < 2; i++) {
            Folk& f = keepers[size_t(i)];
            f.id = i ? (day % 3 == 0 ? OFFICE : day % 3 == 1 ? SALARY : GRANDPA) : day % 2 ? WORKER : MOTHER, f.model = living::model(TYPE[f.id].name), f.tall = TYPE[f.id].tall, f.pace = 0.8f, f.turn = day * 3 + i, f.job = i ? BROWSE : COUNTER, f.step = 1, f.look = 3;
            stride::put(f.w, i ? vec3{SPOT[1][0], till.y, -SPOT[1][1]} : till, i ? N : W, f.tall, floor);
        }
    }
    sellT = std::max(0.f, sellT - dt);
    for (Folk& f : keepers) {
        f.t += dt, f.look -= dt;
        const float e = 1 - std::exp(-dt * 5);
        vec3 eye = f.w.p + ahead(f.w.yaw) * 1.2f + vec3{0, 0.55f * f.tall, 0};
        if (f.job == COUNTER) {
            // whoever comes in is greeted with a look, and watched while he takes something
            const bool in = watcher.x > -50 && watcher.x < -36 && watcher.z > -6.5f && watcher.z < 4.8f;
            if (sellT <= 0 && in && (flat2(watcher, f.w.p) < 3.2f || f.look < 2.4f)) eye = watcher;
            if (f.look < 0) f.look = rng.range(4, 9);
            stride::step(f.w, 0, W, f.tall, dt, floor);
            if (sellT > 0 && int(sellT * 2.2f) != int((sellT + dt) * 2.2f)) fx.play(Snd::Click, f.w.p + vec3{-0.5f, 1.0f, 0}, 0.5f, 2.1f, 2.5f);      // the scanner
        } else {
            const vec3 to{SPOT[f.step][0], till.y, -SPOT[f.step][1]};
            const float d = flat2(f.w.p, to), side = SPOT[f.step][2];
            if (d > 0.15f) stride::step(f.w, std::min(f.pace, 0.25f + d), std::atan2(to.x - f.w.p.x, to.z - f.w.p.z), f.tall, dt, floor), f.t = 0;
            else if (side != 0 && f.t < 6 + 3 * float(f.step % 3)) stride::step(f.w, 0, side > 0 ? N : S, f.tall, dt, floor), eye = f.w.p + ahead(f.w.yaw) * 0.7f + vec3{0.3f * std::sin(f.t * 0.7f), 1.0f + 0.2f * std::sin(f.t * 0.45f), 0};
            else f.step = uint8_t((f.step + 1) % 8), f.t = 0;
        }
        const vec3 d = eye - (f.w.p + vec3{0, 0.92f * f.tall, 0});
        f.w.look = normalize(f.w.look + (normalize(d) - f.w.look) * e), f.w.seen += (1 - f.w.seen) * e;
    }
}

bool Stage::posture(const Folk& f, stride::Shape& s) const {
    const float T = f.tall, k = T / 1.6f, yaw = f.w.yaw;
    const vec3 go = ahead(yaw), lf = lefts(yaw), up{0, 1, 0};
    s.yaw = yaw, s.look = f.w.look, s.seen = f.w.seen;
    const auto feet = [&](vec3 mid, float apart, float toe) { for (int i = 0; i < 2; i++) s.foot[i] = mid + lf * ((i ? -1.f : 1.f) * apart), s.toe[i] = toe; };
    const auto hands = [&](vec3 l, vec3 r, float curl) { s.hands.on[0] = s.hands.on[1] = true, s.hands.at[0] = l, s.hands.at[1] = r, s.hands.curl = curl; };
    switch (f.job) {
        case SWING: {
            const float a = swingOf(f), push = 0.5f + 0.5f * std::cos(f.t * std::sqrt(GRAVITY / (CHAIN - 0.25f)) + 0.5f);      // legs out on the way forward, under the seat on the way back
            const vec3 pivot = f.goal + vec3{0, BAR, 0}, down = go * std::sin(a) - up * std::cos(a), out_ = go * std::cos(a) + up * std::sin(a);
            const vec3 seat = pivot + down * (CHAIN - 0.01f);
            s.at = seat - down * (0.085f * T) - out_ * (0.02f * T), s.lean = -a - 0.10f - 0.32f * push, s.bend = 0.24f + 0.10f * (1 - push), s.knee = {0, 0.75f, 0.65f};
            for (int i = 0; i < 2; i++) s.foot[i] = seat + out_ * (T * lerp(0.17f, 0.42f, push)) + down * (T * lerp(0.235f, 0.06f, push)) + lf * ((i ? -1.f : 1.f) * 0.065f * T), s.toe[i] = lerp(0.5f, -0.5f, push) - a;
            hands(pivot + down * (CHAIN - 0.33f * T) + lf * 0.24f, pivot + down * (CHAIN - 0.33f * T) - lf * 0.24f, 1.25f);
            return true;
        }
        case SLIDE:
            if (f.step == 2 || f.step == 3) {
                float y = CHUTE[0][0] - f.along, h = CHUTE[0][1], slope = 0;
                for (int i = 0; i < 4; i++) if (y <= CHUTE[i][0] && y >= CHUTE[i + 1][0]) { const float t = (CHUTE[i][0] - y) / (CHUTE[i][0] - CHUTE[i + 1][0]); h = lerp(CHUTE[i][1], CHUTE[i + 1][1], t), slope = std::atan((CHUTE[i][1] - CHUTE[i + 1][1]) / (CHUTE[i][0] - CHUTE[i + 1][0])); }
                const float sit = f.step == 2 ? smooth(0.2f, 0.9f, f.t) : 1;
                const vec3 seat = at(53.6f, y, h), d = go * std::cos(slope) - up * std::sin(slope), n = go * std::sin(slope) + up * std::cos(slope);
                s.at = seat + n * (0.085f * T) + up * ((1 - sit) * 0.42f * T), s.lean = (f.step == 3 ? -0.28f : 0.1f) + slope * 0.5f, s.bend = 0.12f, s.knee = {0, 0.9f, 0.2f};
                for (int i = 0; i < 2; i++) s.foot[i] = lerp(seat + go * 0.05f + up * (0.06f * T), seat + d * (0.44f * T) + n * (0.045f * T), sit) + lf * ((i ? -1.f : 1.f) * 0.07f * T), s.toe[i] = slope - 0.5f * sit;
                hands(seat + lf * 0.30f + n * 0.20f - d * 0.02f, seat - lf * 0.30f + n * 0.20f - d * 0.02f, 0.9f), s.look = go * 1.0f - up * 0.35f, s.seen = 1;
                return true;
            }
            if (f.step == 4) {
                const float t = smooth(0, 0.65f, f.t);
                s.at = f.w.p + up * (lerp(0.34f, 0.53f, t) * T) - go * (0.10f * (1 - t) * T), s.lean = 0.65f * (1 - t), s.bend = 0.2f * (1 - t), feet(f.w.p + go * (0.10f * (1 - t)) + up * (0.055f * T), 0.06f * T, 0);
                return true;
            }
            return false;
        case SAND: {
            // squatting, and the hands are in the sand
            const float w = f.t * 1.9f, dig = std::sin(w), pat = std::sin(w * 0.5f + 1);
            s.at = f.w.p + up * (0.155f * T) - go * (0.05f * T), s.lean = 0.42f + 0.05f * dig, s.bend = 0.42f, s.knee = {0, 0.75f, 0.65f}, feet(f.w.p + go * (0.03f * T) + up * (0.05f * T), 0.085f * T, 0.1f);
            hands(f.w.p + go * ((0.30f + 0.04f * dig) * T) + lf * (0.10f * T) + up * ((0.055f + 0.05f * std::max(0.f, dig)) * T), f.w.p + go * ((0.31f + 0.03f * pat) * T) - lf * (0.07f * T) + up * ((0.06f + 0.06f * std::max(0.f, -dig)) * T), 0.7f);
            return true;
        }
        case RIDE: {
            const float r = 0.16f * std::sin(f.t * 5.2f);
            const vec3 seat = f.goal + up * 0.60f + go * (0.35f * r);
            s.at = seat + up * (0.085f * T) - go * 0.10f, s.lean = 0.10f + r, s.bend = 0.10f, s.knee = {0, 0.55f, 0.85f};
            for (int i = 0; i < 2; i++) s.foot[i] = f.goal + up * 0.36f + go * 0.10f + lf * ((i ? -1.f : 1.f) * 0.17f), s.toe[i] = 0.1f;
            hands(seat + go * 0.30f + up * 0.16f + lf * 0.14f, seat + go * 0.30f + up * 0.16f - lf * 0.14f, 1.1f);
            return true;
        }
        case BENCH: {
            const vec3 seat = f.goal + up * 0.44f;
            const float calm = 0.02f * std::sin(f.w.sway * 0.4f);
            s.at = seat + up * (0.080f * T) - go * 0.06f, s.lean = -0.10f + calm, s.bend = f.id == GRANNY ? 0.34f : 0.16f, s.knee = {0, 0.8f, 0.6f};
            feet(f.goal + go * (0.33f * T) + up * (0.055f * T), (f.id == GRANDPA ? 0.10f : 0.045f) * T, 0);
            hands(seat + go * (0.18f * T) + lf * (0.05f * T) + up * (0.105f * T), seat + go * (0.19f * T) - lf * (0.05f * T) + up * (0.110f * T), 0.4f);
            return true;
        }
        case FALL: {
            // 0 trips 1 lies 2 gets to his knees 3 stands up (trouble.cpp)
            const vec3 p = f.w.p;
            const float a = f.step == 0 ? smooth(0, 0.55f, f.t) * smooth(0, 0.55f, f.t) : f.step == 1 ? 1.f : f.step == 2 ? 1 - 0.62f * smooth(0, 1.4f, f.t) : 0.38f * (1 - smooth(0, 1.3f, f.t));
            const float low = f.step == 2 ? smooth(0, 1.4f, f.t) : f.step == 3 ? 1 - smooth(0, 1.3f, f.t) : 0;
            s.lean = a * 1.50f, s.bend = f.step == 1 ? -0.12f + 0.05f * std::sin(f.t * 2.3f) : 0.25f * low;
            s.at = p + up * (T * std::max(0.085f, 0.53f * std::cos(s.lean) - 0.16f * low)) + go * (0.53f * T * std::sin(s.lean) * (1 - 0.5f * low));
            for (int i = 0; i < 2; i++) s.foot[i] = p + lf * ((i ? -1.f : 1.f) * 0.07f * T) + up * (T * lerp(0.05f, 0.035f, a)) - go * (0.10f * T * low * (i ? 1.f : -0.9f)), s.toe[i] = 1.25f * a * (i || f.step != 3 ? 1.f : 0.2f);
            const float y = f.step <= 1 ? lerp(0.45f, 0.035f, a) : lerp(0.035f, 0.30f, f.step == 3 ? smooth(0, 1.2f, f.t) : 0.f);
            hands(p + go * (T * lerp(0.35f, 0.98f, a) * (1 - 0.45f * low)) + lf * (0.15f * T) + up * (y * T), p + go * (T * lerp(0.35f, 0.94f, a) * (1 - 0.45f * low)) - lf * (0.17f * T) + up * (y * T), 0.15f);
            s.look = go * 0.8f + up * (f.step == 1 ? 0.15f : 0.1f), s.seen = 0.6f;
            return true;
        }
        case ANGRY: case AWAY: {
            // in and out of a car: from the seat to his feet beside it
            const bool out_ = f.job == ANGRY && f.wait > 0 && f.t < 1.1f, in = f.job == AWAY && f.step == 1;
            if (!out_ && !in) return false;
            const float t = out_ ? smooth(0, 1.05f, f.t) : 1 - smooth(0, 0.95f, f.t);
            s.at = f.w.p - go * (0.75f * (1 - t)) + up * (T * lerp(0.40f, 0.53f, t)), s.lean = 0.75f * std::sin(PI * std::min(t + 0.25f, 1.f)) * (1 - t * 0.9f), s.bend = 0.3f * (1 - t), feet(f.w.p + up * (0.055f * T) - go * (0.10f * (1 - t)), 0.07f * T, 0);
            return true;
        }
        default: (void)k; return false;
    }
}
// What the hands do while the legs stand or walk.
bool Stage::gesture(const Folk& f, stride::Grasp& h) const {
    const float T = f.tall;
    const vec3 go = ahead(f.w.yaw), lf = lefts(f.w.yaw), up{0, 1, 0}, chest = f.w.p + up * (0.72f * T);
    const float w = f.t * 2.1f;
    switch (f.job) {
        case CHAT: {                                                             // one talks with both hands, the other has his arms folded; then it is the other way round
            const bool talks = std::fmod(f.t + (f.id == MOTHER ? 0 : 7), 14.f) < 7;
            h.on[0] = h.on[1] = true;
            if (talks) h.at[0] = chest + go * (T * (0.20f + 0.03f * std::sin(w * 1.7f))) + lf * (T * (0.13f + 0.04f * std::sin(w))) + up * (T * (-0.08f + 0.05f * std::sin(w * 1.3f))), h.at[1] = chest + go * (T * (0.21f + 0.03f * std::cos(w * 1.4f))) - lf * (T * (0.12f + 0.05f * std::sin(w * 0.8f + 1))) + up * (T * (-0.09f + 0.06f * std::sin(w * 1.1f + 2))), h.curl = 0.25f;
            else h.at[0] = chest + go * (0.135f * T) - lf * (0.085f * T) - up * (0.085f * T), h.at[1] = chest + go * (0.155f * T) + lf * (0.085f * T) - up * (0.060f * T), h.curl = 0.5f;
            return true;
        }
        case COUNTER: {
            const float b = sellT > 0 ? std::sin(sellT * 6.9f) : 0;
            h.on[0] = h.on[1] = true, h.curl = sellT > 0 ? 0.7f : 0.25f;
            h.at[0] = f.w.p + go * (0.27f * T) + lf * ((0.14f - 0.06f * b) * T) + up * (0.60f * T), h.at[1] = f.w.p + go * ((0.28f + 0.04f * b) * T) - lf * ((0.13f + 0.05f * b) * T) + up * ((sellT > 0 ? 0.66f : 0.60f) * T);
            return true;
        }
        case BROWSE: {                                                           // a hand goes to the shelf and takes something to read what is in it
            if (f.w.v > 0.15f || f.t < 1.2f) return false;
            const float k = std::fmod(f.t, 4.5f), reach_ = smooth(0, 0.7f, k) * (1 - smooth(1.5f, 2.3f, k));
            h.on[1] = true, h.at[1] = lerp(chest + go * (0.20f * T) - up * (0.03f * T), chest + go * (0.37f * T) - lf * (0.05f * T) + up * (0.05f * T), reach_), h.curl = 0.7f;
            return true;
        }
        case ANGRY: {
            const bool shouts = std::fmod(f.t + (f.step ? 2.2f : 0.f), 4.4f) < 2.3f;
            h.on[0] = h.on[1] = true, h.curl = shouts ? 0.9f : 0.3f;
            if (shouts) h.at[1] = chest + go * (T * (0.34f + 0.05f * std::sin(f.t * 9))) - lf * (0.07f * T) + up * (T * (0.10f + 0.05f * std::sin(f.t * 9 + 1))), h.at[0] = chest + go * (0.10f * T) + lf * (0.20f * T) - up * (0.24f * T);
            else for (int i = 0; i < 2; i++) h.at[i] = chest + go * (0.17f * T) + lf * ((i ? -1.f : 1.f) * 0.24f * T) - up * (T * (0.04f - 0.05f * std::sin(f.t * 3)));      // "what do you want of me?"
            return true;
        }
        case FLEE: h.on[1] = true, h.at[1] = chest + go * (0.13f * T) + lf * (0.03f * T) - up * (0.06f * T), h.curl = 1.1f; return true;      // pressed to the chest
        case CHASE: if (f.step == 1) { for (int i = 0; i < 2; i++) h.on[i] = true, h.at[i] = f.w.p + up * (0.40f * T) + go * (0.10f * T) + lf * ((i ? -1.f : 1.f) * 0.09f * T); h.curl = 0.5f; return true; }      // out of breath, hands towards the knees
            if (f.w.v > 0.5f) { h.on[1] = true, h.at[1] = chest + go * (0.36f * T) - lf * (0.10f * T) + up * ((0.16f + 0.04f * std::sin(f.t * 8)) * T), h.curl = 0.1f; return true; }
            return false;
        case STARE: if (f.id == MOTHER || f.id == GRANNY || f.id == OFFICE) { h.on[1] = true, h.at[1] = f.w.p + go * (0.085f * T) + up * (0.865f * T) - lf * (0.01f * T), h.curl = 0.2f; return true; } return false;      // a hand before the mouth
        default: return false;
    }
}

void Stage::drawPlay(std::vector<living::Figure>& out, vec3 eye) const {
    static const int SWING_ = living::model("swing"), BALL_ = living::model("ball"), BAG = living::model("bag"), PAIL = living::model("pail"), WARN = living::model("triangle");
    const auto thing = [&](int model, vec3 p, quat q, vec3 paint, float r, float far) {
        if (model < 0 || length(p - eye) > far) return;
        living::Figure g;
        g.model = model, g.at = p, g.sector = world::under(p), g.r = r, g.probe = world::probeAt(world::Sector(g.sector), p), g.paint = paint, g.shade = length(p - eye) < 30, g.bones.push_back(trs(p, q));
        out.push_back(std::move(g));
    };
    // four seats hang there by day and by night; the empty one moves a little in the wind
    static constexpr float SEAT[4][3] = {{61.85f, 36.8f, 0}, {63.35f, 36.8f, 0}, {61.85f, 26.2f, 1}, {63.35f, 26.2f, 1}};
    for (const auto& k : SEAT) {
        const vec3 p = at(k[0], k[1]);
        if (length(p - eye) > 70) continue;
        float a = 0.03f * std::sin(lights * 1.1f + k[0]), yaw = k[2] > 0 ? N : S;
        for (const Folk& f : players) if (f.job == SWING && flat2(f.goal, p) < 0.3f) a = swingOf(f), yaw = f.w.yaw;
        thing(SWING_, p + vec3{0, BAR, 0}, axisAngle({0, 1, 0}, yaw) * axisAngle({1, 0, 0}, -a), {1, 1, 1}, 2.0f, 70);
    }
    if (!players.empty()) thing(BALL_, ball.p, ball.q, {.92f, .30f, .10f}, 0.12f, 45), thing(PAIL, at(57.35f, 39.5f, 0.03f), {}, {.10f, .32f, .80f}, 0.2f, 25);
    for (const Folk& f : folk) {
        if (f.job == FALL && f.step < 3) { const vec3 p = f.w.p + lefts(f.w.yaw) * 0.55f + ahead(f.w.yaw) * 0.7f; thing(BAG, {p.x, f.w.p.y + 0.16f, p.z}, axisAngle(ahead(f.w.yaw), 1.45f), {.86f, .87f, .86f}, 0.4f, 40); }
        if (f.job == FLEE) thing(BAG, f.w.p + vec3{0, 0.68f * f.tall, 0} + ahead(f.w.yaw) * (0.17f * f.tall), axisAngle({0, 1, 0}, f.w.yaw), {.86f, .87f, .86f}, 0.4f, 60);
    }
    for (const Car& c : cars) if (c.hurt > 1) { const vec3 d{std::cos(c.h), 0, -std::sin(c.h)}; if (c.paint % 2) thing(WARN, c.p - d * 4.2f, axisAngle({0, 1, 0}, c.h + PI / 2), {.95f, .10f, .05f}, 0.4f, 60); }
}
