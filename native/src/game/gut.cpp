// Wind and water: what goes on in the belly, how it is held in among others, how it comes out, and what everybody makes of it.
#include "game/stage.h"

using namespace mind;
using namespace phys;
using namespace will;
namespace W = says::Wind;

// Gas spreads as the root of time and thins as it does: a Gaussian puff over a floor it cannot pass.
float Stage::smellAt(const Whiff& w, vec3 p) const {
    constexpr float D = 0.0011f, R0 = 0.022f;                    // m2/s, stirred air; the size it has to begin with
    const float s2 = sq(R0) + 2 * D * w.t;
    return w.s * std::pow(sq(R0) / s2, 0.9f) * std::exp(-len2(p - w.p) / (2 * s2)) * std::exp(-w.t / 14);
}
bool Stage::among(const Actor& a, float r, Actor** near) {
    float best = r;
    Actor* k = nullptr;
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->hidden || o->e.mind.phys[AWAKE] < 0.3f || o->will.nap > 0) continue;
        if (const float d = length(shoulder(*o) - shoulder(a)); d < best) best = d, k = o.get();
    }
    if (near) *near = k;
    return k != nullptr;
}

void Stage::breakWind(Actor& a, float force, Fx& fx) {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const bool company = among(a, 0.13f), pressed_ = a.unclench > 1.2f;
    // what it sounds like is a matter of pressure and of how hard it was held back: squeezed out it squeaks, let go in company it hisses
    a.windK = pressed_ ? (a.unclench < 3.2f ? 2 : 1) : company && 0.55f * T(DECEIT) + 0.6f * T(POLITE) + 0.4f * T(SHAMEFUL) - 0.4f * T(HUMOUR) > 0.62f ? 3 : force > 0.85f ? 1 : force < 0.60f ? 2 : 0;
    a.windP = clampf(force, 0.35f, 1.5f);
    a.windAt = a.windT = a.windK == 1 ? 1.25f : a.windK == 3 ? 1.1f : 0.42f;
    a.gas = std::max(0.f, a.gas - 0.55f * force), a.gasMax = a.e.mind.why.range(0.55f, 1.05f), a.clench = a.unclench = 0;
    winds[a.windK]++;
    const vec3 at = restToWorld(a, {0, 6, -9});
    const float pitch = clampf(1.15f * a.e.look.voice * a.e.mind.why.range(0.86f, 1.16f) * (1.25f - 0.28f * a.windP), 0.6f, 1.7f), loud = a.windK == 3 ? 0.035f : 0.34f + 0.26f * a.windP;
    fx.play(a.windK == 1 ? Snd::FartLong : a.windK == 2 ? Snd::FartSqueak : Snd::Fart, at, loud, pitch);
    // now and then it does not stop at one
    if (a.windK == 0 && a.belly > 0.75f) a.gas += 0.35f * a.gasMax, a.gasMax = a.gas + 0.02f;
    if (a.windK != 3) happen(Happening::Fart, a.e.id, at);
    if (a.held) fx.haptic(0.12f + 0.2f * a.windP);
    whiffs_.push_back({at, a.windP * (a.windK == 3 ? 1.75f : 1.f) * (0.65f + 0.55f * a.belly), 0, a.e.id, ++whiffId_, a.windK != 3});
    if (whiffs_.size() > 12) whiffs_.erase(whiffs_.begin());
    // how does it take it?
    std::array<float, 5> v{};                                     // 0 pretends nothing was 1 proud 2 sorry 3 it was somebody else 4 laughs himself
    v[0] = 0.25f + 0.4f * T(POLITE) + (a.windK == 3 ? 0.6f : 0.f);
    v[1] = 0.5f * T(BRAVADO) + 0.45f * T(HUMOUR) - 0.5f * T(SHAMEFUL) + 0.3f * a.windP - 0.2f + 0.3f * m.scum();
    v[2] = company ? 0.6f * T(SHAMEFUL) + 0.35f * T(POLITE) + 0.2f * T(COWARD) : -1;
    v[3] = company ? 0.7f * T(DECEIT) + 0.3f * T(COWARD) + 0.2f * T(PRIDE) - 0.25f : -1;
    v[4] = 0.75f * T(HUMOUR) + 0.3f * m.emo[JOY] - 0.4f * T(SHAMEFUL);
    int best = 0;
    for (int i = 1; i < 5; i++) if (v[size_t(i)] > v[size_t(best)]) best = i;
    a.airs = int8_t(best), a.blush = a.windAt + a.e.mind.why.range(0.15f, 0.5f);
}

