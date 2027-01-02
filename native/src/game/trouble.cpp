// What goes wrong in the street (REQUIREMENTS 687): a car runs into the one in front, somebody trips, somebody runs off without paying, two people quarrel.
// Nothing of it is a film: it happens to those who are there, where they are, and the others stop, look, help or walk round it.
#include <algorithm>
#include <cmath>

#include "game/folk.h"
#include "game/road.h"
#include "game/stage.h"
#include "render/living.h"

namespace {
using namespace folk;
float flat2(vec3 a, vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float wrap(float a) { return std::remainder(a, 2 * PI); }
vec3 ahead(float yaw) { return {std::sin(yaw), 0, std::cos(yaw)}; }
float towards(vec3 from, vec3 to) { return std::atan2(to.x - from.x, to.z - from.z); }
constexpr vec3 SHOP{-46.5f, road::LEVEL + 0.1f, -6.6f};          // the door that stands open
enum { NONE, CRASH, TRIP, THEFT, ROW };
}  // namespace

void Stage::mishaps(float dt, Fx& fx) {
    Mishap& m = mishap;
    Rng& why = rng;
    const bool outside = std::fabs(watcher.y - 1.5f - road::LEVEL) < 2.2f;             // only for somebody who is down in the street
    m.t += dt;
    const auto end = [&] { m = {}, m.wait = why.range(28, 65); };
    const auto passers = [&](float lo, float hi) {
        Folk* best = nullptr;
        float most = -1;
        for (Folk& f : folk) if (const float d = flat2(f.w.p, watcher); f.job == PASSER && f.mood == 0 && f.w.v > 0.6f && leg(f.from, f.to).pavement && d > lo && d < hi) if (const float q = why.f() + 0.6f * dot(normalize(vec3{f.w.p.x - watcher.x, 0, f.w.p.z - watcher.z}), gaze); q > most) most = q, best = &f;
        return best;
    };
    const auto index = [&](const Folk* f) { return f ? int(f - folk.data()) : -1; };
    // those who pass by stop and look; one of them goes there
    const auto crowd = [&](vec3 p, float r, bool help) {
        for (Folk& f : folk) if (f.job == PASSER && f.mood == 0 && flat2(f.w.p, p) < r && flat2(f.w.p, p) > 1.4f && why.chance(dt * 0.8f)) {
            bool helped = false;
            for (const Folk& o : folk) helped |= o.job == STARE && o.step == 1;
            f.job = STARE, f.t = 0, f.step = help && !helped ? 1 : 0, f.tempo = why.range(7, 18), f.goal = p;
        }
    };
    if (m.kind == NONE) {
        if (!outside || (m.wait -= dt) > 0) return;
        m.t = 0;
        switch (why.below(4)) {
            case 0:                                                       // somebody drives up behind a car that stands
                for (size_t q = 0; q < cars.size() && !m.kind; q++) {
                    Car &c = cars[q];
                    const vec3 w{std::cos(c.h), 0, -std::sin(c.h)};
                    if (c.v < 3.5f || flat2(c.p, watcher) > 60 || flat2(c.p, watcher) < 7) continue;
                    for (size_t k = 0; k < cars.size(); k++) if (const Car& o = cars[k]; k != q && o.v < 1.5f && o.wait <= 0 && std::cos(o.h - c.h) > 0.95f) {
                        const vec3 d = o.p - c.p;
                        if (const float along = dot(d, w); along > 8 && along < 30 && std::fabs(d.x * w.z - d.z * w.x) < 1) { m = {CRASH, 0, int(q), int(k), 0, 0, o.p}, c.blind = 6; break; }
                    }
                }
                if (!m.kind) m.wait = 1.5f;                                // not yet: as soon as there is one
                return;
            case 1:
                if (Folk* f = passers(4, 24)) m = {TRIP, 0, index(f), -1, 0, 0, f->w.p}, f->job = FALL, f->step = 0, f->t = 0, f->noise = f->w.v; else m.wait = 2;
                return;
            case 2: {
                if (flat2(SHOP, watcher) > 55 || sunHour < 6) { m.wait = 3; return; }
                // two who are far away just now: one comes out of the shop, the other one after him
                int got[2] = {-1, -1}, n = 0;
                for (size_t i = 0; i < folk.size() && n < 2; i++) if (folk[i].job == PASSER && flat2(folk[i].w.p, watcher) > 30) got[n++] = int(i);
                if (n < 2) { m.wait = 3; return; }
                for (int i = 0; i < 2; i++) {
                    Folk& f = folk[size_t(got[i])];
                    f.id = i ? WORKER : why.chance(0.5f) ? NEIGHBOUR : BOY, f.model = living::model(TYPE[f.id].name), f.tall = TYPE[f.id].tall, f.pace = TYPE[f.id].pace, f.turn++, f.job = i ? CHASE : FLEE, f.step = 0, f.t = i ? -1.3f : 0, f.with = got[1 - i], f.mood = 0, f.still = 0;
                    stride::put(f.w, SHOP + vec3{0, 0, i ? 2.4f : 1.2f}, PI, f.tall, groundAt);
                    nearest(SHOP + vec3{0, 0, -4}, f.from, f.to, f.along), f.w.busy = 0;
                }
                if (Folk& g = folk[size_t(got[1])]; true) g.from = folk[size_t(got[0])].from, g.to = folk[size_t(got[0])].to, g.along = folk[size_t(got[0])].along;
                m = {THEFT, 0, got[0], got[1], 0, 0, SHOP};
                return;
            }
            default:
                if (Folk* a = passers(4, 26)) for (Folk& b : folk) if (&b != a && b.job == PASSER && b.mood == 0 && flat2(a->w.p, b.w.p) < 9 && b.id != BOY && b.id != GIRL && a->id != BOY && a->id != GIRL) {
                    m = {ROW, 0, index(a), index(&b), 0, 0, (a->w.p + b.w.p) * 0.5f};
                    for (Folk* f : {a, &b}) f->job = ANGRY, f->t = 0, f->step = f == a ? 0 : 1, f->with = f == a ? m.b : m.a, f->goal = m.at;
                    return;
                }
                m.wait = 2;
                return;
        }
    }
    if (m.kind == CRASH) {
        Car &c = cars[size_t(m.a)], &o = cars[size_t(m.b)];
        const vec3 w{std::cos(c.h), 0, -std::sin(c.h)};
        if (m.step == 0) {
            const float gap = dot(o.p - c.p, w);
            if (m.t > 9 || std::cos(o.h - c.h) < 0.8f || gap < 0) { c.blind = 0; end(); return; }
            if (gap > 4.05f) { if (c.blind <= 0 && c.v < 0.2f) end(); return; }
            // and there it has happened
            const vec3 at = lerp(c.p, o.p, 0.5f) + vec3{0, 0.5f, 0};
            const float hard = sat((c.v - o.v) / 4);
            fx.play(Snd::Crush, at, 0.9f + 0.6f * hard, 0.55f, 11), fx.play(Snd::Clank, at, 0.8f, 0.5f, 10), fx.play(Snd::GlassKnock, at, 0.7f, 0.9f, 8), fx.play(Snd::BodyFall, at, 0.9f, 0.5f, 9);
            if (length(at - watcher) < 12) fx.haptic(0.5f);
            c.nod += 0.035f + 0.03f * hard, o.nod -= 0.03f, c.v = 0, o.v = 0, c.wait = o.wait = 62, c.hurt = o.hurt = 80, c.blind = 0;
            m.step = 1, m.t = 0, m.at = lerp(c.p, o.p, 0.5f);
        } else if (m.step == 1 && m.t > 2.4f) {                            // both get out and have a look
            int n = 0;
            for (size_t i = 0; i < folk.size() && n < 2; i++) if (folk[i].job == PASSER && (flat2(folk[i].w.p, watcher) > 34 || flat2(folk[i].w.p, m.at) > 45)) {
                Folk& f = folk[i];
                const Car& k = n ? o : c;
                const vec3 r{-w.z, 0, w.x};
                f.id = n ? SALARY : NEIGHBOUR, f.model = living::model(TYPE[f.id].name), f.tall = TYPE[f.id].tall, f.turn++, f.job = ANGRY, f.step = uint8_t(n), f.t = 0, f.wait = 1, f.mood = 0, f.w.busy = 0;
                stride::put(f.w, {k.p.x + 1.18f * r.x + 0.25f * w.x, road::LEVEL, k.p.z + 1.18f * r.z + 0.25f * w.z}, std::atan2(r.x, r.z), f.tall, groundAt);
                f.goal = m.at + r * 1.35f + w * (n ? 0.62f : -0.62f), f.goal.y = road::LEVEL, (n ? m.b : m.a) = int(i), n++;
            }
            if (n == 2) folk[size_t(m.a)].with = m.b, folk[size_t(m.b)].with = m.a;
            m.step = n == 2 ? 2 : 3, m.t = 0;
        } else if (m.step == 2) {
            crowd(m.at, 16, false);
            if (m.t > 36) {                                                // names and numbers have been exchanged
                for (int i : {m.a, m.b}) folk[size_t(i)].job = AWAY, folk[size_t(i)].t = 0, folk[size_t(i)].step = 0;
                m.step = 3, m.t = 0;
            }
        } else if (m.step == 3 && m.t > 28) end();
        return;
    }
    if (m.kind == TRIP) {
        Folk& f = folk[size_t(m.a)];
        crowd(f.w.p, 11, true);
        if (f.job != FALL) end();
        return;
    }
    if (m.kind == THEFT) {
        Folk &a = folk[size_t(m.a)], &b = folk[size_t(m.b)];
        if (a.job == FLEE) crowd(a.w.p, 9, false);
        // whoever stands in his way or takes hold of him: he goes down, and what he took lies there
        if (a.job == FLEE && outside && flat2(a.w.p, watcher) < 0.75f) { a.job = FALL, a.step = 0, a.t = 0, a.noise = 3.0f; if (b.job == CHASE) b.goal = a.w.p; fx.play(Snd::Grab, a.w.p + vec3{0, 1, 0}, 0.8f, 0.8f, 4); }
        if ((a.job != FLEE && a.job != FALL && b.job != CHASE) || m.t > 70) end();
        return;
    }
    if (m.kind == ROW) {
        Folk &a = folk[size_t(m.a)], &b = folk[size_t(m.b)];
        crowd(m.at, 12, false);
        if (m.step == 0 && m.t > 15 && a.job == ANGRY && b.job == ANGRY && flat2(a.w.p, b.w.p) < 1.6f) {
            m.step = 1;
            if (why.chance(0.55f)) {                                        // it does not stay at words
                b.job = FALL, b.step = 0, b.t = 0, b.noise = 1.0f, b.w.yaw = towards(a.w.p, b.w.p), fx.play(Snd::Slap, b.w.p + vec3{0, 1.2f, 0}, 0.9f, 0.7f, 5);
                a.job = PASSER, a.pace *= 1.35f;
            } else a.job = b.job = PASSER;
        }
        if (m.t > 40) for (Folk* f : {&a, &b}) if (f->job == ANGRY) f->job = PASSER;
        if (a.job != ANGRY && b.job != ANGRY && b.job != FALL) end();
    }
}

void Stage::trouble(Folk& f, float dt, Fx& fx) {
    static const stride::Ground ground = groundAt;
    f.t += dt;
    const float e = 1 - std::exp(-dt * 5);
    const auto watch = [&](vec3 p) { const vec3 d = p - (f.w.p + vec3{0, 0.9f * f.tall, 0}); if (len2(d) > 1e-4f) f.w.look = normalize(f.w.look + (normalize(d) - f.w.look) * e); f.w.seen += (1 - f.w.seen) * e; };
    const auto stand = [&](vec3 at) { const float to = towards(f.w.p, at); stride::step(f.w, 0, std::fabs(wrap(to - f.w.yaw)) > 0.15f ? to : f.w.yaw, f.tall, dt, ground); };
    const auto walk = [&](vec3 to, float v) { stride::step(f.w, v, towards(f.w.p, to), f.tall, dt, ground); };
    const auto sound = [&](float gain) { if (f.w.landed >= 0 && flat2(f.w.p, watcher) < 16) fx.play(Snd::Step, f.w.foot[f.w.landed].at, gain, rng.range(0.85f, 1.1f), 3.0f); };
    // along the pavement as fast as the legs go; over the road without a look at the lamp
    const auto dash = [&](float fast) {
        if (f.along > leg(f.from, f.to).len - 0.5f) { const int n = after(f.from, f.to, rng, rng.chance(0.6f)); f.from = f.to, f.to = n, f.along = 0.3f; }
        const vec3 goal = on(f.from, f.to, f.along + 1.3f), d{goal.x - f.w.p.x, 0, goal.z - f.w.p.z};
        vec3 want = d * (fast / std::max(length(d), 0.1f));
        for (const Folk& o : folk) if (&o != &f && flat2(o.w.p, f.w.p) < 1.1f) { const vec3 q = f.w.p - o.w.p; want += vec3{q.x, 0, q.z} * 2.2f; }
        const vec3 now = ahead(f.w.yaw) * f.w.v, v = now + (vec3{want.x, 0, want.z} - now) * std::min(1.f, dt * 4);
        const vec3 along_ = normalize(on(f.from, f.to, f.along + 0.6f) - on(f.from, f.to, f.along));
        f.w.p += v * dt, f.along += std::max(0.2f, dot(v, along_)) * dt;
        stride::step(f.w, length(v), std::atan2(v.x, v.z), f.tall, dt, ground, &v);
        f.w.yaw += wrap(std::atan2(v.x, v.z) - f.w.yaw) * std::min(1.f, dt * 8), sound(0.85f);
    };
    switch (f.job) {
        case FALL: {
            constexpr float LAST[4] = {0.55f, 3.2f, 1.6f, 1.4f};
            if (f.step == 0) f.w.p += ahead(f.w.yaw) * (f.noise * 0.55f * (1 - f.t / 0.6f) * dt);
            if (f.t < LAST[f.step]) return;
            f.t = 0;
            if (f.step == 0) { fx.play(Snd::BodyFall, f.w.p + ahead(f.w.yaw) * 0.7f, 1.0f, 0.7f, 6), fx.play(Snd::Bag, f.w.p + ahead(f.w.yaw), 0.8f, 0.9f, 5); if (flat2(f.w.p, watcher) < 4) fx.haptic(0.25f); }
            if (++f.step < 4) return;
            f.job = PASSER, f.step = 0, f.mood = 0, f.still = 0, nearest(f.w.p, f.from, f.to, f.along), stride::put(f.w, f.w.p, f.w.yaw, f.tall, groundAt);
            return;
        }
        case STARE: {
            const float d = flat2(f.w.p, f.goal);
            if (f.step == 1 && d > 1.15f && f.t < 9) walk(f.goal, std::min(1.7f, 0.5f + d)), sound(0.6f); else stand(f.goal);
            watch(f.goal + vec3{0, f.step ? 0.4f : 0.9f, 0});
            if (f.t > f.tempo) f.job = PASSER, f.step = 0, f.still = 0, nearest(f.w.p, f.from, f.to, f.along);
            return;
        }
        case ANGRY: {
            const Folk& o = folk[size_t(std::clamp(f.with, 0, int(folk.size()) - 1))];
            const vec3 to = f.wait > 0 ? f.goal : o.w.p;
            const float d = flat2(f.w.p, to);
            if (f.wait > 0 && f.t < 1.1f) return;                           // is still getting out (posture)
            if (d > (f.wait > 0 ? 0.25f : 1.0f) && f.t < 20) walk(to, std::min(1.3f, 0.4f + d)), sound(0.6f); else stand(o.w.p);
            if (f.wait <= 0 && d < 0.8f) f.w.p += normalize(vec3{f.w.p.x - o.w.p.x, 0, f.w.p.z - o.w.p.z}) * (0.5f * dt);
            watch(o.w.p + vec3{0, 0.93f * o.tall, 0});
            return;
        }
        case FLEE: dash(4.4f * f.tall / 1.7f), watch(f.w.p + ahead(f.w.yaw) * 5 + vec3{0, 1.2f, 0}); if (flat2(f.w.p, watcher) > 60 || f.t > 45) f.w.p = {900, 0, 900}; return;
        case CHASE:
            if (f.t < 0) return;
            if (f.step == 0) { dash(4.0f); const Folk& o = folk[size_t(std::clamp(f.with, 0, int(folk.size()) - 1))]; watch(o.w.p + vec3{0, 1.2f, 0}); if (o.job == FALL && flat2(o.w.p, f.w.p) < 1.6f) f.step = 2, f.t = 0, f.goal = o.w.p; else if (f.t > 13) f.step = 1, f.t = 0; }
            else if (f.step == 1) { stride::step(f.w, 0, f.w.yaw, f.tall, dt, ground), f.w.breath += dt * 0.9f, watch(f.w.p + ahead(f.w.yaw) * 2); if (f.t > 6) f.job = PASSER, f.step = 0; }
            else { stand(f.goal), watch(f.goal + vec3{0, 0.5f, 0}); if (f.t > 7) f.job = PASSER, f.step = 0, nearest(f.w.p, f.from, f.to, f.along); }
            return;
        case AWAY: {                                                        // back to his car and in
            const float d = flat2(f.w.p, f.goal);
            (void)d;
            if (f.step == 0) { const Car* c = nullptr; for (const Car& k : cars) if (k.hurt > 0 && (!c || flat2(k.p, f.w.p) < flat2(c->p, f.w.p))) c = &k; if (!c) { f.w.p = {900, 0, 900}; return; } const vec3 w{std::cos(c->h), 0, -std::sin(c->h)}, r{-w.z, 0, w.x}; f.goal = c->p + r * 1.18f + w * 0.25f; }
            if (flat2(f.w.p, f.goal) > 0.3f && f.t < 8) walk(f.goal, 1.1f), sound(0.5f); else if (f.step == 0) f.step = 1, f.t = 0; else if (f.t > 1.0f) f.w.p = {900, 0, 900};
            return;
        }
        default: f.job = PASSER;
    }
}
