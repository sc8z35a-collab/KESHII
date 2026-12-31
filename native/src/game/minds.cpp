// What the others are after, what will come of a thing, and what it is like when it comes otherwise (REQUIREMENTS 534, 535, 592).
#include "game/stage.h"

#include <utility>

using namespace mind;
using namespace will;
using heart::Sort;

int Stage::aimOf(Stim s) {
    switch (s) {
        case S_PUNCHED: case S_STABBED: case S_SHOT: case S_PUSHED: case S_HUMILIATED: case S_TRAPPED: case S_HELD_FAST: case S_SLEEVE_OFF: case S_CUT: case S_KNIFE_CUT:
        case S_TEAR: case S_THROWN: case S_SQUEEZE: case S_SHAKE: case S_PINNED: case S_STRETCH: case S_EYE_LOST: case S_BETRAYED: return Reads::Harm;
        case S_ROBBED: case S_BURGLED: case S_GIFT_TAKEN: case S_MIKAN_LOST: case S_BALE_LOST: return Reads::Rob;
        case S_HELPED: case S_RESCUED: case S_NURSED: case S_DRESSED_WOUND: case S_COMFORTED: case S_CONSOLED: case S_HUGGED: case S_KEEPSAKE: case S_WARNED: case S_GIFT: case S_STROKE: case S_HUSHED: return Reads::Help;
        case S_TALKED: case S_COMPANY: case S_PLAYED: return Reads::Company;
        default: return -1;
    }
}
// What sort it takes the other one for: as he is, once it knows him well; before that, whatever his face makes it think.
float Stage::supposed(const Actor& a, const Actor& o, Trait t) const {
    const Relation* r = a.e.mind.knows(o.e.id);
    const float known = r ? sat(r->known * 1.3f) : 0;
    return lerp(0.25f + 0.5f * a.e.mind.why.lean(uint32_t(o.e.id) * 97u + uint32_t(t)), o.e.mind.trait[t], known);
}
const Reads& Stage::mindOf(Actor& a, int who) {
    Reads* q = &a.reads_[0];
    for (Reads& k : a.reads_) { if (k.who == who) { q = &k; break; } if (k.at < q->at) q = &k; }
    if (q->who != who) *q = {}, q->who = who;
    if (lived_ - q->at < 0.7) return *q;
    q->at = lived_;
    const Mind& m = a.e.mind;
    // ---- what he has been like, as far as it has lived through it, seen it or been told
    if (lived_ - q->went > 45) {
        q->went = lived_, q->life.fill(0);
        const auto& log = m.annals.log;
        for (size_t i = log.size(), n = 0; i-- > 0 && n < 1500; n++) {
            const Trace& t = log[i];
            const int k = t.who == who ? aimOf(Stim(t.what)) : -1;
            if (k < 0) continue;
            q->life[size_t(k)] += float(t.weight) / 255 * (t.src == Trace::Own ? 1.f : t.src == Trace::Saw ? 0.7f : 0.35f) / (1 + 0.15f * float(m.now() - std::min(t.at, m.now())) / 1000);
        }
        if (who >= 0) for (const Ken& e : a.ken) if (e.kind == Ken::Deed && e.id == who) {
            namespace N = says::News;
            const float x = e.saw ? 0.5f : 0.3f;
            if (e.what == N::Thief) q->life[Reads::Rob] += x;
            else if (e.what == N::Brute || e.what == N::Cruel || e.what == N::Killer || e.what == N::Traitor) q->life[Reads::Harm] += x;
            else if (e.what == N::Kind) q->life[Reads::Help] += x;
        }
        for (float& x : q->life) x = x / (x + 0.6f);
    }
    float known = 0;
    for (float x : q->life) known += x;
    auto& s = q->aim;
    s.fill(0);
    s[Reads::Nothing] = 0.8f, s[Reads::Company] = 0.25f;
    for (size_t i = 0; i < Reads::AIMS; i++) s[i] += q->life[i];
    float seen_ = 0;
    if (who >= 0) {
        // ---- what it did to him he may want to pay back, the good and the bad
        if (const Relation* r = m.knows(who)) s[Reads::Harm] += 0.8f * r->harm * (r->sorry ? 0.4f : 1.f), s[Reads::Help] += 0.4f * r->help, s[Reads::Company] += 0.5f * r->bond;
        // ---- and what he looks like, and is at, just now
        if (const Glimpse* g = a.regards(who); g && lived_ - g->at < 8) {
            const bool me = g->on == a.e.id;
            seen_ = g->sure;
            s[Reads::Harm] += g->sure * (0.7f * g->angry + 0.3f * g->scorn + 0.4f * g->threat), s[Reads::Flee] += 0.7f * g->sure * g->afraid;
            s[Reads::Beg] += g->sure * (0.4f * g->hungry + 0.3f * g->sad), s[Reads::Rob] += 0.5f * g->sure * g->hungry * float(a.purse.x + a.purse.y > 0.05f), s[Reads::Company] += 0.4f * g->sure * g->glad;
            switch (g->doing) {
                case Glimpse::Attacks: s[Reads::Harm] += me ? 2.5f : 0.6f; break;
                case Glimpse::Quarrels: s[Reads::Harm] += me ? 0.8f : 0.2f; break;
                case Glimpse::Begs: s[Reads::Beg] += me ? 1.5f : 0.6f; break;
                case Glimpse::Flees: s[Reads::Flee] += 1.5f; break;
                case Glimpse::Cares: s[Reads::Help] += me ? 1.2f : 0.5f; break;
                case Glimpse::Talks: case Glimpse::Plays: s[Reads::Company] += 0.5f; break;
                case Glimpse::Sleeps: s[Reads::Nothing] += 4; break;
                case Glimpse::Lies: case Glimpse::Eats: case Glimpse::Works: case Glimpse::Mourns: s[Reads::Nothing] += 0.8f; break;
                default: break;
            }
        }
    } else {
        s[Reads::Harm] += 0.9f * m.belief[B_HAND_CRUEL], s[Reads::Help] += 0.9f * m.belief[B_HAND_KIND];
        if (hand_.there) seen_ = 0.6f, s[Reads::Harm] += hand_.tool == 1 || hand_.tool == 3 ? 0.9f : 0.f, s[Reads::Help] += hand_.tool == 2 ? 0.3f : 0.f;
    }
    s[Reads::Harm] *= 0.7f + 0.6f * m.trait[COWARD], s[Reads::Help] *= 0.7f + 0.6f * m.trait[TRUSTING];      // everybody sees what he is used to seeing
    float all = 0;
    for (float x : s) all += x;
    for (float& x : s) x /= all;
    q->sure = sat(0.12f + 0.45f * seen_ + 0.55f * known / (known + 0.5f));
    return *q;
}

