// Sixty souls at most, and one brain of silicon that thinks for all of them (REQUIREMENTS 493, 494).
//
// So many thoughts a second there are, and not one of them is wasted: whoever sleeps, is out cold or lies in a hand has nothing to
// decide, and what it leaves goes to those who have. Whoever bleeds, is hunted, is spoken to, leads others or is being looked at gets
// more. A thought is one look at what can be done now; whatever is left of its share goes into thinking the best of that through: is
// there a way at all and how long, is somebody else nearer, who is standing there, what did it lead to, and what comes after it.
#include "game/game.h"
#include "game/rules.h"

using namespace mind;
using namespace will;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

void Heads::fill(float dt) {
    claimed = next, next = 0;
    pool = std::min(pool + rate * power * dt, rate * power * 0.35f);
    second -= dt;
    if (second <= 0) second = 1, perSecond = spent, unused = std::max(0.f, rate * power - spent), spent = 0;
}
// How badly it needs its head just now.
float Stage::claims(const Actor& a) const {
    const Mind& m = a.e.mind;
    if (a.e.dead || m.out() || a.held || a.pinned || a.place == AT_PRESS || m.phys[AWAKE] < 0.2f) return 0;
    if (a.will.nap > 0 && m.arousal() < 0.45f) return 0;
    float w = 0.7f + 0.5f * m.trait[CLEVER];
    w += (a.perilT > 0 ? 2.5f : 0.f) + 1.5f * std::min(a.e.bleeding(), 1.f) + 0.9f * m.painTotal() + 0.8f * std::max(m.emo[FEAR], m.emo[PANIC]);
    w += (a.talking >= 0 ? 0.6f : 0.f) + (a.e.id == focus ? 0.6f : 0.f) + (a.gang == a.e.id ? 0.4f : 0.f) + 0.5f * std::max({m.need[N_FOOD], m.need[N_FREEDOM], m.need[N_SHIPPING]});
    if (a.will.busy && !Will::idle(a.will.now.deed)) w *= 0.7f;          // it knows what it is doing
    return w;
}
// Its share of the second that has just begun: how soon it thinks again, and how far.
float Stage::share(Actor& a, float& units) {
    Heads& h = *heads;
    const float c = claims(a);
    const float gap = clampf(0.40f / std::sqrt(std::max(c, 0.2f)), 0.13f, 0.65f) * (1 + 0.8f * a.e.mind.stiff()) * lerp(1, 0.5f, smooth(0.5f, 1, h.pool / (0.35f * h.rate * h.power)));      // much to spare: all the sooner
    const float mine = h.claimed > 0 ? h.rate * h.power * gap * c / h.claimed : Heads::LOOK * 2;
    units = std::min(std::max(mine, Heads::LOOK), std::max(h.pool, Heads::LOOK));
    return gap;
}
void Stage::thinks(Actor& a, std::vector<Offer>& menu, float units) {
    Heads& h = *heads;
    const float all = units;
    units -= Heads::LOOK;
    Mind& m = a.e.mind;
    const vec3 f = foot(a);
    static thread_local std::vector<std::pair<float, int>> top;
    top.clear();
    for (size_t i = 0; i < menu.size(); i++) if (const float s = a.will.pull(m, menu[i]); s > 0.02f) top.push_back({s, int(i)});
    std::sort(top.begin(), top.end(), [](auto& x, auto& y) { return x.first > y.first || (x.first == y.first && x.second < y.second); });
    const float own = std::max(might(a), 0.1f);
    float left = std::min(units, 60.f);
    int through = 0;
    for (auto& [s, i] : top) {
        if (left < 1) break;
        Offer& o = menu[size_t(i)];
        left -= 1;
        const float L = flat(o.at - f);
        if (L < 0.03f && o.who < 0) continue;                             // here and now, with itself: nothing to be weighed
        through++;
        // ---- is there a way, and how long is it really?
        if (L > 0.06f && L < 1.2f && left >= Heads::WAY && !rooted(a) && std::fabs(o.at.y - f.y) < 0.02f && a.e.sees()) {
            left -= Heads::WAY;
            float w = L;
            steer(a, {o.at.x, f.y, o.at.z}, o.who, 0, &w);
            if (w > 6) o.odds *= 0.25f, o.value *= 0.6f;                  // walled off
            else if (w > 1.08f * L) o.far = std::max(o.far, w - o.reach);
        }
        // ---- somebody else is after the same thing, and nearer to it
        float foes = 0, friends = 0;
        for (auto& k : actors) {
            if (k.get() == &a || k->e.dead || k->hidden || k->e.id == o.who) continue;
            const vec3 q = foot(*k);
            if (o.thing >= 0 && k->will.busy && k->will.now.thing == o.thing && k->will.now.deed == o.deed && flat(q - o.at) < L && o.deed != D_FEND && o.deed != D_SERVER && !(k->gang >= 0 && k->gang == a.gang)) o.odds *= 0.6f;
            if (flat(q - o.at) > 0.13f || std::fabs(q.y - o.at.y) > 0.05f) continue;
            const Relation* r = m.knows(k->e.id);
            if (!r) continue;
            if (r->fear > 0.3f || r->like < -0.35f) foes += (0.5f * r->fear + 0.5f * std::max(0.f, -r->like)) * std::min(might(*k) / own, 2.f);
            else friends += std::max(0.f, r->bond);
        }
        for (const life::Beast& b : hunters) if (b.life > 0 && b.state != life::Beast::Brood && b.state != life::Beast::Rest && o.deed != D_FEND && flat(b.p - o.at) < 0.28f && seen(a, b.p)) foes += 1;
        if (menaced(a) && length(hand_.p - o.at) < 0.12f && o.deed != D_SEEKHAND) foes += 0.6f;
        o.risk = sat(o.risk + 0.32f * std::min(foes, 1.6f) * (1.15f - 0.5f * m.trait[BRAVADO]) - 0.12f * std::min(friends, 1.5f));
        // ---- first things first
        if (a.e.bleeding() > 0.25f && !lifeSaving(o.deed) && !Will::idle(o.deed)) o.value *= 0.55f;
    }
    // ---- and then? What it could go on with from there, if it has nothing in mind yet
    if (left >= 6 && !a.will.busy && a.will.chained == 0 && a.perilT <= 0 && top.size() > 2) {
        left -= 4;
        const Offer& first = menu[size_t(top[0].second)];
        int best = -1;
        float bv = 0.24f;
        for (size_t j = 1; j < std::min<size_t>(top.size(), 14); j++) {
            Offer o = menu[size_t(top[j].second)];
            if (o.deed == first.deed || Will::idle(o.deed) || stanceOf(o.deed) == Stance::Hostile || stanceOf(o.deed) == Stance::Scared || o.who >= 0 || o.deed == D_FEND) continue;
            o.far = std::max(0.f, flat(o.at - first.at) - o.reach);
            if (const float s = a.will.pull(m, o); s > bv) bv = s, best = top[j].second;
        }
        if (best >= 0 && !Will::idle(first.deed)) after_ = menu[size_t(best)], afterOf_ = a.e.id;
    }
    const float used = all - std::max(left, 0.f) - std::max(0.f, units - 60.f);
    h.pool = std::max(0.f, h.pool - used), h.spent += used, h.looks++, h.through += through;
}
bool Stage::lifeSaving(Deed d) {
    switch (d) {
        case D_DRESS: case D_LICKWOUND: case D_FLEE: case D_HIDE: case D_BOLT: case D_RETREAT: case D_FEND: case D_BEG: case D_APPEAL: case D_SEEKHAND: case D_BEGHOME: case D_SHIELD: case D_CHECKUP: return true;
        default: return false;
    }
}

