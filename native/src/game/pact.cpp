// What has been agreed on holds. Every bargain and every promise is written down with whoever owes it: until when, to whom,
// what for. They act on it, remind each other of it, and breaking one's word has a price.
#include "game/stage.h"

using namespace mind;
using namespace will;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

// ------------------------------------------------------------------------------------------------- the ledger
Pact* Stage::pact(Actor& by, int to, Pact::Kind k) {
    for (Pact& p : by.pacts) if (p.kind == k && (to < 0 || p.to == to)) return &p;
    return nullptr;
}
bool Stage::sworn(const Actor& by, int to, Pact::Kind k) const {
    for (const Pact& p : by.pacts) if (p.kind == k && p.to == to) return true;
    return false;
}
Pact& Stage::pledge(Actor& by, Actor& to, Pact::Kind k, float secs, float ml, int about, int what) {
    agreed[k]++;
    if (k != Pact::Secret) if (Pact* p = pact(by, to.e.id, k)) { p->left = std::max(p->left, secs), p->ml = std::max(p->ml, ml), p->about = about, p->what = what; return *p; }
    if (by.pacts.size() >= 12) by.pacts.erase(by.pacts.begin());
    Pact& n = by.pacts.emplace_back();
    n.kind = k, n.to = to.e.id, n.ml = ml, n.about = about, n.what = what, n.left = secs;
    return n;
}
void Stage::truce(Actor& a, Actor& b, float secs) {
    pledge(a, b, Pact::Peace, secs), pledge(b, a, Pact::Peace, secs);
    for (int k = 0; k < 2; k++) {
        Actor &x = k ? b : a, &y = k ? a : b;
        Relation& r = x.e.mind.relation(y.e.id);
        r.heat = 0;
        if (x.vow == y.e.id) x.vow = -1;
        if (x.lastFoe == y.e.id) x.lastFoe = -1, x.foeT = 0;
        if (x.will.busy && x.will.now.who == y.e.id && stanceOf(x.will.now.deed) == Stance::Hostile) x.will.drop(), x.foe = -1;
    }
}
void Stage::lend(Actor& from, Actor& to, float ml) {
    Relation& r = from.e.mind.relation(to.e.id);
    r.owes += ml;
    pledge(to, from, Pact::Pay, 150, r.owes);
}
// What is owed is handed back, as far as it goes. Returns what is still open.
float Stage::repay(Actor& by, Actor& to, Fx& fx) {
    Relation& r = to.e.mind.relation(by.e.id);
    Pact* p = pact(by, to.e.id, Pact::Pay);
    const float due = std::max(r.owes, p ? p->ml : 0.f), got = due > 0 ? pay(by, to, due) : 0;
    r.owes = std::max(0.f, due - got);
    if (r.owes < 0.05f) r.owes = 0;
    if (p) { p->ml = r.owes; if (r.owes <= 0) settled(by, to, *p, true, fx), std::erase_if(by.pacts, [&](const Pact& k) { return k.kind == Pact::Pay && k.to == to.e.id; }); }
    return r.owes;
}
// The word was kept, or it was not. Both of them remember which.
void Stage::settled(Actor& by, Actor& to, const Pact& p, bool well, Fx& fx) {
    (well ? kept : broken)[p.kind]++;
    Mind &m = by.e.mind, &q = to.e.mind;
    Relation& r = q.relation(by.e.id);
    if (well) {
        r.respect = sat(r.respect + 0.10f), r.like = std::min(1.f, r.like + 0.07f), m.add(SWAGGER, 0.05f);
        if (p.kind != Pact::Peace && p.kind != Pact::Lease) closer(by, to, 0.03f);
        r.trust.gain(8);
        if (p.kind == Pact::Pay || p.kind == Pact::Guard || p.kind == Pact::Stay) r.trust.prove(Trust::Word, 15);
        if (p.kind == Pact::Secret) r.trust.prove(Trust::Secret, 15);
        if (p.kind == Pact::Help || p.kind == Pact::Guard) if (p.strikes < 0) r.trust.prove(Trust::Stood, 25);
        return;
    }
    if (p.kind == Pact::Join) { r.like = std::max(-1.f, r.like - 0.05f), q.add(SADNESS, 0.05f); return; }
    feel(to, S_BETRAYED, p.kind == Pact::Pay || p.kind == Pact::Peace ? 0.8f : 0.6f, by.e.id, shoulder(by));
    r.respect = std::max(0.f, r.respect - 0.25f), r.like = std::max(-1.f, r.like - 0.25f), r.bond *= 0.6f;
    to.settled &= ~(1u << (p.kind == Pact::Pay ? says::Accuse::Owes : says::Accuse::Lied));               // it will bring it up
    to.tale = {p.kind == Pact::Pay ? S_ROBBED : S_BETRAYED, by.e.id, -0.8f, 0};                          // and tell the others
    by.guilt = std::max(by.guilt, 0.3f + 0.6f * m.trait[EMPATHY]);
    if (p.kind == Pact::Guard && by.ward == to.e.id) by.ward = -1, by.wardT = 0;
    if (p.kind == Pact::Guard && p.ml > 0) lend(to, by, p.ml);                                            // the wages have to be given back
    (void)fx;
}
float Stage::honest(const Actor& a, int to) const {
    const Mind& m = a.e.mind;
    return sat(0.45f + 0.35f * m.trait[LOYAL] + 0.25f * m.trait[EMPATHY] + 0.2f * m.trait[POLITE] + 0.4f * bond(a, to) - 0.5f * m.trait[DECEIT] - 0.3f * m.trait[SELFISH]);
}
// Those two may not lay hands on each other: they have made peace, or belong together. Only blind rage forgets that.
bool Stage::bound(const Actor& a, const Actor& o) const {
    const bool one = a.gang >= 0 && a.gang == o.gang;
    if (!one && !sworn(a, o.e.id, Pact::Peace) && !sworn(a, o.e.id, Pact::Guard)) return false;
    return a.e.mind.emo[RAGE] < 0.88f && !(o.will.busy && o.will.now.who == a.e.id && (o.will.now.deed == D_FIGHT || o.will.now.deed == D_STAB || o.will.now.deed == D_BULLY));
}
// It has given its word to stand by that one.
bool Stage::protects(const Actor& a, int id) const { return sworn(a, id, Pact::Guard) || sworn(a, id, Pact::Help) || sworn(a, id, Pact::Stay) || a.ward == id; }