void Stage::makeWater(Actor& a, float flow, float dt, Fx& fx) {
    const vec3 at = restToWorld(a, {0, 2.5f, 8.2f}), out = body::dirWorld(a.g, normalize(vec3{0, 0.05f, 1}));
    const vec3 base = phys.bodies[size_t(a.body)].v;
    // the bladder presses; what the skin of so thin a jet holds back is taken off here already, the rest is speed. After a little way it falls into drops, twice as wide as it was
    const nature::Flow& f = nature::of(nature::URINE);
    const float r = 0.00026f + 0.00012f * flow, sp = nature::outflow(45 + 420 * flow * flow, f), bead = nature::beadOf(r) * 1.15f;
    for (float want = std::min(3.14159f * r * r * sp / (4.18879f * bead * bead * bead), 220.f) * dt; want > 0 && a.e.mind.why.due(want); want -= 1) {
        int link = -1;
        if (!fluids.drops.empty() && fluids.drops.back().owner == JUICE && fluids.drops.back().age < 0.04f && fluids.drops.back().stream == a.e.id * 31 + 7) link = int(fluids.drops.size()) - 1;
        fluids.emit(at + a.e.mind.why.dir() * 0.0002f, base + out * (sp * a.e.mind.why.range(0.95f, 1.05f)) + a.e.mind.why.dir() * 0.006f, bead * a.e.mind.why.range(0.85f, 1.1f), 1, JUICE, link, a.e.id * 31 + 7);
    }
    if ((a.runs -= dt) <= 0) a.runs = 0.72f, fx.play(flow > 0.25f ? Snd::Pee : Snd::PeeDrip, at, 0.16f + 0.16f * flow, rng.range(0.95f, 1.12f));
    // warm: it steams where it lands
    if (a.e.mind.why.builds(dt * 7)) {
        const vec3 q = at + out * (sp * 0.06f);
        fluids.puff(Puff::Steam, {q.x + rng.range(-0.004f, 0.004f), foot(a).y + 0.004f, q.z + rng.range(-0.004f, 0.004f)}, {0, 0.05f, 0}, 0.005f, rng.range(1.1f, 2.1f), 0.24f);
    }
}