// ------------------------------------------------------------------------------------------------ how many there are
// Everybody alive, wherever it is: on the line, below, at home, in the pocket, in a parcel, behind the crates, out in the town.
int Game::souls() const {
    int n = 0;
    auto all = [&](const std::vector<std::unique_ptr<Actor>>& v) { for (auto& a : v) n += a && !a->e.dead; };
    for (const Stage* s : {&factory, &pit, &home}) all(s->actors), all(s->rovers);
    all(pocket), all(returning), all(lodgers);
    for (const Parcel& p : parcels) all(p.in);
    return n;
}
// How many may be down there, so that there is always room for a day's work above.
int Game::pitRoom() const {
    int down = 0, line = int(returning.size());
    for (auto& a : pit.actors) down += !a->e.dead;
    for (auto& a : factory.actors) line += !a->e.dead;
    for (const Parcel& p : parcels) line += int(p.in.size());
    return std::clamp(rules::SOULS - rules::LINE_SHARE - (souls() - down - line), 4, rules::PIT_CAP);
}
// In the night a lorry comes for what is left over down there, the weakest first, if there is no room for new ones any more.
void Game::lorry() {
    Fx quiet;
    for (;;) {
        int down = 0;
        Actor* worst = nullptr;
        for (auto& a : pit.actors) {
            if (a->e.dead) continue;
            down++;
            if (!worst || a->e.strength() < worst->e.strength()) worst = a.get();
        }
        if (!worst || down <= pitRoom()) return;
        const int id = worst->e.id;
        for (auto& a : pit.actors) if (a.get() != worst && !a->e.dead && a->e.mind.knows(id)) pit.feel(*a, S_FRIEND_DEAD, 0.3f + 0.6f * std::max(0.f, a->e.mind.knows(id)->bond), id);
        pit.letGo(*worst), pit.take(id), career.died++;
    }
}