// ------------------------------------------------------------------------------------------------- ground
bool Stage::owns(const Actor& a, vec3 p, float r) const {
    if (!a.turf.on) return false;
    auto in = [&](vec3 at) { return flat(at - p) < r && std::fabs(at.y - p.y) < 0.03f; };
    return in(a.turf.at) || (a.turf.two && in(a.turf.other));
}
Actor* Stage::landlord(const Actor& a, vec3 p, float r) {
    for (auto& o : actors) if (o.get() != &a && !o->e.dead && owns(*o, p, r)) return o.get();
    return nullptr;
}
// May it be there? Friends, allies, tenants and whoever has made peace with the owner may.
bool Stage::welcome(const Actor& guest, const Actor& owner) const {
    return sworn(owner, guest.e.id, Pact::Lease) || bond(owner, guest.e.id) > 0.3f || (owner.gang >= 0 && owner.gang == guest.gang) || sworn(guest, owner.e.id, Pact::Guard);
}
// Sold is sold: from this moment the ground, and whatever is buried in it, belongs to the other one.
void Stage::cede(Actor& from, Actor& to, Fx& fx) {
    bool any = false;
    for (int& k : cage.owner) if (k == from.e.id) k = to.e.id, any = true;
    if (any) feel(to, S_ROOM_GOT, 0.8f), feel(from, S_ROOM_LOST, 0.3f);
    if (from.turf.on) {
        const vec3 at = from.turf.two ? from.turf.other : from.turf.at;
        if (from.turf.two) from.turf.two = false; else from.turf = {};
        for (Crumbs& k : crumbs) if (k.owner == from.e.id && flat(k.p - at) < 0.06f) k.owner = to.e.id;
        for (Thing& t : things) if (t.owner == from.e.id && t.body >= 0 && flat(phys.bodies[size_t(t.body)].p - at) < 0.06f) t.owner = to.e.id;
        if (!to.turf.on) to.turf = {true, at, 0, false, {}, site};
        else if (!to.turf.two) to.turf.two = true, to.turf.other = at;
        else to.turf.other = at;
        feel(to, S_ROOM_GOT, 0.5f, from.e.id);
        queue(to, D_PATROL, -1, -1, true, at, 0.05f);
        any = true;
    }
    Cage& c = cageAt(foot(from));
    if (c.hoarder == from.e.id) c.hoarder = to.e.id, any = true;
    if (any) queue(from, D_STROLL, -1, -1, true, spot(from, 0.09f, 0.25f), 0.022f);           // and leaves it
    pledge(to, from, Pact::Peace, 120), pledge(from, to, Pact::Peace, 120);
    (void)fx;
}

