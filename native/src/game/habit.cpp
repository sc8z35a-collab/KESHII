// Why a body does what it does between its deeds: something catches its eye, something itches, something weighs on it.
// Nothing here is drawn from a hat. Every one of them has ways of its own, and what it has just done it does not do again.
#include <algorithm>

#include "game/stage.h"

using namespace mind;

static float flat(vec3 v) { return std::sqrt(v.x * v.x + v.z * v.z); }
// The same creature leans to the same few gestures all its life.
static float ways(const Eraser& e, Act k) { return Rng(e.seed * 131 + uint64_t(k) * 7919 + 17).f(); }

Act Stage::fitting(const Actor& a, std::initializer_list<Act> l) {
    std::vector<std::pair<Act, float>> w;
    for (Act k : l) w.push_back({k, 0.f});
    return fitting(a, w);
}
Act Stage::fitting(const Actor& a, const std::vector<std::pair<Act, float>>& l) {
    Act best = Act::Count;
    float top = -1e9f;
    for (auto& [k, fit] : l) {
        float s = fit + 0.55f * ways(a.e, k) + 0.12f * a.e.mind.why.range(0, 1);
        for (const Actor::Did& d : a.did) if (d.act == k) s -= 1.1f * std::exp(-float(lived_ - d.at) / 28);
        // two side by side do not move like one
        for (auto& o : actors) if (o.get() != &a && !o->hidden && o->order.left > 0 && o->order.act == k && length(foot(*o) - foot(a)) < 0.20f) s -= 0.4f;
        if (s > top) top = s, best = k;
    }
    return best;
}
void Stage::act(Actor& a, Act k, vec3 at, float urge, float secs) {
    // the hands say what the heart says
    if (!a.e.dead && !a.heart.allows(heart::hand(k))) {
        if (a.order.left > 0.05f && a.heart.allows(heart::hand(a.order.act))) return;      // and are at it already: asked anew every frame, they would never come to rest
        std::vector<std::pair<Act, float>> own;
        for (int i = 0; i < heart::gestures(a.heart.feel); i++) own.push_back({heart::gesture(a.heart.feel, i), 0.f});
        k = fitting(a, own);
    }
    if (a.did[0].act != k || lived_ - a.did[0].at > 3) {
        std::rotate(a.did.begin(), a.did.end() - 1, a.did.end());
        a.did[0] = {k, lived_};
    } else a.did[0].at = lived_;
    a.order = {k, at, urge, secs, {}, false};
}