void Stage::gut(Actor& a, float dt, Fx& fx) {
    warmth(a, dt);
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead || a.hidden || a.dying > 0) return;
    Body& b = phys.bodies[size_t(a.body)];
    const vec3 Y{0, 1, 0};
    auto T = [&](Trait t) { return m.trait[t]; };
    const float fear = std::max(m.emo[PANIC], m.emo[FEAR]);
    const bool asleep = a.will.nap > 0 || m.phys[AWAKE] < 0.3f, free_ = !a.held && !a.air && a.squash <= 0 && !m.out();
    // ---- wind
    const anat::Body& in = e.organs;
    a.gas += dt * (0.0012f + 0.0026f * a.belly + 0.0008f * fear + 0.0014f * sat((eatenWhite[e.id] + eatenBlack[e.id] + 2 * eatenJunk[e.id]) * 1.5f)) * in.works(anat::O_COLON);
    if (a.windT > 0) {
        a.windT -= dt;
        const float u = 1 - a.windT / a.windAt, k = a.windP * std::sin(PI * sat(u)) * (a.windK == 3 ? 0.15f : 1.f);
        // the jet pushes back: a hop at the start, then a shudder that runs through body and sleeve
        const vec3 back = body::dirWorld(a.g, {0, -0.55f, -0.85f});
        // the jet itself pushes with less than a thousandth of a newton; what makes it hop is its own fright
        if (free_ && a.windT + dt >= a.windAt && a.windK != 3 && !b.asleep) kick(a, Y * (0.07f + 0.09f * a.windP) - back * 0.05f);
        else if (free_ && a.windK != 3) b.wake(), b.w += a.e.mind.why.dir() * (dt * 5.0f * k);
        if (!e.naked()) e.sleeve.shift += std::sin(time * 118) * 0.35f * k;
        a.a.wiggle = std::max(a.a.wiggle, 0.5f * k);
        if (a.e.mind.why.builds(dt * 34 * (0.4f + 0.6f * a.windP))) fluids.puff(Puff::Gas, restToWorld(a, {rng.range(-4, 4), 4, -9}), b.v + back * (0.10f + 0.22f * k), 0.0035f + 0.002f * a.windP, rng.range(1.2f, 2.6f), 0.16f + 0.10f * a.windP);
        if (free_ && a.order.left <= 0.05f && !asleep && e.hands() && a.windK != 3) act(a, T(HUMOUR) + T(BRAVADO) > 1.1f ? Act::HandsHips : Act::GripBelly, foot(a), 1.0f, 0.5f), a.order.lean = {0.16f, 0.15f * (e.id & 1 ? 1.f : -1.f), 0};
        if (!asleep && a.wearT < 0.2f) a.wear = a.windK == 2 ? Mien::Teeth : a.windK == 3 ? Mien::Innocent : Mien::HeldBreath, a.wearT = 0.3f;
    } else if (a.clench > 0) {
        // not now, not here
        a.clench -= dt, a.unclench += dt, a.gas += dt * 0.02f;
        const float hard = sat(a.unclench / 4);
        if (free_) {
            if (a.order.left <= 0.05f && e.hands()) act(a, hard < 0.5f ? Act::GripBelly : Act::Rigid, foot(a), 1.15f, 0.8f), a.order.lean = {0.10f + 0.06f * std::sin(time * 9), 0.05f * std::sin(time * 13), 0};
            a.wear = hard > 0.6f ? Mien::Teeth : Mien::HeldBreath, a.wearT = 0.3f, a.a.wiggle = std::max(a.a.wiggle, 0.25f + 0.3f * hard), m.phys[SWEAT] = sat(m.phys[SWEAT] + 0.12f * dt);
            if (a.unclench > 0.8f && a.unclench - dt <= 0.8f) saying(a, Move::Wind, W::Hold, 0.4f, fx);
        }
        // the others have gone: at last
        const bool alone = !among(a, 0.13f);
        if (a.clench <= 0 || alone || hard >= 1) breakWind(a, a.gas * (alone ? 1.f : 1.25f), fx);
    } else if (a.gas > a.gasMax) {
        const float manners = 0.55f * T(POLITE) + 0.5f * T(SHAMEFUL) + 0.2f * T(PRIDE) - 0.45f * T(HUMOUR) - 0.4f * T(BRAVADO);
        if (!asleep && free_ && a.unclench <= 0 && among(a, 0.13f) && manners > 0.17f) a.clench = a.e.mind.why.pause(2.5f, 7.f), a.unclench = 0.01f;
        else breakWind(a, a.gas, fx);
    }
    if (a.blush > 0 && (a.blush -= dt) <= 0 && !asleep && !m.out()) {
        Actor* near = nullptr;
        const bool seen_ = among(a, 0.16f, &near);
        const vec3 him = near ? restToWorld(*near, {0, 55, 8}) : eye;
        using enum Mien;
        auto look = [&](vec3 p, float s) { a.regard = p, a.regardT = s; };
        auto pose = [&](Act k, vec3 p, float s) { if (e.hands() && !a.held) act(a, k, p, 1.2f, s); };
        switch (a.airs) {
            case 1:
                a.wear = Proud, a.wearT = 2.4f, look(him, 2.2f), pose(near && bond(a, near->e.id) > 0.3f ? Act::ThumbUp : T(DOMINANT) > 0.55f ? Act::ChestThump : Act::ArmsWide, him, 1.9f);
                saying(a, Move::Wind, W::Proud, 0.55f, fx), m.add(JOY, 0.12f);
                break;
            case 2:
                a.wear = T(SHAMEFUL) > 0.6f ? Mortified : Bashful, a.wearT = 3, look(foot(a) + vec3{0.05f, 0, 0.05f}, 2.6f), pose(T(SHAMEFUL) > 0.6f ? Act::PeekFingers : Act::CoverMouth, him, 2.4f);
                feel(a, S_BLUSH, 0.45f + 0.25f * a.windP), saying(a, Move::Wind, W::Oops, 0.4f, fx, near ? near->e.id : -1);
                break;
            case 3:
                a.wear = Innocent, a.wearT = 3;
                if (near) {                                       // points at whoever stands nearest; some believe it
                    look(him, 2), pose(T(DECEIT) > 0.5f ? Act::Point : Act::PalmsOut, him, 1.7f), saying(a, Move::Wind, W::Deny, 0.55f, fx, near->e.id), denied++;
                    for (auto& o : actors) if (o.get() != &a && o.get() != near && !o->e.dead && length(shoulder(*o) - shoulder(a)) < 0.16f && o->e.mind.trait[TRUSTING] * 0.8f + 0.4f * std::max(0.f, o->e.mind.relation(e.id).like - o->e.mind.relation(near->e.id).like) > 0.45f) o->e.mind.relation(near->e.id).respect = sat(o->e.mind.relation(near->e.id).respect - 0.03f);
                    Relation& r = near->e.mind.relation(e.id);
                    r.like = clampf(r.like - 0.05f * (0.4f + near->e.mind.trait[TOUCHY]), -1, 1), r.respect = sat(r.respect - 0.04f);
                }
                break;
            case 4: a.wear = Laugh, a.wearT = 2, pose(Act::HoldSides, him, 1.8f), cry(a, Voice::Laugh, 0.5f, fx), m.add(JOY, 0.15f); break;
            default:
                a.wear = seen_ ? Innocent : Relieved, a.wearT = 1.6f, look(foot(a) + body::dirWorld(a.g, {0.1f, 0.08f, 0.06f}), 1.6f);
                if (seen_) pose(T(POLITE) > 0.5f ? Act::HandsBehind : Act::ChinRub, him, 1.6f); else if (a.windP > 0.7f) cry(a, Voice::Sigh, 0.25f, fx);
                break;
        }
    }
    // ---- water
    const bool sack = in.works(anat::O_BLADDER) > 0.5f, tube = in.works(anat::O_URETHRA) > 0.4f, felt = in.feelsBelow() > 0.3f;
    const float made = dt * (0.0026f + 0.0016f * fear + 0.0012f * a.belly) * (0.15f + 0.85f * in.cleans()) * smooth(0.45f, 0.75f, e.blood);
    if (sack) a.bladder = sat(a.bladder + made); else e.organs.spill = std::min(e.organs.spill + 0.4f * made, 1.5f), a.bladder = std::max(0.f, a.bladder - dt * 0.05f);        // a torn one empties into the belly
    const bool going = a.will.busy && a.will.now.deed == D_PEE;
    a.urge = approach(a.urge, going || !felt || !sack ? 0.f : smooth(0.62f, 0.95f, a.bladder), 1.5f, dt);
    if (!tube && a.bladder >= 0.999f) {                             // nowhere to go: it backs up into the kidneys
        e.organs.poison = std::min(e.organs.poison + dt / 700, 1.4f), a.urge = 1;
        if (felt) m.add(DISTRESS, dt * 0.10f);
    }
    if (tube && a.leak <= 0 && !e.organs.holdsWater() && a.bladder > 0.12f) a.leak = 0.9f, a.runs = 0, a.airs = 7;       // nothing holds it back any more, and it may not even notice
    if (a.leak <= 0 && !going) {
        // terror does it, and so does waiting too long
        const float loose_ = sat((a.bladder - 0.38f) * 2.4f), scare = sat((m.emo[PANIC] - 0.62f) * 2.6f) * (0.35f + 0.9f * T(COWARD));
        a.brim = a.bladder >= 0.999f ? a.brim + dt / (9 + 14 * T(PATIENT)) : std::max(0.f, a.brim - dt);         // how long it can hold on is a matter of character
        a.fright = std::max(0.f, a.fright + dt * (0.55f * loose_ * scare - 0.05f));
        const bool late = a.brim >= 1;
        if (tube && (a.fright >= 1 || late)) {
            a.brim = a.fright = 0;
            a.leak = 1.1f + 2.6f * a.bladder, a.runs = 0, puddles++;
            a.airs = late ? 5 : 6, happen(Happening::Pee, e.id, foot(a));
        } else if (free_ && !asleep && a.urge > 0.45f && a.order.left <= 0.05f && !a.will.busy && (a.brim > 0 || a.urge > 0.6f) && a.speaking <= 0) {
            // from one leg to the other
            act(a, Act::HoldSleeve, restToWorld(a, {0, 8, 10}), 1.2f, 1.8f), a.order.lean = {0.14f, 0.10f * std::sin(time * 8), 0}, a.wear = Mien::Grimace, a.wearT = 1.6f;
            saying(a, Move::Wind, W::Need, 0.45f, fx), a.think = std::min(a.think, 0.6f);
        }
        if (a.urge > 0.45f && free_ && !asleep && a.order.act == Act::HoldSleeve && a.order.left > 0) b.wake(), b.w += body::dirWorld(a.g, {0, 0, 1}) * (std::cos(time * 11) * dt * 5.5f * a.urge);
    }
    if (a.leak > 0) {
        const float was = a.leak;
        a.leak -= dt;
        makeWater(a, 0.55f * sat(a.leak), dt, fx);
        a.bladder = std::max(0.f, a.bladder - dt * 0.32f), e.sleeve.wet = sat(e.sleeve.wet + (e.naked() ? 0.f : 0.10f * dt)), m.phys[WARMTH] = sat(m.phys[WARMTH] + 0.03f * dt);
        const bool knows = a.airs != 7 || felt;
        if (knows && a.wearT < 0.4f) a.wear = a.airs == 6 ? Mien::Horror : Mien::Mortified, a.wearT = 0.5f;
        if (knows && e.hands() && !a.held && a.order.left <= 0.05f) act(a, a.leak > 1 ? Act::HoldSleeve : Act::FaceBuried, restToWorld(a, {0, 8, 10}), 1.3f, 1.2f);
        if (knows && was > 1 && a.leak <= 1 && !m.out()) saying(a, Move::Wind, a.airs == 6 ? W::Scare : W::Accident, 0.5f, fx);
        if (a.leak <= 0 && a.airs == 7) a.leak = a.bladder > 0.02f ? 0.3f : 0;
        else if (a.leak <= 0) {
            fx.play(Snd::PeeDrip, foot(a), 0.2f, 1), feel(a, S_BLUSH, among(a, 0.2f) ? 0.9f : 0.3f);
            // who saw it? some laugh, some look away, some stand by it
            for (auto& o : actors) {
                if (o.get() == &a || o->e.dead || o->hidden || o->held || !seen(*o, shoulder(a)) || length(shoulder(*o) - shoulder(a)) > 0.24f) continue;
                Mind& q = o->e.mind;
                if (q.out() || q.emo[PANIC] > 0.5f) continue;
                o->regard = foot(a), o->regardT = 2.2f;
                const float bnd = bond(*o, e.id), cruel = 0.6f * q.trait[CRUEL] + 0.4f * q.trait[HUMOUR] - 0.7f * q.trait[EMPATHY] - 0.5f * bnd;
                if (cruel > 0.18f && consent(*o, D_MOCK, e.id)) {
                    o->wear = Mien::Laugh, o->wearT = 2.2f;
                    if (o->e.hands()) act(*o, Act::PointLaugh, foot(a), 1.2f, 2);
                    if (!saying(*o, Move::Wind, W::See, 0.5f, fx, e.id)) cry(*o, Voice::Laugh, 0.45f, fx);
                    feel(a, S_MOCKED, 0.5f, o->e.id, shoulder(*o));
                } else if (q.trait[EMPATHY] + bnd > 0.75f) {
                    o->wear = Mien::Tender, o->wearT = 2.4f;
                    if (o->e.hands()) act(*o, length(shoulder(*o) - shoulder(a)) < 0.05f ? Act::Pat : Act::PalmsOut, restToWorld(a, {0, 50, 6}), 1.1f, 2);
                    saying(*o, Move::Wind, W::Kind, 0.4f, fx, e.id), feel(a, S_CONSOLED, 0.35f, o->e.id), closer(a, *o, 0.04f);
                } else o->wear = q.trait[CLEAN] > 0.55f ? Mien::Disgusted : Mien::Innocent, o->wearT = 1.6f, o->regardT = q.trait[POLITE] > 0.5f ? 0.2f : 1.6f;
            }
        }
    }
}

