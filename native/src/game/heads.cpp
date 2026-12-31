// Sixty souls at most in the works, and one brain of silicon that thinks for all of them (REQUIREMENTS 494, 531).
//
// So many thoughts a second there are, and not one of them is wasted: whoever sleeps, is out cold or lies in a hand has nothing to
// decide, and what it leaves goes to those who have. Whoever bleeds, is hunted, is spoken to, leads others or is being looked at gets
// more. A thought is one look at what can be done now; whatever is left of its share goes into thinking the best of that through: is
// there a way at all and how long, is somebody else nearer, who is standing there, what did it lead to. What comes after it is the business of its plans (dreams.cpp).
#include "game/game.h"
#include "game/rules.h"

using namespace mind;
using namespace will;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

void Heads::fill(float dt) {
    claimed = next, next = 0;
    pool = std::min(pool + rate * power * dt, rate * power * 0.35f);
    if ((round -= dt) <= 0) {
        round = 0.7f, bar = 0;
        std::sort(heard.begin(), heard.end(), [](auto& x, auto& y) { return x.first < y.first || (x.first == y.first && x.second > y.second); });
        heard.erase(std::unique(heard.begin(), heard.end(), [](auto& x, auto& y) { return x.first == y.first; }), heard.end());
        if (int(heard.size()) > DEEP) std::nth_element(heard.begin(), heard.begin() + DEEP, heard.end(), [](auto& x, auto& y) { return x.second > y.second; }), bar = heard[DEEP].second;
        heard.clear();
    }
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
    if (watcher.y > 500) w *= 0.45f;                                    // nobody sees it: others need it more
    return w;
}
// Its share of the second that has just begun: how soon it thinks again, and how far.
float Stage::share(Actor& a, float& units) {
    Heads& h = *heads;
    const float c = claims(a);
    if (h.heard.size() < 4096) h.heard.push_back({a.e.id, c});
    const float gap = clampf(0.40f / std::sqrt(std::max(c, 0.2f)), 0.13f, 0.65f) * (1 + 0.8f * a.e.mind.stiff()) * lerp(1, 0.5f, smooth(0.5f, 1, h.pool / (0.35f * h.rate * h.power)));      // much to spare: all the sooner
    const float mine = h.claimed > 0 ? h.rate * h.power * gap * c / h.claimed : Heads::LOOK * 2;
    units = std::min(std::max(mine, Heads::LOOK), std::max(h.pool, Heads::LOOK));
    if (h.bar > 0 && c <= h.bar) units = Heads::LOOK;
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
        // ---- what lies on the way there: those it had better not meet, and holes
        if (L > 0.08f && left >= 2) {
            left -= 2;
            const vec3 go = (o.at - f) * (1 / L);
            auto beside = [&](vec3 q, float wide) { const float u = clampf(dot(q - f, go), 0.03f, L - 0.03f); return std::fabs(q.y - f.y) < 0.05f && flat(q - (f + go * u)) < wide; };
            float met = 0;
            for (auto& k : actors) {
                if (k.get() == &a || k->e.dead || k->hidden || k->e.id == o.who || !beside(foot(*k), 0.07f) || !seen(a, shoulder(*k))) continue;
                const Relation* r = m.knows(k->e.id);
                const Thing* t = k->item >= 0 ? thing(k->item) : nullptr;
                const bool armed = t && (t->sharp() || t->kind == Thing::Gun);
                if (r && (r->fear > 0.25f || r->like < -0.3f)) met += (armed ? 1.6f : 0.8f) * std::min(might(*k) / own, 1.6f); else if (armed && (!r || r->like < 0.2f)) met += 0.35f;
            }
            Pitfall pit[12];
            if (o.deed != D_ESCAPE && o.deed != D_BOLT) for (int k = 0, n = pitfalls(o.at, pit); k < n; k++) if (beside(pit[k].at, pit[k].r + 0.02f)) met += 0.25f;
            o.risk = sat(o.risk + 0.28f * std::min(met, 1.8f) * (1.15f - 0.6f * m.trait[BRAVADO]));
        }
        // ---- and what then? Of two things alike it takes the one from which the next is not far: errands lie on one way
        if (through <= 8 && left >= 3 && !Will::idle(o.deed)) {
            left -= 3;
            float then = 0;
            int looked = 0;
            for (auto& [s2, j] : top) {
                const Offer& q = menu[size_t(j)];
                if (j == i || (q.deed == o.deed && q.who == o.who) || Will::idle(q.deed)) continue;
                if (++looked > 10) break;
                then = std::max(then, s2 * (1 - sat(flat(q.at - o.at) / 0.22f)));
            }
            o.value = std::min(o.value * (1 + 0.35f * sat(then / std::max(s, 0.05f))), 1.4f);
        }
        // ---- first things first
        if (a.e.bleeding() > 0.25f && !lifeSaving(o.deed) && !Will::idle(o.deed)) o.value *= 0.55f;
        // ---- and what will come of it? Only the first few are worth that much thought
        if (through <= 3 && left >= 3 && !Will::idle(o.deed)) left -= 3, imagines(a, o);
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
// The works hold sixty of them; what lives in the pit, at home and out there does not count.
int Game::inWorks() const {
    int n = int(returning.size());
    for (auto& a : factory.actors) n += !a->e.dead;
    for (auto& a : lodgers) n += a && !a->e.dead;
    return n;
}