// It goes through it in its head first: what will he do when I do that? Only for the few things it is seriously thinking of (Stage::thinks).
void Stage::imagines(Actor& a, Offer& o) {
    const Mind& m = a.e.mind;
    const int with = o.who >= 0 ? a.will.skill.tried(o.deed, o.who) : 0, ever = a.will.skill.tried(o.deed);
    const float been = 1 - std::exp(-(0.8f * float(with) + 0.25f * float(ever)));
    float g = lerp(0.25f, o.past, been);                              // most of what one does comes off somehow
    o.sure = 0.15f + 0.6f * been, o.react = 0;
    if (o.who >= 0) {
        const Reads& r = mindOf(a, o.who);
        const auto& p = r.aim;
        const float kind = p[Reads::Help] + p[Reads::Company], weak = o.how & Skill::Weak ? 1.f : 0.f, strong = o.how & Skill::Strong ? 1.f : 0.f;      // Weak: it is the weaker one of the two
        float x = 0;
        switch (heart::sort(o.deed)) {
            case Sort::Help: x = 0.3f + 0.5f * (kind + p[Reads::Beg]) - 1.2f * p[Reads::Harm] - 0.5f * p[Reads::Flee]; break;
            case Sort::Talk: case Sort::Fun: x = 0.15f + 0.9f * kind + 0.3f * p[Reads::Beg] - 1.3f * p[Reads::Harm] - 0.8f * p[Reads::Flee]; break;
            case Sort::Harm: x = 0.15f + 0.6f * p[Reads::Flee] + 0.35f * strong - 0.9f * weak - 0.4f * p[Reads::Harm]; break;
            case Sort::Take: x = 0.1f + (o.how & Skill::Unseen ? 0.4f : 0.f) + 0.3f * strong - 0.8f * weak - 0.5f * p[Reads::Harm]; break;
            default: break;
        }
        x = clampf(x, -1, 1);
        const float k = r.sure * (0.35f + 0.65f * m.trait[CLEVER]);
        o.react = k * (x - 0.25f), g = lerp(g, x, 0.6f * k), o.sure = sat(o.sure + 0.35f * k);
    }
    o.guess = clampf(g, -1, 1), minded_too_++;
}