// What has been let go spreads through the room, and one nose after the other finds it.
void Stage::airs(float dt, Fx& fx) {
    if (site == HOME) for (Puff& p : fluids.puffs) {               // glass holds air back
        if (p.room == -2) p.room = int8_t(houseOf(p.p));
        if (p.room < 0 || (p.room == 0 && cages[0].door && p.p.z > plan().d / 2 - 0.03f)) continue;
        const TankPlan& tp = plan(p.room == 1);
        const float g = std::min(p.r * 0.55f, 0.04f), x = clampf(p.p.x, tp.x0 - tp.w / 2 + g, tp.x0 + tp.w / 2 - g), z = clampf(p.p.z, -tp.d / 2 + g, tp.d / 2 - g);
        if (x != p.p.x) p.v.x *= -0.2f;
        if (z != p.p.z) p.v.z *= -0.2f;
        p.p.x = x, p.p.z = z;
    }
    for (size_t i = 0; i < whiffs_.size();) if ((whiffs_[i].t += dt) > 9) whiffs_.erase(whiffs_.begin() + long(i)); else i++;
    for (Whiff& w : whiffs_) {
        Actor* from = find(w.from);
        for (auto& up : actors) {
            Actor& a = *up;
            Mind& m = a.e.mind;
            if (a.e.id == w.from || a.e.dead || a.hidden || m.out() || std::find(a.nosed.begin(), a.nosed.end(), w.id) != a.nosed.end()) continue;
            const float c = smellAt(w, restToWorld(a, {0, 50, 8})), nose = 0.085f - 0.04f * m.trait[CLEAN];
            if (c < nose) continue;
            a.nosed.push_back(w.id), noses++;
            if (a.nosed.size() > 12) a.nosed.erase(a.nosed.begin());
            if (m.emo[PANIC] > 0.55f || m.painTotal() > 0.6f || a.dying > 0) continue;         // there are worse things
            const float strong = sat(c * 1.6f), bnd = bond(a, w.from);
            const vec3 s = shoulder(a), at = from ? restToWorld(*from, {0, 50, 0}) : w.p;
            fx.play(Snd::Sniff, s, 0.10f, rng.range(1.3f, 1.6f));
            if (a.will.nap > 0 || m.phys[AWAKE] < 0.3f) { a.wear = Mien::Disgusted, a.wearT = 2; if (strong > 0.5f) cry(a, Voice::Moan, 0.25f, fx); continue; }
            auto T = [&](Trait t) { return m.trait[t]; };
            auto pose = [&](Act k, vec3 p, float sec) { if (a.e.hands() && !a.held && a.place != AT_PRESS) act(a, k, p, 1.2f, sec); };
            // it knows who that was if it has heard it; otherwise it suspects somebody
            a.regard = w.loud || c > 0.35f ? at : s + body::dirWorld(a.g, {0.05f, 0.01f, 0.03f}), a.regardT = 2;
            std::array<float, 6> v{};                             // laughs, turns up its nose, is angry, asks who, is polite, chokes
            v[0] = 0.8f * T(HUMOUR) + 0.35f * m.emo[JOY] + 0.25f * bnd + (w.loud ? 0.15f : -0.2f);
            v[1] = 0.55f * T(CLEAN) + 0.35f * strong + 0.15f;
            v[2] = 0.65f * T(TEMPER) + 0.4f * m.emo[ANGER] - 0.4f * bnd - 0.1f;
            v[3] = w.loud ? 0.05f : 0.35f + 0.3f * T(CURIOUS);
            v[4] = 0.55f * T(POLITE) + 0.2f * T(SHAMEFUL) - 0.2f * strong;
            v[5] = 0.9f * strong + 0.3f * T(DRAMA) - 0.45f;
            int best = 0;
            for (int i = 1; i < 6; i++) if (v[size_t(i)] > v[size_t(best)]) best = i;
            switch (best) {
                case 0:
                    a.wear = Mien::Laugh, a.wearT = 2.2f, pose(bnd > 0.2f || T(CRUEL) < 0.4f ? Act::HoldSides : Act::PointLaugh, at, 2);
                    if (!saying(a, Move::Wind, W::Laugh, 0.55f, fx, w.from)) cry(a, Voice::Laugh, 0.5f, fx);
                    m.add(JOY, 0.14f);
                    if (from) closer(a, *from, 0.012f);
                    break;
                case 1:
                    a.wear = Mien::Disgusted, a.wearT = 2.4f, pose(strong < 0.5f ? Act::Fan : Act::HoldNose, at, 2), feel(a, S_STINK, 0.4f + 0.5f * strong, w.from, at);
                    if (!saying(a, Move::Wind, W::Stink, 0.5f, fx, w.from)) cry(a, Voice::Disgust, 0.4f, fx);
                    if (!a.will.busy && !a.held && site == HOME) queue(a, D_WANDER, -1, -1, true, s + normalize(vec3{s.x - w.p.x, 0, s.z - w.p.z} + vec3{1e-4f, 0, 0}) * 0.07f, 0.02f);
                    break;
                case 2:
                    a.wear = Mien::Annoyed, a.wearT = 2.4f, pose(T(DOMINANT) > 0.5f ? Act::ShakeFist : Act::ShooAway, at, 1.9f), feel(a, S_STINK, 0.7f, w.from, at), saying(a, Move::Wind, W::Stink, 0.6f, fx, w.from);
                    if (from && from != &a) { Relation& r = m.relation(w.from); r.like = clampf(r.like - 0.04f, -1, 1), warm(a, *from, 0.10f); }
                    break;
                case 3: a.wear = Mien::Wary, a.wearT = 2.2f, pose(T(CURIOUS) > 0.5f ? Act::Point : Act::Crossed, at, 1.8f), saying(a, Move::Wind, W::Who, 0.5f, fx); break;
                case 4: a.wear = Mien::HeldBreath, a.wearT = 2.6f, pose(Act::HandsBehind, s, 2.2f), a.regardT = 0.25f; break;
                default:
                    a.wear = Mien::Choking, a.wearT = 2.6f, pose(strong > 0.8f ? Act::ClutchThroat : Act::HoldNose, at, 2.4f), feel(a, S_STINK, 1, w.from, at);
                    if (!saying(a, Move::Wind, W::Stink, 0.6f, fx, w.from)) cry(a, Voice::Disgust, 0.6f, fx);
                    if (a.belly > 0.6f && strong > 0.85f) a.spill = std::max(a.spill, 1.f);
                    break;
            }
        }
    }
}
