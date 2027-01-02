// How the germs of plague.h get from one to the other in this room, what the sick feel and do, and how the others look after themselves.
#include "game/stage.h"

using namespace mind;
using namespace will;
using plague::GERMS;
using plague::kind;
using K = plague::Kind;
namespace I_ = says::Ill;

// How quickly the air in there is exchanged.
float Stage::draught(vec3 p) const {
    if (site != HOME) return site == FACTORY ? 1.6f : 0.55f;
    const int h = houseOf(p);
    if (h < 0) return 1.8f;
    const Cage& c = cages[h];
    return 0.45f + (c.door ? 1.1f : 0.f) + (c.window ? 1.3f : 0.f) - (c.cloth ? 0.25f : 0.f);
}
void Stage::foul(vec3 p, int germ, float s) {
    for (Taint& t : taints_) if (t.germ == germ && len2(t.p - p) < sq(0.012f)) { t.s = std::min(1.5f, t.s + s); return; }
    if (taints_.size() >= 96) taints_.erase(taints_.begin());
    taints_.push_back({p, s, uint8_t(germ)});
}
// Wiped, with a clean cloth: gone. With a dirty one some of it only gets spread about.
void Stage::cleanse(vec3 p, float r, float how) {
    for (Taint& t : taints_) if (len2(t.p - p) < sq(r)) t.s *= 1 - 0.8f * sat(how);
    for (life::Wet& w : wets) if (len2(w.p - p) < sq(r + 0.012f)) w.ml *= 1 - 0.7f * sat(how), w.trace *= 1 - 0.7f * sat(how);
    for (float& g : handGerm_) g *= 1 - 0.3f * how;
}
// What it holds before its mouth, or has tied over it.
float Stage::muzzle(const Actor& a) const {
    if (a.order.left > 0 && (a.order.act == Act::CoverMouth || a.order.act == Act::FaceBuried)) return 0.22f;
    for (const Band& b : a.e.band) if (b.over({0, a.e.look.faceY + 50 + a.e.look.mouthY, 8}, 1)) return 0.15f;
    return 1;
}
void Stage::dose(Actor& a, int g, float d) {
    if (a.e.dead || d <= 0) return;
    if (a.e.health.expose(g, d * (1 + a.e.mind.squalor / 100), a.e.strength(), rng)) caught_[g]++;
}
void Stage::coughs(Actor& a, bool sneeze, Fx& fx) {
    Eraser& e = a.e;
    const vec3 at = restToWorld(a, {0, 48, 9}), out = body::dirWorld(a.g, {0, -0.10f, 1});
    const Mind& m = e.mind;
    if (e.hands() && a.order.left <= 0.4f && 0.6f * m.trait[POLITE] + 0.5f * m.trait[EMPATHY] + 0.3f * m.trait[CLEAN] + 0.3f * a.e.mind.why.range(0, 1) > 0.72f) act(a, Act::CoverMouth, at, 1.3f, 1.3f);
    const float open = muzzle(a);
    fx.play(sneeze ? Snd::Spurt : Snd::Burp, at, sneeze ? 0.14f : 0.12f, sneeze ? rng.range(1.7f, 2.0f) : rng.range(1.2f, 1.5f));
    if (!saying(a, Move::Ill, I_::Cough, 0.4f, fx)) cry(a, sneeze ? Voice::Gasp : Voice::Effort, 0.35f, fx);
    a.wear = sneeze ? Mien::Teeth : Mien::Choking, a.wearT = 1.1f;
    if (sneeze && open > 0.6f && e.hands() && a.order.left <= 0.4f) act(a, Act::Sneeze, at, 1.2f, 1.6f);
    // the whole body jerks forward
    phys::Body& b = phys.bodies[size_t(a.body)];
    if (!a.held && !a.air) b.wake(), b.w += body::dirWorld(a.g, {1, 0, 0}) * (sneeze ? 1.3f : 0.8f), b.v += out * (sneeze ? -0.04f : -0.02f);
    a.a.wiggle = std::max(a.a.wiggle, 0.6f);
    for (int i = 0; i < (sneeze ? 7 : 4); i++) fluids.puff(Puff::Breath, at, out * rng.range(0.25f, 0.8f) * (0.4f + 0.6f * open) + rng.dir() * 0.05f, 0.003f, rng.range(0.6f, 1.2f), 0.12f * open + 0.02f);
    if (sneeze) for (int i = 0; i < 5; i++) fluids.emit(at, out * a.e.mind.why.range(0.3f, 0.7f) + a.e.mind.why.dir() * 0.12f, 0.0003f, 1, e.id);
    happen(Happening::Cough, e.id, at);
    for (int g = 0; g < GERMS; g++) if (const float s = e.health.shed(g) * kind(g).air; s > 0.01f) {
        mists_.push_back({at + out * 0.03f, out * 0.09f, s * open * (sneeze ? 1.7f : 1.f), 0, uint8_t(g), e.id});
        if (open < 0.5f) e.health.skin[size_t(g)] = sat(e.health.skin[size_t(g)] + 0.35f * s);            // into the hand instead
        else if (a.e.mind.why.due(0.6f)) foul(foot(a) + out * a.e.mind.why.range(0.03f, 0.08f), g, 0.25f * s);
    }
    if (mists_.size() > 40) mists_.erase(mists_.begin(), mists_.begin() + 8);
}