// ------------------------------------------------------------------------------------------------- living up to it
void Stage::pacts(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    if (a.turf.on && a.turf.site != site) a.turf = {};                      // that was somewhere else
    const bool line = rooted(a);
    const bool free = !a.held && !m.out() && !m.ordeal.rules() && a.dying <= 0 && a.talking < 0 && !a.pinned && !a.bind;
    const bool idle = free && !line && !a.lying && (!a.will.busy || a.will.now.deed <= D_WANDER || a.will.now.deed == D_HUM || a.will.now.deed == D_SULK || a.will.now.deed == D_STROLL || a.will.now.deed == D_PLAY || a.will.now.deed == D_STAKE || a.will.now.deed == D_EXPLORE || a.will.now.deed == D_PATROL || a.will.now.deed == D_STRUT || a.will.now.deed == D_SWAT || a.will.now.deed == D_NEST) && a.will.chained == 0;
    for (size_t i = 0; i < a.pacts.size(); i++) {
        Pact p = a.pacts[i];
        Actor* o = find(p.to);
        if (!o) { if ((a.pacts[i].left -= dt) < -60) a.pacts.erase(a.pacts.begin() + long(i--)); continue; }       // not here: it holds until they meet again
        if (o->e.dead) { a.pacts.erase(a.pacts.begin() + long(i--)); continue; }
        a.pacts[i].left -= dt, a.pacts[i].asked = std::max(0.f, p.asked - dt), p = a.pacts[i];
        const float d = way(foot(a), foot(*o));
        auto over = [&](bool well) { a.pacts.erase(a.pacts.begin() + long(i--)), settled(a, *o, p, well, fx); };
        Actor* enemy = nullptr;                                             // somebody has fallen upon the other one
        for (auto& x : actors) if (x.get() != &a && x->will.step + int(x->will.t > 0.4f) > 0 && victimOf(*x) == o) enemy = x.get();
        switch (p.kind) {
            case Pact::Pay: {
                const float have = worth(a.purse, 3);
                if (idle && have > 0.9f * p.ml && p.asked <= 0 && (p.left < 60 || honest(a, p.to) > 0.55f) && honest(a, p.to) > 0.42f && d < 1.2f && o->talking < 0 && a.heart.allows(heart::words(Move::PaidBack, 0)))
                    a.pacts[i].asked = 12, queue(a, D_CHAT, p.to, 1000 + AIM_PAY, true, foot(*o), 0.085f), a.think = 0;
                if (p.left > 0) break;
                // it is due, and the other one has not forgotten
                if (p.asked <= 0 && !o->held && o->talking < 0 && o->will.chained < 3 && !line && d < 1.2f) a.pacts[i].asked = 30, queue(*o, D_CHAT, a.e.id, 1000 + AIM_REMIND, true, foot(a), 0.085f);
                if (p.left < -90 || p.strikes >= 2) {
                    // it does not pay. Whatever ground it has goes to the one it owes.
                    const float gone = p.ml;
                    over(false);
                    if (a.turf.on) cede(a, *o, fx), o->e.mind.relation(a.e.id).owes = 0;
                    else if (gone > 0.2f && !line && o->e.hands() && chance(*o, a) > 0.5f) queue(*o, D_ROB, a.e.id, -1, true, foot(a), 0.036f);
                }
                break;
            }
            case Pact::Guard: case Pact::Stay: case Pact::Help: {
                if (p.kind == Pact::Guard) a.ward = p.to, a.wardT = std::max(p.left, 0.1f);
                const bool nap = o->will.busy && o->will.nap > 0;
                if (nap && p.kind == Pact::Guard && d < 0.3f && (enemy || (threat_ && length(hand_.p - shoulder(*o)) < 0.25f)))      // that is what a watchman is for
                    o->will.finish(o->e.mind, 0.1f), o->think = 0, call(a, p.to, Topic::WarnHand, 0.8f, fx, p.to), feel(*o, S_WARNED, 0.7f, a.e.id, shoulder(a)), woken++;
                if (enemy && free && !line && d < 0.5f && enemy->e.id != a.e.id) {
                    const bool there = a.will.busy && (a.will.now.who == enemy->e.id || a.will.now.who == p.to);
                    if (there) { a.pacts[i].strikes = -1; break; }
                    if (p.strikes < 0 && p.asked > 0) break;                      // has just had its say
                    const bool brave = a.e.hands() && m.emo[PANIC] < 0.6f && honest(a, p.to) + 0.5f * chance(a, *enemy) - 0.45f * m.trait[COWARD] + (p.kind == Pact::Guard ? 0.15f : 0.f) > 0.5f;
                    if (brave) { a.will.drop(), a.think = 1, queue(a, chance(a, *enemy) > 0.3f ? D_FIGHT : D_MEDIATE, enemy->e.id, -1, true, foot(*enemy), 0.034f), a.pacts[i].strikes = -1, a.pacts[i].asked = 4; break; }
                    if (p.strikes >= 0 && enemy->will.t > 5 && o->struckT > 0) over(false);       // stood by and watched
                    break;
                }
                if (p.kind == Pact::Help) { if (p.strikes < 0 && !enemy) over(true); else if (p.left <= 0) a.pacts.erase(a.pacts.begin() + long(i--)); break; }
                if (p.left <= 0) { over(true); break; }
                // keeps close, wherever the other one goes
                if (idle && !o->held && o->place != AT_BOX && d > (p.kind == Pact::Guard ? 0.10f : 0.16f) && d < 2 && p.asked <= 0)
                    a.pacts[i].asked = 3, queue(a, D_WANDER, -1, -1, true, foot(*o) + normalize(vec3{foot(a).x - foot(*o).x, 0, foot(a).z - foot(*o).z} + vec3{1e-4f, 0, 0}) * 0.055f, 0.025f), a.think = 0, a.will.drop();
                break;
            }
            case Pact::Peace:
                if (victimOf(a) == o && victimOf(*o) != &a && a.will.now.deed != D_GRAPPLE && a.will.t > 0.5f) {
                    std::erase_if(o->pacts, [&](const Pact& k) { return k.kind == Pact::Peace && k.to == a.e.id; });
                    over(false);
                    for (auto& w : actors) if (w.get() != &a && w.get() != o && !w->e.dead && seen(*w, shoulder(a)) && flat(foot(*w) - foot(a)) < 0.3f) { Relation& r = w->e.mind.relation(a.e.id); r.respect = std::max(0.f, r.respect - 0.1f), r.like = std::max(-1.f, r.like - 0.08f); }
                } else if (p.left <= 0) over(true);
                break;
            case Pact::Secret:
                if (p.strikes > 0) { over(false); if (!line && o->talking < 0 && d < 1.2f) queue(*o, D_CHAT, a.e.id, 1000 + AIM_REMIND, true, foot(a), 0.085f); }
                else if (p.left <= 0) over(true);
                break;
            case Pact::Lease: if (p.left <= 0) a.pacts.erase(a.pacts.begin() + long(i--)); break;
            case Pact::Join: {                                              // said and done
                if (a.will.busy && int(a.will.now.deed) == p.what) { over(true); break; }
                const bool waits = a.will.chained > 0 && int(a.will.chain[0].deed) == p.what;
                if (p.left <= 0) { over(false); break; }
                if (free && !waits && a.will.chained == 0 && !a.will.busy) queue(a, Deed(p.what), p.about, p.thing, true, p.at, p.reach), a.think = 0;
                break;
            }
            default: break;
        }
    }
    // who raises a hand against its own gang does not belong to it any longer
    if (Actor* v = victimOf(a); v && a.gang >= 0 && v->gang == a.gang && victimOf(*v) != &a && a.will.t > 1 && a.will.now.deed != D_GRAPPLE) {
        feel(*v, S_BETRAYED, 0.7f, a.e.id, shoulder(a));
        if (a.gang == a.e.id) { for (auto& k : actors) if (k.get() != &a && k->gang == a.e.id) k->gang = -1; }
        a.gang = -1, broken[Pact::Peace]++;
    }
}
// Whoever has agreed to something with somebody sets about it.
void Stage::join(Actor& a, Actor& o) {
    if (a.will.chained < 1) return;
    const Offer& k = a.will.chain[0];
    Pact& p = pledge(a, o, Pact::Join, 45, 0, k.who, int(k.deed));
    p.thing = k.thing, p.at = k.at, p.reach = k.reach, p.left = 45;
}
