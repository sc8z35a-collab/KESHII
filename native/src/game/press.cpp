// The press: a plate that comes down over a patch of ground. It asks nobody who he is. Whatever lies under it is flattened, and of
// whoever lies across the edge only that part which is under it.
#include "game/stage.h"

using namespace mind;
using phys::Body;

// at: middle of the anvil. half: of the plate. gap: how far the plate is above the anvil, m. Returns how many have been flattened altogether.
int Stage::press(vec3 at, vec2 half, float gap, float dt, Fx& fx) {
    int done = 0;
    const auto under = [&](vec3 w) { return std::fabs(w.x - at.x) < half.x && std::fabs(w.z - at.z) < half.y && w.y > at.y - 0.006f && w.y < at.y + 0.33f; };
    pressed.clear();
    for (size_t i = 0; i < actors.size(); i++) {
        Actor& a = *actors[i];
        if (a.held || a.hidden || a.body < 0 || a.place == AT_GATE) continue;
        Eraser& e = a.e;
        // what of it is under there, and how high does that reach?
        int in = 0, all = 0, edge[4] = {};
        float top = -9;
        vec3 mid{};
        for (int x = 0; x < 5; x++) for (int y = 0; y < 12; y++) for (int z = 0; z < 3; z++) {
            const vec3 r{-12.f + 6 * float(x), 3.f + 5.8f * float(y), -5.5f + 5.5f * float(z)};
            if (!e.holds(r)) continue;
            const vec3 w = restToWorld(a, r);
            all++;
            if (under(w)) in++, top = std::max(top, w.y + 0.002f), mid += w;
            else edge[0] += w.x > at.x + half.x, edge[1] += w.x < at.x - half.x, edge[2] += w.z > at.z + half.y, edge[3] += w.z < at.z - half.y;
        }
        // a hand on the anvil is enough to lose it
        if (gap < 0.010f && !e.dead) for (int s = 0; s < 2; s++) if (e.arm[size_t(s)].usable() && under(a.arms[s].w) && a.arms[s].w.y < at.y + 0.012f && !under(a.arms[s].s)) severArm(a, s, 0.55f, 0, fx), fx.play(Snd::Crunch, a.arms[s].w, 0.7f, 1);
        if (!in || !all) { if (a.place == AT_PRESS) a.place = AT_PIT; if (a.squash > 0 && !e.dead) a.squash = 0; continue; }
        mid = mid * (1.f / float(in));
        const float share = float(in) / float(all), room = top - at.y;
        pressed.push_back(e.id);
        if (!e.dead && gap < room + 0.13f) {                       // the shadow of it is over them
            if (a.e.mind.why.builds(dt * 3)) feel(a, S_PRESS_NEAR, sat(1.3f - (gap - room) / 0.13f), -1, at + vec3{0, gap, 0});
            if (a.e.mind.why.builds(dt * 1.5f)) tell(S_SCREAM, at, 0.9f, 0.6f, e.id, e.id);
            a.order = {a.lying ? Act::Shield : Act::Brace, vec3{mid.x, at.y + gap, mid.z}, {}, 1.3f, 0.3f};
        }
        if (gap >= room && a.squash <= 0) continue;
        if (share < 0.90f && a.squash <= 0) {
            // held by one end: the plate bites through at its edge as soon as there is no more give in the rubber
            Body& b = phys.bodies[size_t(a.body)];
            b.v *= std::exp(-18 * dt), b.w *= std::exp(-18 * dt), b.wake();
            if (!e.dead && a.e.mind.why.builds(dt * 14)) feel(a, S_PRESSED, sat(0.4f + 0.6f * share), -1, at);
            fx.haptic(0.6f, 2);
            if (gap > 0.62f * room) continue;
            int k = 0;
            for (int q = 1; q < 4; q++) if (edge[q] > edge[k]) k = q;
            const vec3 n = k == 0 ? vec3{-1, 0, 0} : k == 1 ? vec3{1, 0, 0} : k == 2 ? vec3{0, 0, -1} : vec3{0, 0, 1};      // toward the middle of the plate
            const vec3 p = at - vec3{n.x * half.x, 0, n.z * half.y};
            const vec3 rn = body::dirLocal(a.g, n), rp = worldToRest(a, {p.x, mid.y, p.z});
            const size_t had = bits.size();
            const bool head = under(restToWorld(a, {0, 58, 5}));
            if (head) e.toll.brain = 1.5f, e.toll.cause = C_CRUSH;
            else e.toll.cause = 0;
            if (sever(a, rn, dot(rn, rp), 0, fx)) {
                e.crack = sat(e.crack + 0.3f), fx.play(Snd::Crunch, mid, 1, 0.8f), fx.play(Snd::Crush, mid, 0.5f, 1.2f);
                for (Wound& w : e.wound) if (w.on() && w.fresh >= 1) w.jag = std::max(w.jag, 3.f);
                if (head && !e.dead) e.toll.cause = C_CRUSH | C_BRAIN, kill(a, fx);
                (void)had;
            } else if (!head) { b.v += n * -0.25f + vec3{0, 0.05f, 0}; }        // too little to bite off: it slips out
            continue;
        }
        // ---- all of it
        if (a.place != AT_PRESS) letGo(a), a.will.drop(), a.place = AT_PRESS;
        if (a.item >= 0) dropItem(a);
        const float was = a.squash, sq = sat(1 - (gap - 0.0035f) / std::max(room, 0.004f));
        if (was <= 0) a.tall = room;
        a.squash = std::max(was, sat(1 - (gap - 0.0035f) / std::max(a.tall, 0.004f)));
        (void)sq;
        Body& b = phys.bodies[size_t(a.body)];
        b.held = true, b.grip = {}, b.target = b.p, b.targetQ = b.q, b.holdForce = 3, b.holdTorque = 0.08f, b.v = b.w = {}, b.wake();
        const float d = a.squash - was;
        if (d > 0) {
            fx.haptic(0.5f + 0.5f * a.squash, 2);
            if (!e.dead) feel(a, S_PRESSED, sat(0.3f + 1.2f * a.squash), -1, at);
            e.bruise = sat(e.bruise + d);
            if (a.squash > 0.18f) {
                e.inner = 1, e.mouth = 1, e.eyes = std::max(e.eyes, sat(3 * a.squash - 0.4f)), a.a.gore = 1;
                if (a.squash < 0.6f) for (int k = 0; k < 5; k++) fluids.emit(restToWorld(a, {a.e.mind.why.range(-2, 2), 49, 9}), body::dirWorld(a.g, {a.e.mind.why.range(-0.35f, 0.35f), a.e.mind.why.range(-0.1f, 0.35f), 1}) * a.e.mind.why.range(0.7f, 1.5f), a.e.mind.why.range(0.0005f, 0.0013f), 0, e.id);
                const int n = int(d * 1100) + (a.e.mind.why.due(0.4f) ? 1 : 0);
                for (int k = 0; k < n && k < 34; k++) {
                    const float an = a.e.mind.why.range(0, 2 * PI);
                    const vec3 out{std::cos(an), 0.10f + 0.35f * a.e.mind.why.range(0, 1), std::sin(an)};
                    fluids.emit(vec3{mid.x, at.y, mid.z} + vec3{out.x * 0.018f, 0.006f + 0.02f * a.e.mind.why.range(0, 1) * (1 - a.squash), out.z * 0.012f}, out * a.e.mind.why.range(0.3f, 1.35f) * (0.4f + a.squash), a.e.mind.why.range(0.0006f, 0.0017f), 0, e.id);
                }
                if (a.tile < 0) a.tile = tiles->take(e.id, fx);
                fluids.ooze(a.e.id, a.tile, {a.e.mind.why.range(-15, 15), a.e.mind.why.range(5, 68), 8}, {0, 0, 1}, a.e.mind.why.range(2, 5), 2, {0.14f, 0, 0, 0}, a.e.mind.why.range(0, 6));
                if (a.e.mind.why.builds(dt * 9)) fx.play(rng.chance(0.5f) ? Snd::Squish : Snd::Crunch, mid, 0.5f + 0.4f * a.squash, rng.range(0.75f, 1.05f));
            }
            if (a.squash > 0.52f && !e.dead) e.toll.cause = C_CRUSH, kill(a, fx), [&] { for (auto& o : actors) if (o.get() != &a && !o->e.dead && seen(*o, at)) sighted(*o, says::Tide::Pressed, at, 0.9f); }(), tell(S_SEE_DEATH, at, 1.2f, 1, e.id, e.id), tell(S_SEE_CUT, at, 1.2f, 0.8f, e.id, e.id);
        }
        done += a.squash >= 0.80f && e.dead;
    }
    // ---- what else lies about there
    if (gap < 0.012f)
        for (Bit& b : bits) {
            if (b.held || b.body < 0 || b.days < 0 || !under(phys.bodies[size_t(b.body)].p)) continue;
            const vec3 p = phys.bodies[size_t(b.body)].p;
            fx.play(Snd::Squish, p, 0.6f, rng.range(0.9f, 1.2f));
            fluids.spray(p, {0, 0.3f, 0}, 1.0f, 1.0f, int(30 + 50 * b.wet), 0.0011f, 0, b.id);
            stainAround(p, 0.05f, 6, b.id);
            removeBody(b.body), tiles->drop(b.tile), b.id = 0;
        }
    std::erase_if(bits, [](const Bit& b) { return b.id == 0; });
    for (Thing& t : things) {
        if (t.held || t.holder >= 0 || t.body < 0 || gap > 0.030f) continue;
        Body& b = phys.bodies[size_t(t.body)];
        if (!under(b.p) || gap > b.h.y * 2.2f) continue;
        const vec3 out = normalize(vec3{b.p.x - at.x, 0.004f, b.p.z - at.z} + why.dir() * 0.01f);      // it jumps out from under the edge
        b.wake(), b.v = out * 1.1f + vec3{0, 0.4f, 0}, fx.play(Snd::Clank, b.p, 0.5f, 1.4f);
    }
    for (Fly& f : flies) if (f.state != Fly::Dead && gap < 0.03f && under(f.p)) f.state = Fly::Dead, f.hp = 0, f.p.y = at.y;
    for (Loose& l : loose) if (l.body >= 0 && !l.held && gap < 0.012f && under(phys.bodies[size_t(l.body)].p)) l.s.crumple = 1, l.s.wear = sat(l.s.wear + 0.02f);
    return done;
}
void Stage::stainAround(vec3 at, float r, int n, int owner) {
    for (int k = 0; k < n; k++) fluids.shed(owner, at + vec3{rng.range(-r, r), 0, rng.range(-r, r)}, {0, 1, 0}, 0.02f, rng.range(0.003f, 0.012f), k % 3 ? 0 : 5, {rng.range(0.06f, 0.16f), 0, 0, 0}, rng.range(0, 6));
}