// Of everything around it, what holds its eyes? What has been looked at enough loses its hold.
bool Stage::attention(Actor& a, vec3& at) {
    const Eraser& e = a.e;
    const Mind& m = e.mind;
    const vec3 s = shoulder(a);
    float top = 0.24f + 0.25f * std::max(m.emo[SADNESS], m.emo[DESPAIR]);
    int what = -1;
    auto see = [&](int id, vec3 p, float hold) {
        const float d = length(p - s);
        if (d > 0.60f || hold <= 0) return;
        hold *= 1.15f - d / 0.60f;
        for (const Actor::Sight& k : a.sights) if (k.id == id) hold *= 1 - 0.85f * std::exp(-float(lived_ - k.at) / 9);
        if (hold > top) top = hold, what = id, at = p;
    };
    for (auto& up : actors) {
        const Actor& o = *up;
        if (&o == &a || o.hidden) continue;
        const Relation* r = m.knows(o.e.id);
        const vec3 v = o.body >= 0 ? phys.bodies[size_t(o.body)].v : vec3{};
        float h = 0.16f + 3.0f * std::min(length(v), 0.25f) + (o.speaking > 0.1f ? 0.45f : 0.f) + (o.order.left > 0 ? 0.12f : 0.f);
        h += 0.55f * sat(o.e.bleeding() * 3) + (o.dying > 0 ? 0.8f : 0.f) + (o.will.busy && (o.will.now.deed == will::D_FIGHT || o.will.now.deed == will::D_QUARREL || o.will.now.deed == will::D_GRAPPLE) ? 0.7f : 0.f);
        if (r) h += 0.7f * r->fear + 0.35f * std::fabs(r->like) + 0.3f * r->bond;
        if (o.e.naked()) h += 0.2f;
        if (o.item >= 0) h += 0.25f * m.trait[GREED] + 0.25f * m.trait[JUMPY];
        see(o.e.id, restToWorld(o, {0, 55, 8}), h * (o.e.dead ? 0.6f + 0.6f * m.emo[FEAR] : 1.f));
    }
    if (hand_.there) see(-10, hand_.p, 0.35f + 1.8f * std::min(length(hand_.v), 0.4f) + 0.4f * m.emo[FEAR]);
    for (size_t i = 0; i < flies.size(); i++) if (flies[i].state != Fly::Dead) see(-20 - int(i % 8), flies[i].p, 0.30f + 0.2f * m.trait[TOUCHY]);
    for (const Crumbs& c : crumbs) if (c.ml > 0.2f) see(-40, c.p, 0.1f + 0.8f * m.need[N_FOOD]);
    for (const Thing& t : things) if (t.body >= 0 && t.holder != e.id) see(100000 + t.id, phys.bodies[size_t(t.body)].p, 0.15f + 0.3f * m.trait[CURIOUS] + (t.sharp() ? 0.2f : 0.f));
    int k = 0;
    const vec3 c = curio(a, k);
    if (k) see(-60 - k, c, 0.22f + 0.45f * m.trait[CURIOUS] + 0.25f * m.emo[BOREDOM]);
    if (what == -1) return false;
    std::rotate(a.sights.begin(), a.sights.end() - 1, a.sights.end());
    a.sights[0] = {what, lived_};
    return true;
}