// Five times a second, for everybody in the room.
void Stage::contagion(float dt, Fx& fx) {
    for (const Fluids::Landing& l : fluids.landed) {               // blood finds an open wound
        if (l.kind != 0 || l.owner < 0) continue;
        const Actor* o = find(l.owner);
        const float s = o ? o->e.health.shed(plague::Rust) : 0;
        if (s < 0.05f) continue;
        if (Actor* a = l.target >= 0 && l.target != l.owner ? find(l.target) : nullptr) dose(*a, plague::Rust, s * (a->e.exposed() > 0.04f ? 0.10f : 0.004f)), a->e.health.skin[plague::Rust] = sat(a->e.health.skin[plague::Rust] + 0.02f * s);
        else if (l.patch >= 0 && why.due(0.1f)) foul(l.p, plague::Rust, 0.3f * s);
    }
    if ((plagueT_ += dt) < 0.2f) return;
    dt = plagueT_, plagueT_ = 0;
    for (size_t i = 0; i < mists_.size();) {
        Mist& c = mists_[i];
        const float wind = draught(c.p);
        c.t += dt, c.p += c.v * dt, c.v *= std::exp(-dt * 2.5f), c.s *= std::exp(-dt * (0.16f + 0.30f * wind));
        if (c.s < 0.01f || c.t > 20) { mists_[i] = mists_.back(), mists_.pop_back(); continue; }
        const float s2 = sq(0.020f) + 2 * 0.0007f * c.t * (0.6f + wind);
        for (auto& a : actors) {
            if (a->e.dead || a->hidden || a->e.id == c.from) continue;
            const float r2 = len2(restToWorld(*a, {0, 48, 9}) - c.p);
            if (r2 > 9 * s2) continue;
            const float in = c.s * std::pow(sq(0.020f) / s2, 1.0f) * std::exp(-r2 / (2 * s2));
            dose(*a, c.germ, in * dt * 0.55f * (0.35f + 0.65f * muzzle(*a)) * (0.7f + 0.6f * a->e.mind.phys[BREATH]));
        }
        i++;
    }
    for (size_t i = 0; i < taints_.size();) if ((taints_[i].s *= std::exp(-dt / (site == PIT ? 150.f : 80.f))) < 0.02f) taints_[i] = taints_.back(), taints_.pop_back(); else i++;
    const bool gloved = hand_.tool == 2;
    for (float& g : handGerm_) g *= std::exp(-dt / (gloved ? 4.f : 70.f));
    int ill = 0;
    for (auto& up : actors) {
        Actor& a = *up;
        plague::Health& h = a.e.health;
        if (a.hidden) continue;
        const vec3 f = foot(a), s = shoulder(a);
        const Act k = a.order.left > 0 ? a.order.act : a.a.act[1];
        // its own fingers in its own face
        const float face = k == Act::Eat || k == Act::BiteFingers || k == Act::NibbleNails || k == Act::WipeTears || k == Act::SmearEyes || k == Act::LickHand || k == Act::CoverMouth ? 5.f : 1.f;
        for (int g = 0; g < GERMS; g++) {
            const size_t i = size_t(g);
            const float shed = h.shed(g);
            float& skin = h.skin[i];
            if (shed > 0.02f) skin = std::max(skin, 0.75f * shed * (kind(g).touch > 0.3f || kind(g).thing > 0.5f ? 1.f : 0.4f));
            else if (skin > 0.004f) dose(a, g, skin * kind(g).touch * dt * 0.010f * face), skin *= std::exp(-dt / 45);
            else skin = 0;
            if (!a.e.naked()) {                                    // the cloth keeps it longer than the skin does
                float& c = a.e.sleeve.germs[i];
                c = std::max(c * std::exp(-dt / 260), skin * kind(g).thing);
                if (c > skin && shed < 0.02f) skin = std::min(c, skin + c * dt * 0.10f);
            }
        }
        if (a.e.dead) continue;
        ill += h.sickness() > 0.25f;
        for (const Taint& t : taints_) if (len2(t.p - f) < sq(0.018f)) {
            float& skin = h.skin[t.germ];
            skin = std::max(skin, std::min(skin + t.s * kind(t.germ).thing * dt * 0.30f, t.s));
        }
        // whoever stands close, or has hold of it
        for (auto& vp : actors) {
            Actor& o = *vp;
            if (&o == &a || o.hidden) continue;
            const float d = length(shoulder(o) - s);
            if (d > 0.060f) continue;
            const float close = a.will.busy && (a.will.now.deed == D_FIGHT || a.will.now.deed == D_GRAPPLE || a.will.now.deed == D_HUG || a.will.now.deed == D_NURSE) && a.will.now.who == o.e.id ? 4.f : k == Act::Hug || k == Act::Cling || k == Act::Tend || k == Act::StrokeHead ? 3.f : d < 0.036f ? 1.f : 0.2f;
            for (int g = 0; g < GERMS; g++) if (const float from = o.e.health.skin[size_t(g)]; from > 0.02f && kind(g).touch > 0.03f) {
                float& skin = h.skin[size_t(g)];
                skin = std::max(skin, std::min(skin + from * kind(g).touch * close * dt * 0.10f, from));
                if (o.e.dead) skin = std::max(skin, 0.2f * from);
            }
            // mould grows across from skin to skin, and faster on whoever is weak already
            if (o.e.mould > 0.12f && a.e.mould < 0.9f * o.e.mould) a.e.mould = sat(a.e.mould + dt * 0.0011f * close * o.e.mould * (1.5f - a.e.mind.phys[IMMUNITY]) * (0.6f + age));
            // breath and spittle of somebody who talks
            if (!o.e.dead && o.speaking > 0) for (int g = 0; g < GERMS; g++) if (const float b = o.e.health.shed(g) * kind(g).air; b > 0.05f) dose(a, g, b * dt * 0.020f * muzzle(o) * muzzle(a));
        }
        // the inspector's hand goes from one to the next
        if (a.held || (hand_.there && length(hand_.p - s) < 0.022f))
            for (int g = 0; g < GERMS; g++) {
                float &skin = h.skin[size_t(g)], &hg = handGerm_[g];
                const float mean = 0.5f * (skin + hg);
                if (h.shed(g) < 0.02f) skin += (mean - skin) * std::min(1.f, dt * 0.8f) * kind(g).touch;
                hg += (mean - hg) * std::min(1.f, dt * 0.8f);
            }
    }
    for (Fly& fl : flies) if (fl.state == Fly::Peck && fl.prey >= 0)
        if (Actor* a = find(fl.prey)) {
            if (fl.germ >= 0 && fl.germ < GERMS) dose(*a, fl.germ, 0.10f * dt * (0.3f + kind(fl.germ).fly));
            for (int g = 0; g < GERMS; g++) if (a->e.health.shed(g) > 0.3f && kind(g).fly > 0.01f && why.builds(dt * 0.4f)) fl.germ = g;
        }
    sickest_ = ill;
    (void)fx;
}