// He has done something to it that it would, or would not, have thought him capable of.
void Stage::misjudged(Actor& a, int who, int did, float x) {
    if (who < 0 || x < 0.15f || a.e.dead) return;
    Reads* q = nullptr;
    for (Reads& k : a.reads_) if (k.who == who && lived_ - k.at < 30) q = &k;
    if (!q || q->sure < 0.3f) return;
    const Reads::Aim top = q->top();
    const bool bad = did == Reads::Harm || did == Reads::Rob, hit = q->aim[size_t(did)] > 0.2f || top == did;
    (hit ? readRight_ : readWrong_)++;
    q->went = -1e9;                                                   // now it sees him with other eyes
    const float trusted = q->aim[Reads::Help] + q->aim[Reads::Company], feared = q->aim[Reads::Harm] + q->aim[Reads::Rob];
    if (hit || (bad ? trusted < 0.35f : feared < 0.35f)) return;
    Relation& r = a.e.mind.relation(who);
    if (bad) r.trust.lose(40 * x); else r.trust.gain(20 * x), r.like = std::min(1.f, r.like + 0.06f * x), a.e.mind.add(RELIEF, 0.12f);
    a.gasp = {who, !bad, 3};
}

// It has come out otherwise than it had thought: it stands there for a moment, and has learnt more from it than from ten times the same.
void Stage::surprised(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    a.gaspT = std::max(0.f, a.gaspT - dt), a.gasp.t = std::max(0.f, a.gasp.t - dt);
    const float w = std::exchange(a.will.wonder, 0.f);
    if (const float k = std::fabs(w); k > 0) wonders_[k < 0.1f ? 0 : k < 0.2f ? 1 : k < 0.38f ? 2 : 3]++;
    if (a.e.dead || a.held || m.out() || m.ordeal.rules()) return;
    if (a.gasp.t > 0 && a.gasp.who >= 0 && a.speaking <= 0) {
        const Actor* o = find(a.gasp.who);
        a.wear = Mien::Shocked, a.wearT = 0.9f, astonished_++;
        if (o && o->body >= 0) a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 1.6f;
        if (a.gaspT <= 0 && saying(a, Move::Ways, a.gasp.good ? says::Ways::SuchToo : says::Ways::NotSuch, 0.45f, fx, a.gasp.who)) a.gaspT = 90;
        a.gasp = {};
        return;
    }
    if (std::fabs(w) < 0.38f) return;
    astonished_++;
    a.wear = w > 0 ? Mien::Relieved : Mien::Shocked, a.wearT = 1.1f, a.think = std::max(a.think, 0.5f + 0.4f * std::fabs(w));
    m.add(INTEREST, 0.12f), m.add(w > 0 ? RELIEF : DISTRESS, 0.10f * std::fabs(w));
    if (a.gaspT <= 0 && a.talking < 0 && m.why.due(0.25f + 0.5f * m.trait[TALKATIVE]) && saying(a, Move::Ways, w > 0 ? says::Ways::Better : says::Ways::Worse, 0.3f, fx)) a.gaspT = 120;
}

// What it takes them to be after changes what it is worth to do something now: to put one's things away, to keep off, to keep an eye on him.
void Stage::foresees(Actor& a, std::vector<Offer>& menu) {
    if (a.e.mind.out()) return;
    // the two nearest it can see are enough to think about
    const Glimpse* near[2] = {};
    const vec3 s = shoulder(a);
    for (const Glimpse& g : a.regard_) {
        if (g.who < 0 || g.dead || g.doing == Glimpse::Sleeps || !g.fresh(lived_) || length(g.where - s) > 0.25f) continue;
        if (!near[0] || length(g.where - s) < length(near[0]->where - s)) near[1] = near[0], near[0] = &g; else if (!near[1] || length(g.where - s) < length(near[1]->where - s)) near[1] = &g;
    }
    for (const Glimpse* g : near) if (g) {
        const Reads r = mindOf(a, g->who);
        const float rob = r.aim[Reads::Rob] * r.sure, harm = r.aim[Reads::Harm] * r.sure;
        if (rob > 0.15f) for (Offer& o : menu) if (o.deed == D_STASH || o.deed == D_HOARD) o.value += 0.8f * rob;
        if (std::max(rob, harm) < 0.22f) continue;
        bool off = false, eye_ = false;
        for (Offer& o : menu) if (o.who == g->who) { if (o.deed == D_KEEPOFF) off = true, o.value += harm; if (o.deed == D_EYE) eye_ = true, o.value += rob; }
        if (!off && harm > 0.22f && !rooted(a)) propose(a, menu, D_KEEPOFF, aside(a, g->where), 0.03f, 1.2f * harm, g->who);
        if (!eye_ && rob > 0.22f) propose(a, menu, D_EYE, foot(a), 1, rob, g->who);
    }
}