// Between two deeds. Most of the time a body is simply still; what stirs it has a cause.
void Stage::fidget(Actor& a, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    const float fear = std::max(m.show(FEAR), m.show(PANIC)), hot = std::max(m.show(ANGER), m.show(RAGE)), sad = std::max(m.emo[SADNESS], m.emo[GRIEF]), bored = m.emo[BOREDOM], tired = m.phys[FATIGUE];
    // the fearful look about them all the time, the dull ones hardly ever
    const float stir = 0.25f + 0.9f * fear + 0.35f * hot + 0.4f * bored + 0.3f * m.trait[JUMPY] + 0.35f * m.arousal();
    a.idle = clampf(-std::log(std::max(a.e.mind.why.range(0, 1), 0.02f)) * 2.4f / stir, 0.7f, 11);
    if (m.emo[DESPAIR] > 0.6f || m.traffic.flow() == Flow::Dissociated) { a.regard = foot(a) + vec3{0, 0.004f, 0} + a.g.r2 * 0.05f, a.regardT = a.idle; if (a.e.mind.why.due(0.25f)) cry(a, Voice::Sigh, 0.15f, fx); return; }
    vec3 at;
    const bool caught = attention(a, at);
    if (caught) a.regard = at, a.regardT = std::min(a.idle, (0.7f + 1.5f * m.trait[FOCUS] + 0.8f * m.trait[CURIOUS]) * a.e.mind.why.range(0.7f, 1.4f));
    else a.regard = sad > 0.35f || tired > 0.6f ? foot(a) + a.g.r2 * 0.04f : shoulder(a) + a.g.r2 * 0.3f + a.g.r0 * (0.12f * noise1(float(lived_) * 0.13f, uint32_t(e.id))) + vec3{0, 0.02f, 0}, a.regardT = a.idle;      // lost in thought
    const bool stands = !a.lying && !a.air && !a.held && a.gait.kind == Gait::None && a.guide.kind == Guide::None && a.place != AT_BOX && a.place != AT_TRAY;
    // a weight that has rested on one corner too long is shifted
    if (stands && lived_ - a.shifted > 7 + 14 * m.trait[PATIENT]) { a.shifted = lived_, a.gait.press = 0.02f + 0.03f * tired; return; }
    if (stands && site != FACTORY && corners(a) == 2 && able(a) && !a.will.busy) {
        // somebody stands too near for its liking: it makes room
        for (auto& o : actors) {
            if (o.get() == &a || o->hidden || o->e.dead) continue;
            const vec3 d = foot(a) - foot(*o);
            if (flat(d) > 0.030f || std::fabs(d.y) > 0.02f || bond(a, o->e.id) > 0.2f - 0.3f * m.need[N_PRIVACY]) continue;
            const vec3 to = foot(a) + normalize(vec3{d.x, 0, d.z} + vec3{1e-4f, 0, 0}) * 0.020f;
            Pitfall pit[12];
            bool safe = open(a, normalize(to - foot(a)), 0.03f);
            for (int k = 0, n = pitfalls(to, pit); k < n; k++) safe &= flat(pit[k].at - to) > pit[k].r + 0.02f;
            if (safe) { will::Offer w; w.deed = will::D_WANDER, w.at = to, w.reach = 0.010f; a.will.begin(w), a.will.was = foot(a); return; }
            break;
        }
    }
    if (!e.hands() || a.order.left > 0 || a.e.mind.why.range(0, 1) > 0.30f + 0.5f * stir) return;
    std::vector<std::pair<Act, float>> w;
    w.reserve(48);
    auto may = [&](Act k, float f) { if (f > 0.25f) w.push_back({k, f}); };
    float ache = 0;
    for (float p : m.pain) ache = std::max(ache, p);
    may(Act::RubSpot, 1.4f * ache), may(Act::Dust, 1.3f * e.dirt + 0.25f * m.trait[CLEAN]), may(Act::Scratch, 0.35f + 0.7f * m.trait[TOUCHY] * e.dirt);
    may(Act::Stretch, 0.9f * tired * (1 - fear) - 0.1f), may(Act::YawnCover, 0.8f * tired + 0.5f * bored - 0.35f - fear), may(Act::WipeBrow, 0.9f * m.arousal() * tired);
    may(Act::DrumFingers, 0.9f * bored * (1 - m.trait[PATIENT]) + 0.4f * hot), may(Act::Sway, 0.8f * bored - 0.6f * fear), may(Act::HandsBehind, 0.45f * m.trait[DUTIFUL] + 0.2f * bored - fear), may(Act::TapHead, 0.6f * m.trait[CLEVER] * bored);
    may(Act::HugSelf, 0.9f * fear + 0.4f * m.emo[LONELY]), may(Act::NibbleNails, 1.1f * fear * (0.4f + m.trait[COWARD])), may(Act::WringHands, 0.9f * fear), may(Act::BiteFingers, 1.2f * m.show(PANIC)), may(Act::TugCollar, e.naked() ? 0.f : 0.7f * fear), may(Act::PeekFingers, m.show(PANIC));
    may(Act::Crossed, 0.8f * hot + 0.35f * m.trait[PRIDE] - fear), may(Act::CrackFists, hot * (0.4f + m.trait[TEMPER])), may(Act::Fists, 1.1f * hot), may(Act::HandsHips, 0.5f * m.trait[DOMINANT] + 0.3f * hot - fear);
    may(Act::HugLow, 0.9f * sad), may(Act::WipeTears, 1.1f * sad * (0.4f + m.trait[TEARFUL])), may(Act::HandsLap, 0.6f * sad + 0.4f * tired), may(Act::SmearEyes, 0.8f * sad), may(Act::HandOnChest, 0.7f * m.emo[GRIEF]);
    if (m.scum() > 0.5f) may(Act::MoneyRub, 0.6f * m.trait[GREED] * m.need[N_FOOD] + 0.2f), may(Act::ChestThump, 0.55f * m.trait[BRAVADO] - fear), may(Act::Flex, 0.5f * m.trait[VAIN] - fear);
    if (m.emo[JOY] > 0.35f) may(Act::Dance, 0.7f * m.emo[JOY]), may(Act::FistPump, 0.6f * m.emo[JOY]), may(Act::RubHands, 0.7f * m.emo[JOY] * m.trait[GREED]);
    may(Act::Balance, 0.8f * bored * m.trait[AGILE] - 0.5f * fear), may(Act::Swim, 0.7f * bored * m.trait[HUMOUR]), may(Act::BellyDrum, 0.5f * a.belly + 0.4f * m.trait[HUMOUR] * bored), may(Act::March, 0.7f * bored * m.trait[VIGOUR] - 0.4f * tired), may(Act::ShadowBox, 0.6f * m.trait[TEMPER] * m.trait[VIGOUR] + 0.3f * bored - fear), may(Act::Conduct, 0.6f * m.quirk[Q_HUM] + 0.5f * m.emo[JOY] * m.trait[DRAMA]), may(Act::Cradle, 0.7f * m.emo[LONELY] * m.trait[EMPATHY]), may(Act::HoldIt, a.bladder > 0.75f ? 1.6f * a.bladder - 0.6f : 0.f), may(Act::BlowNose, e.health.worst() == plague::Sniffle ? 0.9f : 0.f), may(Act::Bow, 0.f);
    if (caught) may(Act::Peer, 0.6f * m.trait[CURIOUS]), may(Act::ChinRub, 0.55f * m.trait[CLEVER]);
    if (w.empty()) return;
    const Act k = fitting(a, w);
    const float side = ways(e, Act::Count) < 0.8f ? 1.f : -1.f;                      // most are right-handed
    act(a, k, restToWorld(a, {-side * (7 + 7 * ways(e, k)), 24 + 24 * ways(e, k), 9}), 0.62f, (0.9f + 1.6f * m.trait[PATIENT] + 0.8f * bored) * a.e.mind.why.pause(0.75f, 1.3f));
}
// The next recording of a sentence, never one that has just been heard.
// Out of those that are true; whatever was heard not long ago stays away for hours of talk, not minutes.
uint32_t wordKey(std::string_view s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h | 1u; }
float Stage::worn(const Actor& a, std::string_view text) const {
    const uint32_t k = wordKey(text);
    float x = 0;
    for (const Actor::Mouthed& m : a.mouthed) if (m.key == k) x = std::max(x, sat(1 - float(lived_ - m.at) / 240));
    return x;
}
int Stage::fresh(const Actor& a, int kind, int id, int to) {
    if (!bank || !bank->ready()) return -1;
    float w[audio::PERSONAS];
    a.e.mind.persona(w);
    const int c = bank->choose(audio::Kind(kind), id, a.e.look.throat & 1, w, rng, [&](int i) {
        if (const uint8_t n = (*bank)[i].need; n && !holds(a, Claim(n), to)) return 0.f;
        if (kind == audio::SPOKEN) {
            const moods::Mood& md = heart::mood(Topic(id), (*bank)[i].odd);
            if (!a.heart.allows(md.feel)) return 0.f;
            if (md.cold && (!callous(a) || a.heart.worry > 0.15f || a.heart.feel == heart::Feel::Worried || a.heart.feel == heart::Feel::Grief)) return 0.f;      // "better him than me": only from one who means it
            if (to < 0 && heart::Hearer(md.to) == heart::Hearer::Human && md.act != uint8_t(heart::Speech::Aside) && !a.held && !hand_.there) return 0.f;      // to him, and he is not there
        }
        if (kind != audio::NAME && worn(a, bank->text(i)) > 0.25f) return 0.f;      // it has just said that
        for (size_t k = heard_.size(); k-- > 0;) if (heard_[k] == i) {
            const size_t ago = heard_.size() - k;
            return ago < 60 ? 0.0005f : ago < 200 ? 0.02f : 0.2f;
        }
        return 1.f;
    });
    if (c >= 0) { heard_.push_back(c); if (heard_.size() > 600) heard_.erase(heard_.begin()); }
    return c;
}
