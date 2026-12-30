// Without its paper sleeve before all the others there is nothing left to hide behind. It cries its heart out, some creep away to
// where nobody is, some never forgive the human for it. The others laugh, nearly all of them, and feel better for it; they tell it
// to whoever was not there, and that sticks. A few are sorry for it, and say so.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace N_ = says::News;

// Somewhere where nobody is, and where nobody sees it.
vec3 Stage::lonely(const Actor& a) {
    const vec3 f = foot(a);
    vec3 mid;
    int n = 0;
    for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->hidden) mid += foot(*k), n++;
    if (!n) return f;
    vec3 best = f;
    float top = -1e9f;
    auto test = [&](vec3 p) {
        const float w = way(f, p);
        if (w > 2) return;
        float near = 0.5f, eyes = 0;
        for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->hidden) near = std::min(near, length(foot(*k) - p)), eyes += seen(*k, p + vec3{0, 0.03f, 0}) ? 1.f : 0.f;
        if (const float s = 2.2f * near - 0.10f * std::min(eyes, 6.f) - 0.25f * w; s > top) top = s, best = p;
    };
    test(f), test(refuge(a, mid * (1 / float(n))));
    for (int i = 0; i < 12; i++) test(spot(a, 0.05f, 0.50f));
    return best;
}
// by: -1 the human, -2 it took the thing off itself or lost it, otherwise who did it.
void Stage::stripped(Actor& a, int by) {
    Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    a.bare = {};
    a.bare.by = by;
    if (a.e.dead) return;
    // Hardly anybody bears that. Only the very thickest skin laughs it off.
    const float s = clampf(0.78f + 0.50f * T(SHAMEFUL) + 0.20f * T(TEARFUL) + 0.15f * T(VAIN) - 0.45f * T(BRAVADO), 0.25f, 1.f) * (by == -2 ? 0.45f : 1.f);
    a.bare.deep = s;
    m.wept = m.dry = 0;                                            // there are tears for this, however much it has cried today
    m.add(SHAME, s), m.add(DISTRESS, 0.6f * s);
    m.shamed = std::min(40.f, m.shamed + (by == -2 ? 1.f : 2 + 8 * s));
    if (by == -2) return;
    m.add(SADNESS, 0.55f * s), m.add(PANIC, 0.20f * s), m.emo[JOY] = 0, m.emo[SWAGGER] *= 0.2f;
    a.bare.fit = (12 + 20 * s) * a.e.mind.why.range(0.85f, 1.25f), a.bare.word = 0.12f, a.bare.gest = 0, a.bare.wait = a.e.mind.why.range(3.5f, 9);      // first it only cries
    if (!line() && 0.20f + 0.45f * T(SHAMEFUL) + 0.25f * T(COWARD) + 0.15f * T(TOUCHY) - 0.25f * T(SOCIAL) - 0.30f * T(BRAVADO) > 0.38f) a.bare.hide = a.e.mind.why.range(50, 200) * s;
    // some would forgive him anything but this
    if (by == -1 && 0.30f * T(GRUDGE) + 0.30f * T(PRIDE) + 0.30f * T(SHAMEFUL) + 0.20f * T(TEMPER) - 0.30f * T(TRUSTING) - 0.20f * std::max(m.trust, 0.f) + a.e.mind.why.range(-0.10f, 0.22f) > 0.74f) {
        a.bare.hates = true, hated_++;
        m.handWhy = S_SLEEVE_OFF, m.trust = std::min(m.trust, -0.60f - 0.35f * T(GRUDGE)), m.belief[B_HAND_CRUEL] = sat(m.belief[B_HAND_CRUEL] + 0.40f), m.belief[B_HAND_KIND] *= 0.3f, m.hand.lose(120), m.add(RAGE, 0.45f);
    } else if (by >= 0) {
        Relation& r = m.relation(by);
        r.like = std::max(-1.f, r.like - 0.45f), r.heat = 1;
        if (T(GRUDGE) + T(PRIDE) > 1.1f) a.vow = by;
    }
}
// Everybody who has it before his eyes makes something of it.
void Stage::gape(Actor& a, float dt, Fx& fx) {
    if ((a.bare.look -= dt) > 0) return;
    a.bare.look = a.e.mind.why.range(0.4f, 0.9f);
    Mind& m = a.e.mind;
    if (a.held || a.hidden || m.out() || m.phys[AWAKE] < 0.4f || a.will.nap > 0 || a.dying > 0 || a.agony.stage >= 3 || m.ordeal.tier() >= 3 || m.emo[PANIC] > 0.55f || !a.e.sees()) return;
    auto T = [&](Trait t) { return m.trait[t]; };
    // ---- the news goes round, whether that one is there or not
    if (a.tale.what == S_SEE_NAKED && a.tale.about >= 0 && a.tale.hops < 5 && (a.bare.tell -= 0.65f) <= 0 && a.speaking <= 0.05f && a.talking < 0) {
        for (auto& k : actors) {
            if (k.get() == &a || k->e.dead || k->held || k->hidden || k->e.id == a.tale.about || k->talking >= 0 || k->speaking > 0.05f || k->e.mind.phys[AWAKE] < 0.4f || k->will.nap > 0) continue;
            if (length(shoulder(*k) - shoulder(a)) > 0.13f || knowing(*k, N_::Shame, a.tale.about) >= 2) continue;
            const Actor* x = find(a.tale.about);
            if (!x || !talk(a, a.tale.hops ? Topic::AboutShame : Topic::BareSaw, 0.45f, fx, k->e.id)) break;
            a.regard = shoulder(*k), a.regardT = 2, a.wear = anyOf(*k, {Mien::Gloat, Mien::Smug, Mien::Laugh}), a.wearT = 2.2f, a.bare.tell = k->e.mind.why.range(14, 40);
            if (a.e.hands() && a.order.left <= 0.05f) act(a, anyOf(*k, {Act::PointLaugh, Act::CoverMouth, Act::TalkHands, Act::HoldSides}), shoulder(*x), 1.0f, 1.8f);
            learnt(*k, Ken::Deed, x->e.id, N_::Shame, foot(*x), false, a.e.id);
            k->e.mind.add(JOY, 0.10f), k->e.mind.emo[BOREDOM] *= 0.7f, feel(*k, S_TALKED, 0.6f, a.e.id, shoulder(a)), m.add(JOY, 0.08f), gossips_++;
            if (std::fabs(k->tale.charge) < 0.3f) k->tale = {S_SEE_NAKED, x->e.id, -0.45f, a.tale.hops + 1};
            break;
        }
    }
    // ---- it is there, before everybody's eyes
    Actor* x = nullptr;
    float d = 0.34f;
    for (auto& k : actors) {
        if (k.get() == &a || !k->e.naked() || k->e.dead || k->hidden || k->bare.used > 40) continue;
        if (a.bare.of == k->e.id && lived_ < a.bare.again) continue;
        if (const float l = length(shoulder(*k) - shoulder(a)); l < d && seen(a, shoulder(*k))) d = l, x = k.get();
    }
    if (!x || (a.bare.of != x->e.id && lived_ < a.bare.again - 12)) return;
    if (m.ordeal.rules() || a.speaking > 0.05f || a.talking >= 0) return;
    if (x->e.mind.ordeal.tier() >= 4 || x->dying > 0 || x->e.bleeding() > 0.25f) return;       // that is no longer funny
    const Relation* r = m.knows(x->e.id);
    const float like = r ? r->like : 0, bond = r ? r->bond : 0;
    const float care = -0.15f + 0.75f * T(EMPATHY) + 0.80f * std::max(like, 0.f) + 0.45f * bond + 0.22f * float(a.e.naked()) + 0.12f * T(POLITE) - 0.45f * T(CRUEL) - 0.25f * T(HUMOUR) + 0.35f * (seedFloat(a.e.seed * 7 + uint64_t(x->e.id)) - 0.5f);
    const vec3 at = shoulder(*x);
    a.bare.of = x->e.id, a.bare.again = lived_ + (x->bare.fit > 0 ? a.e.mind.why.range(7, 18) : a.e.mind.why.range(28, 80)), a.regard = at, a.regardT = 2.5f;
    if (care > 0.10f && decent(a, x->e.id, true)) {
        worried_++, a.wear = anyOf(a, {Mien::Tender, Mien::Sad, Mien::Uneasy}), a.wearT = 2.5f;
        Actor* mean = x->bare.by2 >= 0 && lived_ - x->bare.jeerAt < 5 ? find(x->bare.by2) : nullptr;
        if (mean && mean != &a && a.e.mind.why.due(0.35f + 0.5f * T(BRAVADO) + 0.3f * T(LOYAL) - 0.4f * T(COWARD))) {      // stands before it
            talk(a, Topic::BareDefend, 0.75f, fx, mean->e.id), a.regard = shoulder(*mean), a.wear = Mien::Glare, defended_++;
            if (a.e.hands()) act(a, anyOf(a, {Act::ArmsWide, Act::Point, Act::HandsHips, Act::PalmsOut}), shoulder(*mean), 1.2f, 1.8f);
            mean->e.mind.add(SHAME, 0.22f), mean->bare.again = lived_ + a.e.mind.why.range(40, 90);
        } else talk(a, Topic::BareWorry, 0.5f, fx, x->e.id);
        feel(*x, S_COMFORTED, 0.6f, a.e.id, shoulder(a)), closer(a, *x, 0.04f);
        x->bare.fit *= 0.75f;
        if (spare(a) && !x->held && !line()) queue(a, D_COMFORT, x->e.id, -1, true, foot(*x), 0.040f);
        return;
    }
    const float cold = m.quiet && !m.snapped ? 0.35f : 0.94f - 0.5f * std::max(care, 0.f);
    if (a.e.mind.why.range(0, 1) > cold) { a.regard = foot(a) + a.g.r2 * 0.05f, a.regardT = 1.5f; return; }                // looks the other way
    if (!consent(a, D_MOCK, x->e.id)) return;
    jeered_++;
    a.wear = anyOf(a, {Mien::Laugh, Mien::Laugh, Mien::Gloat, Mien::Smug, Mien::Beam}), a.wearT = 2.6f, a.gloat = std::max(a.gloat, 0.7f);
    if (a.e.hands() && (a.order.left <= 0.3f || !a.will.busy)) act(a, anyOf(a, {Act::PointLaugh, Act::PointLaugh, Act::HoldSides, Act::HoldSides, Act::SlowClap, Act::PoundGround, Act::Dance, Act::CoverMouth}), at, 1.15f, a.e.mind.why.range(1.6f, 2.8f));
    if (!(a.e.mind.why.due(0.65f) && talk(a, Topic::BareLaugh, 0.62f, fx, x->e.id))) cry(a, Voice::Laugh, 0.6f, fx);
    // nothing lightens a hard life like somebody who is worse off
    m.add(JOY, 0.32f), m.add(SWAGGER, 0.10f), m.emo[BOREDOM] *= 0.5f, m.emo[DISTRESS] *= 0.75f, m.emo[SADNESS] *= 0.85f, m.phys[CORTISOL] *= 0.62f, m.lift(0.03f);
    feel(*x, S_MOCKED, 0.60f, a.e.id, shoulder(a));
    x->bare.used++, x->bare.by2 = a.e.id, x->bare.jeerAt = lived_, x->bare.fit = std::min(x->bare.fit + 1.2f, 40.f);
    if (std::fabs(a.tale.charge) < 0.6f || a.tale.what == S_SEE_NAKED) a.tale = {S_SEE_NAKED, x->e.id, -0.6f, 0}, a.bare.tell = std::min(a.bare.tell, a.e.mind.why.range(3, 14));
    // and once they have begun to laugh, somebody goes further
    if (spare(a) && !x->held && !line() && like < 0.3f && a.e.mind.why.due(0.10f + 0.30f * T(CRUEL) + 0.18f * T(DOMINANT) + 0.12f * T(IMPULSE) - 0.35f * T(EMPATHY))) {
        picked_++;
        queue(a, a.e.hands() && a.e.mind.why.due(0.6f) ? D_BULLY : D_SHOVE, x->e.id, -1, true, foot(*x), 0.036f);
    }
}
void Stage::shame(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Actor::Bare& b = a.bare;
    if (e.dead) return;
    auto T = [&](Trait t) { return m.trait[t]; };
    if (m.kindled) {                                               // it had given up on everything, and now it has not
        m.kindled = false, kindled_++;
        if (!m.ordeal.rules() && a.talking < 0 && !m.out()) {
            talk(a, Topic::Kindled, 0.45f, fx), a.wear = Mien::Relieved, a.wearT = 3;
            if (e.hands() && a.order.left <= 0.2f) act(a, anyOf(a, {Act::Stretch, Act::Fists, Act::HandOnChest, Act::WipeBrow}), shoulder(a), 1.0f, 2.2f);
        }
    }
    gape(a, dt, fx);
    if (!e.naked()) { if (b.deep > 0) m.emo[SHAME] *= 0.5f, m.add(RELIEF, 0.35f * b.deep), b.deep = b.fit = b.hide = 0, b.hates = false, b.used = 0; return; }
    if (b.fit <= 0 && b.hide <= 0) return;
    if (m.out() || m.phys[AWAKE] < 0.25f || m.ordeal.rules() || a.dying > 0) return;
    const vec3 eye = hand_.there ? hand_.p : shoulder(a) + a.g.r2 * 0.1f;
    if (b.fit > 0) {
        b.fit -= dt;
        // it cries with everything it has
        const float k = b.deep * smooth(0, 4, b.fit);
        m.dry = 0, m.wept = std::min(m.wept, 0.4f);
        m.phys[TEARS] = std::max(m.phys[TEARS], std::min(m.phys[TEARS] + 1.6f * dt, 0.55f * k + 0.45f * std::min(1.f, 1.2f * k)));
        m.emo[SHAME] = std::max(m.emo[SHAME], 0.95f * k), m.emo[SADNESS] = std::max(m.emo[SADNESS], 0.5f * k);
        if (a.talking >= 0) return;
        if ((b.gest -= dt) <= 0) {
            b.gest = a.e.mind.why.range(0.9f, 2.1f);
            const Act g = anyOf(a, {Act::HideBody, Act::HideBody, Act::BawlRub, Act::BawlSky, Act::BawlRub, Act::FaceBuried, Act::HugLow, Act::NapeCover, T(TEMPER) > 0.5f ? Act::PoundGround : Act::Grovel});
            if (e.hands() && (a.order.left <= 0.3f || a.order.act != Act::Reach)) act(a, g, eye, 1.4f, b.gest + 0.1f), a.order.lean = g == Act::BawlSky ? vec3{-0.22f, 0, 0} : vec3{0.30f + 0.18f * a.e.mind.why.range(0, 1), a.e.mind.why.range(-0.15f, 0.15f), a.e.mind.why.range(-0.5f, 0.5f)};
            a.wear = g == Act::HideBody || g == Act::NapeCover ? a.e.mind.why.due(0.5f) ? Mien::Mortified : Mien::Bawling : Mien::Bawling, a.wearT = b.gest + 0.2f;
            a.regard = foot(a) + a.g.r2 * 0.05f, a.regardT = b.gest;             // it cannot look anybody in the face
        }
        if ((b.word -= dt) <= 0 && a.speaking <= 0.05f) {
            const bool his = b.by == -1, first = b.n++ == 0;
            Topic t = Topic::StripWail;
            float f = 0.95f;
            if (first) hush(a, fx);
            else if (b.fit < 5 && b.hates && !b.swore) t = Topic::StripHate, f = 0.75f, b.swore = true, a.wear = Mien::Grudge, a.wearT = 3;
            else if (his && threat_ && a.e.mind.why.due(0.35f)) t = Topic::StripBeg, f = 0.7f;
            else if (a.e.mind.why.due(0.55f)) t = Topic::StripSob, f = 0.55f;
            a.breath = 0, a.mute = 0;
            if (a.e.mind.why.due(first ? 1.f : 0.75f) && say(a, t, f, fx, -1, f > 0.9f ? 3 : 2) > 0) {} else cry(a, Voice::Sob, 0.75f, fx), a.rank = 2;
            if (first || t == Topic::StripWail) wailed_++;
            b.word = a.e.mind.why.range(0.4f, 1.5f), a.a.voiceWait = std::max(a.a.voiceWait, 2.f);
        }
    }
    if (b.hide <= 0 || a.held || !spare(a) || line()) return;
    // away from all these eyes
    b.hide -= b.fit > 0 ? 0.f : dt;
    const bool there = a.will.busy && a.will.now.deed == D_HIDE;
    if (!there && (b.wait -= dt) <= 0) b.wait = a.e.mind.why.range(5, 9), hid_++, a.will.chained = 0, a.will.drop(), queue(a, D_HIDE, -1, -1, true, lonely(a), 0.03f), a.think = 0;
    if (there && a.will.step > 0 && b.fit <= 0) {
        m.emo[SHAME] = std::max(m.emo[SHAME], 0.35f * b.deep);
        for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->hidden && (b.found -= dt * 0.2f) <= 0 && length(shoulder(*k) - shoulder(a)) < 0.10f && seen(*k, shoulder(a))) {       // found after all
            b.found = k->e.mind.why.range(4, 9), talk(a, Topic::StripHide, 0.5f, fx, k->e.id), a.regard = foot(a), a.regardT = 2;
            if (k->e.mind.why.due(0.4f)) a.will.drop(), queue(a, D_HIDE, -1, -1, true, lonely(a), 0.03f), a.think = 0;
            break;
        }
    }
}