// Being ill, and living beside somebody who is.
void Stage::ail(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    if (e.dead || a.hidden || a.dying > 0) return;
    Mind& m = e.mind;
    plague::Health& h = e.health;
    auto T = [&](Trait t) { return m.trait[t]; };
    const float s = h.any() ? h.sickness() : 0.f;
    const bool asleep = a.will.nap > 0 || m.phys[AWAKE] < 0.3f, free_ = !a.held && !a.air && a.squash <= 0 && !m.out() && !asleep;
    a.shunT = std::max(0.f, a.shunT - dt), a.sickSay = std::max(0.f, a.sickSay - dt);
    if (h.any() && !m.out()) {
        const float cough = h.sign(&K::cough), sneeze = h.sign(&K::sneeze), vomit = h.sign(&K::vomit), itch = h.sign(&K::itch), heat = h.sign(&K::heat), limp = h.sign(&K::limp);
        if (a.e.mind.why.builds(dt * 0.11f * cough)) coughs(a, false, fx);
        else if (a.e.mind.why.builds(dt * 0.08f * sneeze)) coughs(a, true, fx);
        if (a.e.mind.why.builds(dt * 0.010f * vomit * (0.4f + s))) {
            a.belly = std::max(a.belly, 0.4f), foul(foot(a) + body::dirWorld(a.g, {0, 0, 1}) * 0.03f, plague::Gripe, h.shed(plague::Gripe)), spew(a, 0.8f, fx), happen(Happening::Vomit, e.id, foot(a));
        }
        a.gas += dt * 0.012f * h.felt(plague::Gripe);
        if (free_ && e.hands() && itch > 0.1f && a.order.left <= 0.05f && a.e.mind.why.builds(dt * 0.30f * itch)) act(a, a.e.mind.why.due(0.5f) ? Act::Scratch : a.e.mind.why.due(0.5f) ? Act::RubArm : Act::ClawHead, shoulder(a), 1.1f, 1.8f);
        // hot and cold by turns, limbs like lead
        if (heat > 0.05f) {
            m.phys[SWEAT] = sat(m.phys[SWEAT] + 0.10f * heat * dt), m.phys[TREMOR] = std::max(m.phys[TREMOR], 0.4f * heat);
            if (free_ && a.wearT <= 0 && a.e.mind.why.builds(dt * 0.35f * heat)) {
                a.wear = heat > 0.75f && a.e.mind.why.due(0.4f) ? Mien::Delirious : a.e.mind.why.due(0.5f) ? Mien::Shivering : Mien::Groan, a.wearT = a.e.mind.why.pause(1.6f, 3.2f);
                if (e.hands() && a.order.left <= 0.05f) act(a, a.e.mind.why.due(0.45f) ? Act::HugSelf : a.e.mind.why.due(0.5f) ? Act::WipeBrow : Act::HeadInHands, shoulder(a), 1, 2.4f);
            }
        }
        if (limp > 0.1f) m.phys[FATIGUE] = std::max(m.phys[FATIGUE], 0.75f * limp * smooth(0.2f, 0.8f, s)), a.a.dizzy = std::max(a.a.dizzy, 0.45f * heat * limp);
        if (s > 0.35f && !a.will.busy && free_ && site == HOME && a.e.mind.why.builds(dt * 0.05f)) queue(a, a.e.mind.why.due(0.6f) ? D_REST : D_SLEEP, -1, -1, true, foot(a));
        // it knows how it is getting on
        const float was = a.illWas;
        if (std::fabs(s - was) > 0.12f && a.sickSay <= 0) {
            if (s > was && s > 0.2f) feel(a, S_FEVER, s), free_ && saying(a, Move::Ill, s > 0.6f ? I_::Worse : heat > 0.3f ? I_::Fever : I_::Cough, 0.4f, fx);
            else if (s < was && was > 0.3f && free_) saying(a, Move::Ill, I_::Better, 0.4f, fx), m.add(RELIEF, 0.2f), m.add(HOPE, 0.15f), act(a, Act::Stretch, shoulder(a), 1, 2), a.wear = Mien::Relieved, a.wearT = 2;
            a.illWas = s, a.sickSay = 14;
        }
        // keeps away from the others, so that they do not get it
        if (s > 0.22f && free_ && a.shunT <= 0 && 0.6f * T(EMPATHY) + 0.3f * T(DUTIFUL) + 0.25f * T(CLEAN) + 0.2f * a.e.mind.why.range(0, 1) > 0.62f)
            if (Actor* o = nullptr; among(a, 0.085f, &o)) {
                a.shunT = a.e.mind.why.pause(10, 20), shuns_++;
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 1.8f, act(a, a.e.mind.why.due(0.5f) ? Act::PalmsOut : Act::CoverMouth, a.regard, 1.2f, 1.8f);
                saying(a, Move::Ill, I_::Away, 0.45f, fx, o->e.id);
                if (!a.will.busy) queue(a, D_WANDER, -1, -1, true, refuge(a, shoulder(*o)), 0.03f);
            }
    } else a.illWas = 0;
    if (!free_ || s > 0.22f) return;
    // ---- the healthy: whoever has understood that it jumps over keeps his distance, or helps after all
    if (a.shunT <= 0 && a.e.mind.why.builds(dt * 0.8f)) {
        Actor* o = nullptr;
        float worst = 0.18f;
        for (auto& k : actors) {
            if (k.get() == &a || k->e.dead || k->hidden || length(shoulder(*k) - shoulder(a)) > 0.12f || !seen(a, shoulder(*k))) continue;
            const float w = std::max({k->e.health.sign(&K::cough), k->e.health.sign(&K::itch), k->e.health.sign(&K::heat)}) * k->e.health.sickness();
            if (w > worst) worst = w, o = k.get();
        }
        if (o) {
            const int g = o->e.health.worst();
            const float safe = g >= 0 ? h.guard[size_t(g)] : 0.f, tie = bond(a, o->e.id) + 0.4f * m.relation(o->e.id).like;
            const float care = 0.7f * T(EMPATHY) + 0.7f * tie + 0.4f * safe - 0.4f * T(SELFISH) + 0.2f * a.e.mind.why.range(0, 1), fear = 0.5f * T(CLEAN) + 0.45f * T(COWARD) + 0.4f * m.scarred(S_FEVER) + 0.25f * T(CLEVER) + 0.2f * a.e.mind.why.range(0, 1) - 0.4f * safe;
            a.shunT = a.e.mind.why.pause(9, 18), a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 2;
            feel(a, S_SICK_NEAR, 0.5f + 0.5f * worst, o->e.id, shoulder(*o));
            if (care > fear && e.hands()) {
                saying(a, Move::Ill, I_::Nurse, 0.45f, fx, o->e.id), nursings_++;
                if (T(CLEAN) + T(CLEVER) > 0.9f) act(a, Act::CoverMouth, a.regard, 1.2f, 1.2f);
                if (!a.will.busy) queue(a, D_NURSE, o->e.id, -1, true, foot(*o), 0.036f);
            } else {
                const bool scold = T(TEMPER) + T(DOMINANT) > 1.0f;
                saying(a, Move::Ill, scold ? I_::Cover : sickest_ >= 3 && a.e.mind.why.due(0.5f) ? I_::Many : I_::Apart, 0.45f, fx, o->e.id), avoided_++;
                act(a, a.e.mind.why.due(0.6f) ? Act::CoverMouth : Act::PalmsOut, a.regard, 1.2f, 2.4f), a.wear = Mien::Wary, a.wearT = 2;
                if (!a.will.busy && length(shoulder(*o) - shoulder(a)) < 0.09f) queue(a, D_WANDER, -1, -1, true, refuge(a, shoulder(*o)), 0.03f);
            }
        }
    }
    // hands that have been somewhere are rubbed clean
    float dirty = 0;
    for (float k : h.skin) dirty = std::max(dirty, k);
    if (dirty > 0.12f && e.hands() == 2 && a.order.left <= 0.05f && !a.will.busy && a.e.mind.why.builds(dt * (0.02f + 0.16f * T(CLEAN) + 0.05f * T(CLEVER)))) {
        act(a, Act::RubHands, shoulder(a), 1.1f, 2.4f), h.wash(0.6f), washed_++;
        if (a.e.mind.why.due(0.3f)) saying(a, Move::Ill, I_::Clean, 0.3f, fx);
    }
}
