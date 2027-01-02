// A life of its own: strolling and poking about, first aid, theft and turf, making peace and giving orders, friends and
// what one does for them. The offers (prospects) and how each deed is carried out, step by step (errand).
#include "game/stage.h"

using namespace mind;
using namespace will;
using phys::Body;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }
static const vec3 SPINE{0, 45, 0};

// ------------------------------------------------------------------------------------------------ small questions
float Stage::bond(const Actor& a, int id) const {
    const Relation* r = a.e.mind.knows(id);
    return r ? r->bond : 0;
}
Actor* Stage::dearest(const Actor& a, float least) {
    Actor* best = nullptr;
    for (const Relation& r : a.e.mind.relations)
        if (r.bond > least)
            if (Actor* o = find(r.id); o && !o->e.dead && !o->hidden) best = o, least = r.bond;
    return best;
}
int Stage::following(const Actor& l) const {
    int n = 0;
    for (auto& o : actors) n += o.get() != &l && !o->e.dead && o->gang == l.e.id && l.e.id >= 0;
    return n;
}
// Lies before its open eyes, not behind its back, nor behind a wall or a floor.
bool Stage::seen(const Actor& by, vec3 p) const {
    if (by.e.dead || by.hidden || by.held || by.e.mind.phys[AWAKE] < 0.35f || by.will.nap > 0 || !by.e.sees()) return false;
    const vec3 h = restToWorld(by, {0, 56, 8}), d = p - h;
    const float l = length(d);
    if (l > 0.34f) return false;
    if (l < 0.03f) return true;
    return dot(d * (1 / l), body::dirWorld(by.g, {0, 0, 1})) > -0.15f && clearView(h, p);
}
Actor* Stage::victimOf(const Actor& a) {
    if (!a.will.busy || a.will.now.who < 0 || a.e.dead) return nullptr;
    switch (a.will.now.deed) {
        case D_FIGHT: case D_BULLY: case D_STAB: case D_SKIN: case D_GOUGE: case D_HUMILIATE: case D_STRIPROB: case D_SHOOT: case D_ROB: case D_GRAPPLE: break;
        default: return nullptr;
    }
    Actor* v = find(a.will.now.who);
    return v && !v->e.dead ? v : nullptr;
}
// Friendship grows on both sides, faster in the one who has more heart.
void Stage::closer(Actor& a, Actor& o, float by) {
    auto one = [&](Actor& x, Actor& y) {
        Mind& m = x.e.mind;
        Relation& r = m.relation(y.e.id);
        const float k = by * (0.45f + 0.5f * m.trait[EMPATHY] + 0.45f * m.trait[LOYAL] + 0.25f * m.trait[SOCIAL] - 0.35f * m.trait[SELFISH]) * (r.like < -0.2f ? 0.3f : 1.f);
        r.bond = sat(r.bond + std::max(k, 0.1f * by) * (1 - 0.5f * r.bond)), r.like = clampf(r.like + 0.8f * k, -1, 1), r.known = sat(r.known + 0.5f * by), r.fear *= 1 - by;
    };
    one(a, o), one(o, a);
    a.e.mind.relation(o.e.id).trust.gain(110 * by), o.e.mind.relation(a.e.id).trust.gain(110 * by);
    if (bond(a, o.e.id) > 0.8f && bond(o, a.e.id) > 0.8f && a.mate != o.e.id) {                 // from now on wherever the one goes, the other goes
        Actor* before = a.mate >= 0 ? find(a.mate) : nullptr;
        if (!before || before->e.dead || bond(a, a.mate) < bond(a, o.e.id)) a.mate = o.e.id, o.mate = a.e.id, tide(a, says::Tide::InLove, a.e.id, foot(a), 0.8f), tide(o, says::Tide::InLove, o.e.id, foot(o), 0.8f);
    }
}
void Stage::queue(Actor& a, Deed d, int who, int thg, bool first, vec3 at, float reach) {
    // asked for the same thing over and over: that does not work, and it had better do something else
    if (Actor::Spin& z = a.spin; z.deed == uint8_t(d) && z.who == who && lived_ - z.t < 0.6f && len2(at - z.at) < sq(0.015f)) { z.t = float(lived_); if (++z.n > 3) { spins_++; return; } }
    else z = {uint8_t(d), who, float(lived_), 0, at};
    if (first && who < 0 && (d == D_WANDER || d == D_STROLL)) d = D_GO;      // it has a reason to go there: that is no walk
    if (d == D_GO && len2(at) > 0 && std::hypot(at.x - foot(a).x, at.z - foot(a).z) < reach + 0.004f) return;      // and it is there already
    if (d == D_FIGHT && who >= 0) if (const Actor* k = find(who); k && !strikes(a, *k)) d = lived_ - a.argued < 25 ? D_GLARE : D_QUARREL, reach = 0.055f, thg = -1;
    if (a.oath.left > 0 && holds(a, d, who)) return;              // it has given its word
    if (!consent(a, d, who)) return;
    Offer o;
    o.deed = d, o.who = who, o.thing = thg, o.at = len2(at) > 0 ? at : foot(a), o.reach = reach, o.value = 0.7f, o.meant = true;
    weigh(a, o);
    first ? a.will.first(o) : a.will.then(o);
}

// Somewhere it could go: on its own floor, not in anybody's way, now and then to another storey.
// The same place, but where it can stand: on the floor it is on, inside its walls.
vec3 Stage::within(const Actor& a, vec3 p) const {
    const vec3 f = foot(a);
    const int my = storeyOf(f);
    if (site == HOME && my >= 0) { const TankPlan& tp = planAt(f); p = {clampf(p.x, tp.x0 - tp.w / 2 + 0.028f, tp.x0 + tp.w / 2 - 0.028f), f.y, clampf(p.z, -tp.d / 2 + 0.050f, tp.d / 2 - 0.020f)}; if (const int r = tp.room(p); r && cage.owner[r - 1] != a.e.id) p.x = f.x; return p; }
    if (site == HOME && !onTable(f)) p = onFloor(p, f);
    else if (site == HOME) p.x = clampf(p.x, -0.42f, 0.42f), p.z = clampf(p.z, -0.18f, 0.36f);
    else if (penned(f)) p = inPen(p);
    else p = vmin(vmax(p, lo + vec3{0.04f, 0, 0.04f}), hi - vec3{0.04f, 0, 0.04f});
    p.y = f.y;
    return p;
}
vec3 Stage::spot(const Actor& a, float near, float far) {
    const vec3 f = foot(a);
    const Mind& m = a.e.mind;
    vec3 best = f;
    float top = -1e9f;
    const int my = storeyOf(f);
    const float dread = std::max(m.emo[FEAR], m.emo[PANIC]);
    for (int i = 0; i < 14; i++) {
        vec3 p = f;
        if (site == HOME && my >= 0) {
            const TankPlan& tp = planAt(f);
            const int k = a.e.hands() && a.e.mind.why.due(0.22f) ? a.e.mind.why.turn(tp.floors) : my;
            p = {tp.x0 + a.e.mind.why.range(-tp.w / 2 + 0.028f, tp.w / 2 - 0.028f), tp.level(k), a.e.mind.why.range(-tp.d / 2 + 0.050f, tp.d / 2 - 0.020f)};
            if (int r = tp.room(p); r && cage.owner[r - 1] != a.e.id) continue;
        } else {
            const vec3 d = a.e.mind.why.dir();
            p = f + normalize(vec3{d.x, 0, d.z} + vec3{1e-4f, 0, 0}) * a.e.mind.why.range(near, far);
            if (site == HOME && !onTable(f)) p = onFloor(p, f);
            else if (site == HOME) p.x = clampf(p.x, -0.42f, 0.42f), p.z = clampf(p.z, -0.18f, 0.36f);
            else if (penned(f)) p = inPen(p);
            else p = vmin(vmax(p, lo + vec3{0.04f, 0, 0.04f}), hi - vec3{0.04f, 0, 0.04f});
            p.y = f.y;
        }
        const float d = way(f, p);
        if (d > 2 || flat(p - f) < 0.5f * near) continue;
        // a place has something for it: company, distance, a wall at its back, a view, or simply that it has not been there
        float s = a.e.mind.why.range(0, 1) * 0.08f + 0.5f * std::min(d, far);
        for (const Actor::Been& k : a.been) if (k.at > 0 && flat(k.p - p) < 0.07f && std::fabs(k.p.y - p.y) < 0.03f) s -= 0.45f * std::exp(-float(lived_ - k.at) / 60);
        if (site == HOME && my >= 0) {
            const TankPlan& tp = planAt(f);
            const float edge = std::min(std::min(p.x - tp.x0 + tp.w / 2, tp.x0 + tp.w / 2 - p.x), std::min(p.z + tp.d / 2, tp.d / 2 - p.z));
            s += (0.35f * dread + 0.2f * m.need[N_PRIVACY]) * (1 - sat(edge / 0.08f)) + 0.15f * m.trait[CURIOUS] * sat(p.z / (0.5f * tp.d)) + 0.12f * m.trait[DOMINANT] * float(storeyOf(p) > my);
        }
        if (const int w = placeName(p, a.e.id); w > 0 && w < 32) s += 0.35f * m.annals.home[size_t(site)][size_t(w)] - 0.8f * m.annals.dread[size_t(site)][size_t(w)];         // what has happened to it there
        for (auto& o : actors) {
            if (o.get() == &a || o->hidden) continue;
            const float g = flat(foot(*o) - p);
            if (std::fabs(foot(*o).y - p.y) < 0.03f && g < 0.05f) s -= 0.6f;
            if (o->e.id != a.e.id && owns(*o, p) && !welcome(a, *o)) s -= sworn(a, o->e.id, Pact::Peace) ? 1.5f : 0.5f - 0.4f * a.e.mind.trait[DOMINANT];
            if (o->e.dead && g < 0.12f) s -= 0.5f;
            else if (g < 0.12f) { const Relation* r = m.knows(o->e.id); s += (1 - g / 0.12f) * (r ? 0.4f * r->bond + 0.25f * r->like - 0.9f * r->fear : 0.1f * (m.trait[SOCIAL] - 0.5f)); }
        }
        Pitfall pit[12];
        for (int k = 0, n = pitfalls(p, pit); k < n; k++) if (flat(pit[k].at - p) < pit[k].r + 0.022f) s -= 1;
        if (s > top) top = s, best = p;
    }
    return best;
}
// What there is to be looked into in a place like this.
vec3 Stage::curio(const Actor& a, int& what) {
    struct Sight { vec3 at; int what; };
    std::vector<Sight> l;
    const vec3 f = foot(a);
    const int my = storeyOf(f);
    if (site == HOME && my >= 0) {
        const TankPlan& tp = planAt(f);
        const float y = tp.level(my), x = tp.w / 2 - 0.022f, z = tp.d / 2 - 0.014f;
        for (float sx : {-1.f, 1.f}) l.push_back({{tp.x0 + sx * x, y, z}, 1}), l.push_back({{tp.x0 + sx * x, y, -tp.d / 2 + 0.05f}, 1});
        l.push_back({{tp.x0 + a.e.mind.why.range(-0.5f, 0.5f) * tp.w, y, z}, 2});                    // the front: what is out there?
        l.push_back({{tp.x0, y, z}, 3});                                                    // where the door is
        for (const Ladder& k : tp.ladders) if (k.from == my) l.push_back({{k.x, y, -tp.d / 2 + 0.034f}, 4});
        if (feederAt(f).there && my == 0) l.push_back({feederAt(f).at + vec3{-0.008f, 0, 0.018f}, 5});
    } else if (site == HOME) {
        for (vec3 p : {vec3{0.215f, f.y, 0.19f}, vec3{0.30f, f.y, 0.21f}, vec3{0.02f, f.y, 0.27f}, vec3{-0.36f, f.y, 0.09f}, vec3{0.10f, f.y, 0.13f}, vec3{-0.12f, f.y, 0.13f}}) l.push_back({p, 6});
    } else if (site == PIT) {
        l.push_back({{0.05f, f.y, -0.20f}, 7});                                             // the drain
        l.push_back({{0.44f, f.y, -0.24f}, 8}), l.push_back({{-0.37f, f.y, -0.20f}, 9});    // the lift; the machine, from a safe distance
        for (float x : {-0.70f, -0.2f, 0.25f, 0.72f}) l.push_back({{x, f.y, -0.575f}, 1});
        l.push_back({{1.545f, f.y, 0.05f}, 1}), l.push_back({{-1.545f, f.y, 0.02f}, 1}), l.push_back({{-0.3f, f.y, 0.86f}, 1}), l.push_back({{0.3f, f.y, 0.86f}, 1});
        for (vec3 p : {vec3{-1.33f, f.y, -0.30f}, vec3{-0.93f, f.y, -0.40f}, vec3{-1.33f, f.y, 0.34f}, vec3{1.16f, f.y, -0.38f}, vec3{-0.87f, f.y, 0.50f}, vec3{0.66f, f.y, 0.55f}, vec3{0.95f, f.y, 0.12f}}) l.push_back({p, 6});      // cartons, the boards, the bricks
        for (const Bit& b : bits) if (b.body >= 0) l.push_back({phys.bodies[size_t(b.body)].p, 10});
    } else {
        for (vec3 p : {vec3{-0.30f, f.y, 0.10f}, vec3{0.17f, f.y, 0.02f}, vec3{0.40f, f.y, 0.06f}, vec3{-0.12f, f.y, 0.15f}, vec3{0.05f, f.y, 0.17f}}) l.push_back({p, 11});
    }
    for (const Thing& t : things) if (t.body >= 0 && t.holder < 0 && !t.held) l.push_back({phys.bodies[size_t(t.body)].p, 12});
    for (const Loose& s : loose) if (s.body >= 0 && s.keeper < 0 && !s.held) l.push_back({phys.bodies[size_t(s.body)].p, 13});
    float top = 0;
    vec3 best;
    what = 0;
    for (const Sight& k : l) {
        const float d = way(f, k.at);
        if (d > 1.2f) continue;
        const float s = a.e.mind.why.range(0, 1) + (d > 0.05f ? 0.2f : -0.4f);
        if (s > top) top = s, best = k.at, what = k.what;
    }
    return best;
}

// ------------------------------------------------------------------------------------------------ what is possible
void Stage::prospects(Actor& a, std::vector<Offer>& out) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 f = foot(a), s = shoulder(a);
    const int hands = e.hands(), my = storeyOf(f);
    const bool walks = corners(a) > 0, line = rooted(a), inside = site != HOME || my >= 0;
    const float hd = hand_.there ? length(hand_.p - s) : 10;
    auto offer = [&](Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0) { return propose(a, out, d, at, reach, value, who, thg, odds, risk); };

    // ---- by itself
    if (!line && (walks || hands)) {
        offer(D_STROLL, spot(a, 0.05f, 0.22f), 0.022f, 0.6f * a.waitUp + (a.lastFoe >= 0 ? 0.25f : 0.f));
        int what = 0;
        const vec3 c = curio(a, what);
        if (what) offer(D_EXPLORE, c, 0.036f, 0.4f * a.waitUp + (what >= 12 ? 0.3f : 0.f), -1, 300 + what);
        if (a.turf.on && way(f, a.turf.at) < 1) {
            bool stranger = false;
            for (auto& o : actors) stranger |= o.get() != &a && !o->e.dead && !o->held && owns(a, foot(*o), 0.06f) && !welcome(*o, a);
            offer(D_PATROL, a.turf.at, 0.05f, stranger ? 1.f : 0.15f);
            if (worth(a.purse, 3) > 0.25f || (a.relic && !a.loss.stage)) offer(D_STASH, a.turf.at, 0.035f, sat(0.35f * worth(a.purse, 3)));
        } else if (inside && !a.turf.on && !a.lying && hands) {
            bool free = true;
            for (auto& o : actors) free &= o.get() == &a || !owns(*o, f, 0.085f);
            Pitfall pit[12];
            for (int k = 0, n = pitfalls(f, pit); k < n; k++) free &= flat(pit[k].at - f) > pit[k].r + 0.04f;
            if (free) offer(D_STAKE, f, 1, 0.3f);
        }
    }
    // what it loves: its toy, its place, its cloth
    if (!a.dear.gone) {
        if (const Thing* t = a.dear.toy >= 0 ? thing(a.dear.toy) : nullptr; t && hands && !t->held && t->holder < 0 && t->body >= 0) offer(D_CHERISH, phys.bodies[size_t(t->body)].p, 0.034f, 0.3f + 0.7f * a.dear.ofToy, -1, t->id);
        if (const float x = a.dear.ofPlace[size_t(site)]; !line && x > 0.2f && flat(a.dear.place[size_t(site)] - f) > 0.03f) offer(D_CHERISH, a.dear.place[size_t(site)], 0.024f, 0.25f + 0.6f * x);
    }
    if (hands && !e.naked() && e.sleeve.pattern == a.dear.cloth && a.dear.ofCloth > 0.4f) offer(D_CHERISH, f, 1, 0.45f * a.dear.ofCloth);
    if (m.emo[SWAGGER] > 0.25f || m.high > 0.2f) offer(D_STRUT, f, 1, 0.4f);
    if (m.phys[BREATH] * m.phys[FATIGUE] > 0.12f || a.foeT > 0) offer(D_PANT, f, 1, sat(a.foeT * 0.2f + m.phys[FATIGUE]));
    // ---- its own wounds
    const float open = e.exposed(), bl = e.bleeding();
    if (hands) {
        if (open > 0.05f || m.painTotal() > 0.3f) offer(D_CHECKUP, f, 1, sat(0.6f * open + 0.5f * m.painTotal()));
        if (open > 0.05f) {
            offer(D_LICKWOUND, f, 1, sat(1.1f * open + bl));
            if (!e.naked() && 41 - e.sleeve.lost > 24 && e.openWounds() > 0) offer(D_DRESS, f, 1, sat(1.2f * open + 1.4f * bl));
            if (a.rag >= 0) offer(D_DRESS, f, 1, sat(1.6f * open + 1.6f * bl));
            if (a.putty > 0) offer(D_PUTTY, f, 1, sat(0.5f + 1.5f * open + bl));
        }
    }
    if (m.emo[SADNESS] + m.emo[GRIEF] + 0.6f * m.emo[DISTRESS] > 0.7f && !m.torment) offer(D_SOB, f, 1, sat(m.emo[GRIEF] + 0.5f * m.emo[SADNESS]));
    if (a.vow != -1 && a.loss.stage == Loss::Pain && a.loss.path == Loss::Open) offer(D_VOW, f, 1, 0.5f, -1, a.vow);
    // ---- inventions
    if (hands == 2 && !line) {
        Thing* held = a.item >= 0 ? thing(a.item) : nullptr;
        const bool gun = held && held->kind == Thing::Gun;
        const float wit = m.trait[CLEVER] * sat(e.months / 6 + 0.02f * float(e.hits) + 0.25f * float((a.lore & (L_DRESS | L_ORDER | L_LATCH)) != 0) + 0.3f * float(a.lore & L_GUN ? 1 : 0));
        if (!(a.lore & L_GUN) && wit > 0.30f && m.arousal() < 0.35f) offer(D_INVENT, f, 1, sat(1.2f * wit));
        if ((a.lore & L_GUN) && a.leads > 0 && a.ammo < 30 && m.arousal() < 0.5f) offer(D_CRAFT, f, 1, 1);
        if ((a.lore & L_GUN) && a.leads == 0 && a.ammo == 0 && a.wants == 0 && (gun || !held)) offer(D_ASKLEAD, f, 1, hand_.there ? 1.f : 0.45f);
        (void)gun;
    }
    // ---- the inspector
    if (!line && m.trust > 0.30f && hand_.there && hand_.tool == 0 && hd < 0.26f && hd > 0.03f) offer(D_SEEKHAND, {hand_.p.x, f.y, hand_.p.z}, 0.030f, sat(m.trust));
    if (hands && hand_.there && hand_.tool != 2 && hd < 0.42f && m.belief[B_HAND_CRUEL] > 0.35f && m.trust < 0.2f)
        for (auto& o : actors)
            if (o.get() != &a && !o->e.dead && !o->held && (bond(a, o->e.id) > 0.2f || m.social > 0.4f) && length(hand_.p - shoulder(*o)) < 0.2f && !seen(*o, hand_.p) && length(shoulder(*o) - s) < 0.35f) { offer(D_WARN, f, 1, 0.8f, o->e.id); break; }
    // ---- the carton: what it was made for
    if (boxR > 0 && !m.contrary && a.place != AT_BOX) {
        const float d = flat(boxAt - f);
        if (hands && d < 0.75f) offer(D_APPEAL, f, 1, sat(1.2f - d) * (a.passed ? 1.f : 0.6f));
        if (walks && (a.place == AT_LOOSE || a.place == AT_TRAY || a.place == AT_TABLE)) {
            Offer o;                                                 // that is one way off the line nobody has to be frightened into
            o.deed = D_BOARD, o.at = boxFront, o.reach = 0.026f, o.value = sat(1.1f - d), o.odds = 0.15f + 0.8f * m.trait[AGILE], o.risk = 0.3f, o.far = a.place == AT_LOOSE ? d : 0.5f * d;
            out.push_back(o);
        }
    }

    // ---- the others
    Actor* sore = a.lastFoe >= 0 ? find(a.lastFoe) : nullptr;
    int mates = 0;
    for (auto& o : actors) mates += o.get() != &a && !o->e.dead && !o->held && o->gang >= 0 && o->gang == a.gang && length(foot(*o) - f) < 0.45f;
    for (auto& up : actors) {
        Actor& o = *up;
        if (&o == &a || o.hidden || o.held) continue;
        const vec3 p = foot(o), c = boxOf(o).c;
        const float d = way(s, vec3{c.x, p.y, c.z});
        const Relation* r = m.knows(o.e.id);
        const float like = r ? r->like : 0, love = r ? r->bond : 0;
        const Glimpse* const g = a.regards(o.e.id);                    // as it has seen or heard of that one
        if (!g || (lived_ - g->at > 90 && love < 0.12f)) { if (!o.e.dead || a.loss.who != o.e.id) continue; }
        if (o.e.dead) {
            const bool mine = a.loss.who == o.e.id;
            if (mine && !line && d < 1.5f) {
                if (a.loss.stage == Loss::Denial) offer(D_CHECK, c, 0.040f, sat(0.6f + love), o.e.id);
                else if (a.loss.stage == Loss::Pain) {
                    offer(D_MOURN, c, 0.045f, 1, o.e.id);
                    if (hands && a.keepsWith(o.e.id) && a.keep.how == life::Keep::Lives) offer(D_KEEP, c, 0.042f, sat(0.4f + 0.6f * m.emo[GRIEF]), o.e.id);
                    else if (hands && a.loss.path == Loss::Hauls && o.e.deadDays < 3) offer(D_HAUL, c, 0.040f, 1, o.e.id);
                }
            } else if (hands && d < 0.4f && !line && (worth(o.purse, 3) > 0.1f || o.item >= 0 || o.putty > 0 || o.ammo > 0)) offer(D_LOOT, c, 0.040f, sat(0.4f + 0.3f * worth(o.purse, 3) + (o.item >= 0 ? 0.4f : 0.f)), o.e.id);
            continue;
        }
        const bool near = d < (line ? 0.075f : 0.34f) && length(c - s) < 0.36f && lived_ - g->at < 6;
        const float need = sat(o.e.bleeding() * 1.4f + 0.6f * o.e.exposed());
        // a friend in need is worth any way
        if (hands && !line && d < 1.6f && love > 0.12f && (g->still || g->wound > 0.5f)) offer(D_ATTEND, c, 0.040f, sat(love + (g->still ? 0.35f : 0.f)), o.e.id);
        if (!line && d < 1.6f && love > 0.12f && o.tied()) offer(D_FREE, c, 0.045f, sat(0.4f + love), o.e.id, -1, sat(might(a) - 0.4f));
        if (!line && d < 1.0f && love > 0.25f && g->sad > 0.55f && a.loss.stage != Loss::Pain) offer(D_CONSOLE, c, 0.040f, g->sad, o.e.id);
        if (o.tied() && line && hands && love > 0.45f) offer(D_FREE, f, 1, love, o.e.id, -1, sat(might(a) - 0.4f));
        // somebody else's store
        if (!line && hands && o.turf.on && flat(o.turf.at - s) < 0.5f)
            for (const Crumbs& k : crumbs) if (k.owner == o.e.id && k.ml > 0.08f && way(s, k.p) < 0.5f) { offer(D_BURGLE, k.p, 0.038f, sat(0.5f + 0.4f * k.ml) * (seen(o, k.p) ? 0.35f : 1.f), o.e.id, -1, seen(o, k.p) ? 0.35f : 0.85f, 0.4f); break; }
        if (!near) continue;
        const float odds = chance(a, o);
        const bool calm = !o.will.busy || stanceOf(o.will.now.deed) == Stance::Count || stanceOf(o.will.now.deed) == Stance::Calm || stanceOf(o.will.now.deed) == Stance::Joyful || stanceOf(o.will.now.deed) == Stance::Proud || stanceOf(o.will.now.deed) == Stance::Warm || stanceOf(o.will.now.deed) == Stance::Sad;
        const bool helpless = o.lying && (o.e.hands() == 0 || g->still || g->weak > 0.5f || g->hurt > 0.6f || odds > 0.86f);
        Actor* his = victimOf(o);
        const bool after = his == &a;
        // ---- kindness
        if (hands && need > 0.10f && !(o.will.busy && o.will.now.deed == D_FLEE)) {
            offer(D_LICKWOUND, line ? f : c, line ? 1 : 0.036f, need, o.e.id);
            if ((!e.naked() && 41 - e.sleeve.lost > 24) || a.rag >= 0) if (o.e.openWounds() > 0) offer(D_DRESS, line ? f : c, line ? 1 : 0.038f, need, o.e.id);
            if (a.putty > 0) offer(D_PUTTY, c, 0.038f, need, o.e.id);
        }
        if (hands && !line && calm && !g->still && (like > 0.22f || love > 0.1f)) {
            offer(D_HUG, c, 0.034f, sat(love + 0.6f * g->sad), o.e.id);
            if (love > 0.10f && walks && corners(o) > 0 && !o.lying && o.loss.stage != Loss::Pain && !calledUp(a) && !(a.refusedBy == o.e.id && a.refusedT > 0)) offer(D_ADVENTURE, c, 0.06f, sat(0.3f + love), o.e.id);
        }
        if (hands && !line && (g->doing == Glimpse::Mourns || g->sad > 0.75f)) offer(D_CONSOLE, c, 0.040f, sat(g->sad + 0.2f), o.e.id);
        if (sore == &o && a.guilt > 0.15f && !after) offer(D_SORRY, line ? f : c, line ? 1 : 0.07f, a.guilt, o.e.id);
        if (hands && !line && (a.lore & ~o.lore) && love > 0.35f && calm && std::max({g->hurt, g->afraid, g->angry}) < 0.4f) offer(D_TEACH, c, 0.055f, sat(love), o.e.id);
        // ---- words about somebody
        if (sore && sore != &o && a.foeT < 60 && like > 0.05f && calm && a.speaking <= 0 && o.speaking <= 0 && seen(o, s)) offer(D_TELLON, line ? f : c, line ? 1 : 0.08f, sat(0.4f + 0.4f * m.painTotal()), o.e.id, sore->e.id);
        // ---- a fight that is not its own
        if (his && !after && his != &a) {
            const float bad = o.will.now.deed == D_GOUGE || o.will.now.deed == D_STAB || o.will.now.deed == D_GRAPPLE ? 1.f : 0.6f;
            if (hands && !line) offer(D_MEDIATE, (p + foot(*his)) * 0.5f, 0.030f, bad, o.e.id, -1, sat(0.4f + 0.4f * m.trait[CLEVER]), 0.35f);
            if (!line || d < 0.3f) offer(D_WATCH, line ? f : p + normalize(vec3{s.x - p.x, 0, s.z - p.z} + vec3{1e-4f, 0, 0}) * 0.095f, line ? 1 : 0.03f, bad, o.e.id);
            if (hands && !line && bond(a, his->e.id) > 0.25f) offer(D_FIGHT, c, 0.034f, sat(0.6f + bond(a, his->e.id)), o.e.id, -1, odds, 0.3f);       // hands off my friend
        }
        if (after || (like < -0.25f && !line)) {
            if (hands) offer(D_NEGOTIATE, line ? f : c, line ? 1 : 0.075f, after ? 0.9f : 0.35f, o.e.id, -1, sat(0.3f + 0.5f * m.trait[CLEVER]));
            if (after && !line) offer(D_RETREAT, refuge(a, c), 0.03f, sat(1.2f - odds + 0.4f * m.painTotal()), o.e.id);
        }
        // ---- wickedness
        if (hands && !line && o.dying <= 0) {
            const bool bare = e.naked(), worn = e.sleeve.lost > 11 || e.sleeve.torn > 0.6f;
            if (!o.e.naked() && (bare || worn || (bl > 0.12f && a.rag < 0))) offer(D_STRIPROB, c, 0.034f, bare ? 1.f : worn ? 0.6f : 0.5f, o.e.id, -1, odds, 0.35f);
            if (!o.e.naked() && (m.trait[CRUEL] > 0.45f || like < -0.6f) && (helpless || odds > 0.6f)) offer(D_HUMILIATE, c, 0.034f, helpless ? 0.8f : 0.4f, o.e.id, -1, odds, 0.25f);
            if (helpless && o.e.sees() > 0 && m.trait[CRUEL] > 0.55f) offer(D_GOUGE, c, 0.034f, 0.4f + 0.5f * float(sore == &o), o.e.id, -1, odds, 0.2f);
            if ((helpless || g->still) && (worth(o.purse, 3) > 0.15f || o.item >= 0 || o.putty > 0 || o.ammo > 0)) offer(D_LOOT, c, 0.038f, sat(0.4f + 0.3f * worth(o.purse, 3) + (o.item >= 0 ? 0.5f : 0.f)), o.e.id, -1, 1, 0.25f);     // somebody who still lives: he may notice
        }
        if (g->sure > 0.25f) approaches(a, o, *g, out);
        if (Thing* t = a.item >= 0 ? thing(a.item) : nullptr; t && t->kind == Thing::Gun && t->rounds + a.ammo > 0 && !line && (after || like < -0.3f || (m.trait[CRUEL] > 0.7f && m.emo[BOREDOM] > 0.4f)))
            offer(D_SHOOT, f, 1, after ? 0.9f : 0.3f, o.e.id, a.item, 0.8f, 0.1f);
        // ---- somebody has to say what is to be done
        if (!line && mates >= 1 && a.gang == e.id && (his || o.pinned || need > 0.3f)) offer(D_COMMAND, f, 1, sat(0.4f + 0.2f * float(mates)), o.e.id, his && his->gang == a.gang ? 1 : o.pinned ? 2 : need > 0.3f && o.gang == a.gang ? 3 : 4);
    }
    if (!line && mates >= 1 && a.gang == e.id && hd < 0.35f && m.belief[B_HAND_CRUEL] > 0.4f) offer(D_COMMAND, f, 1, 0.8f, -1, 5);
    if (!line) sweets(a, out);
}

// ------------------------------------------------------------------------------------------------- first aid
// Tears a strip off its own sleeve and ties it round the wound. True when that is done.
bool Stage::aid(Actor& a, Actor& o, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 s = shoulder(a);
    const vec3 r = sorest(o), q = restToWorld(o, r);
    if (w.step <= 1) {                                            // the cloth first
        if (a.rag >= 0) { w.step = 2, w.t = 0; return false; }
        if (e.naked() || 41 - e.sleeve.lost < 22) return true;
        if (w.step == 0) {
            w.step = 1, w.t = 0, a.span = clampf(a.e.mind.why.range(1.3f, 2.4f) / clampf(might(a), 0.35f, 1.3f), 1.0f, 4.5f);
            talk(a, Topic::TearCloth, 0.45f, fx);
        }
        const float edge = 41 - e.sleeve.lost;
        act(a, Act::Rip, restToWorld(a, {0, edge, 11}), 1.35f, 0.25f);
        a.order.lean = {0.16f + 0.05f * std::sin(w.t * 12), 0, 0.10f * std::sin(w.t * 11)};
        a.regard = restToWorld(a, {0, edge - 6, 12}), a.regardT = 0.3f;
        a.tug = std::max(a.tug, 0.25f);
        e.sleeve.crumple = sat(e.sleeve.crumple + 0.25f * dt);
        if (a.e.mind.why.builds(dt * 2.4f)) fx.play(Snd::Rub, s, 0.10f, rng.range(1.5f, 2.0f));
        if (w.t < a.span) return false;
        if (a.e.mind.why.due(0.16f * (1.2f - might(a)))) { w.t = 0.4f * a.span; if (a.e.mind.why.due(0.5f)) cry(a, Voice::Effort, 0.4f, fx); return false; }     // it will not give yet
        e.sleeve.lost += a.e.mind.why.range(4.5f, 6.5f), e.sleeve.torn = sat(e.sleeve.torn + 0.05f), a.rag = e.sleeve.pattern, a.ragOf = -1;
        fx.play(Snd::Rip, s, 0.55f, rng.range(1.25f, 1.5f)), a.lore |= L_DRESS;
        w.step = 2, w.t = 0;
        return false;
    }
    if (w.step == 2) {                                            // round and round, then a knot
        if (length(q - s) > 0.085f && &o != &a) { w.step = 0; return true; }
        if (w.t < dt * 1.5f) talk(a, &o == &a ? Topic::BandageOwn : Topic::Bandage, 0.40f, fx, &o == &a ? -1 : o.e.id);
        act(a, Act::Wrap, q, 1.35f, 0.25f), a.regard = q, a.regardT = 0.3f;
        a.order.lean = {0.12f + 0.04f * std::sin(w.t * 6.4f), 0.05f * std::sin(w.t * 3.2f), 0};
        const float k = std::exp(-0.25f * dt);
        for (Wound& x : o.e.wound) x.bleed *= k;
        for (Nick& x : o.e.nick) x.bleed *= k;
        for (Gash& x : o.e.gash) x.bleed *= k;
        for (Limb& l : e.arm) if (l.usable() && o.e.bleeding() > 0.1f) l.blood = sat(l.blood + 0.06f * dt);
        if (a.e.mind.why.builds(dt * 2)) fx.play(Snd::Cloth, q, 0.10f, rng.range(1.4f, 1.8f));
        if (w.t < 2.2f) return false;
        o.e.bind(r, a.rag, a.e.mind.why.range(5.5f, 8)), a.rag = -1;
        fx.play(Snd::SleeveSlide, q, 0.25f, 1.5f);
        if (&o == &a) feel(a, S_DRESSED_WOUND, 0.6f, e.id, s);
        else {
            feel(o, S_DRESSED_WOUND, 1, e.id, s), m.add(JOY, 0.06f);
            if (o.speaking <= 0 && a.e.mind.why.due(0.75f)) talk(o, Topic::BandageBack, 0.35f, fx, e.id);
            o.regard = restToWorld(a, {0, 55, 8}), o.regardT = 2;
            closer(a, o, 0.10f);
        }
        w.step = 0, w.t = 0, a.span = 0;
        // as many strips as there are wounds
        return !(o.e.openWounds() > 0 && !e.naked() && 41 - e.sleeve.lost > 24 && o.e.bleeding() > 0.02f);
    }
    return true;
}

// Pressed out with both thumbs. It falls, rolls, and somebody steps on it.
void Stage::eyeOut(Actor& v, Actor& by, int side, Fx& fx) {
    if (!v.e.blind(side)) return;
    const float x = side ? -1.f : 1.f;
    const vec3 r{x * v.e.look.spacing, 55.4f + v.e.look.faceY, 8}, at = restToWorld(v, r + vec3{0, 0, 2.6f}), outw = body::dirWorld(v.g, {0.15f * x, 0.1f, 1});
    if (v.tile < 0) v.tile = tiles->take(v.e.id, fx);
    if (v.tile >= 0) for (int i = 0; i < 7; i++) fluids.ooze(v.e.id, v.tile, r + vec3{v.e.mind.why.range(-2.4f, 2.4f), v.e.mind.why.range(-4.5f, 2), 0}, {0, 0, 1}, v.e.mind.why.range(1, 2.2f), 5, {0.13f, 0, 0, 0}, v.e.mind.why.range(0, 6));
    fluids.spray(at, outw + vec3{0, 0.35f, 0}, 1.0f, 0.65f, 90, 0.0011f, 0, v.e.id);
    Thing& t = put(Thing::Eyeball, at, normalize(outw + vec3{0, 0.4f, 0}) * 0.45f + v.e.mind.why.dir() * 0.08f);
    t.blood = 1, t.seed = v.e.look.iris.x;
    for (Limb& l : by.e.arm) if (l.usable()) l.blood = sat(l.blood + 0.5f);
    v.e.inner = sat(v.e.inner + 0.15f), v.a.gore = std::max(v.a.gore, 0.8f);
    fx.play(Snd::Squish, at, 0.75f, 1.5f), fx.play(Snd::Rip, at, 0.35f, 1.8f), fx.haptic(0.7f, 2);
    feel(v, S_EYE_LOST, 1, by.e.id, at, P_EYES);
    cry(v, Voice::Scream, 1.1f, fx);
    v.order = {}, act(v, Act::CoverEye, at, 1.6f, 5), v.order.arm = side ? -1 : 1;
    tell(S_SEE_TORN, at, 0.55f, 1, v.e.id, v.e.id), tell(S_SEE_BLOOD, at, 0.5f, 0.9f, v.e.id, v.e.id);
    Relation& q = v.e.mind.relation(by.e.id);
    q.like = -1, q.fear = sat(q.fear + 0.5f);
}

// The gun they build themselves: one bullet at a time, thin as a pencil lead.
void Stage::shoot(Actor& a, Actor& o, Fx& fx) {
    Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    if (!t || t->rounds <= 0) return;
    t->rounds--;
    const vec3 from = body::palmCentre(a.arms[t->side]);
    vec3 r{a.e.mind.why.range(-10, 10), a.e.mind.why.range(14, 66), 8};
    const float shaky = 0.10f + 0.8f * a.e.mind.phys[TREMOR] + 0.3f * a.e.mind.stiff();
    const vec3 aim = restToWorld(o, r), dir = normalize(aim - from + a.e.mind.why.dir() * (0.05f * shaky * length(aim - from)));
    fx.play(Snd::Shot, from, 0.42f, rng.range(1.55f, 1.75f)), fx.haptic(0.3f, 1);
    knock(a, dir * -0.0012f, shoulder(a), 0);
    for (int i = 0; i < 7; i++) fluids.emit(from + dir * 0.004f, dir * a.e.mind.why.range(0.4f, 1.4f) + a.e.mind.why.dir() * 0.2f, 0.0004f, 3, a.e.id);
    // whoever stands in the way gets it
    Actor* hit = nullptr;
    float near = 0.5f;
    for (auto& k : actors) {
        if (k.get() == &a || k->hidden) continue;
        const float d = phys::rayBox(from, dir, boxOf(*k));
        if (d >= 0 && d < near) near = d, hit = k.get();
    }
    tell(S_BANG, from, 0.45f, 0.8f, a.e.id, a.e.id);
    if (!hit) return;
    const vec3 at = from + dir * near;
    vec3 q = vmin(vmax(worldToRest(*hit, at), hit->e.lo), hit->e.hi);
    const vec3 n = body::dirLocal(hit->g, -dir);
    if (!hit->e.naked() && q.y < 41 - hit->e.sleeve.lost) hit->e.sleeve.pierce(q, 0.9f);
    hit->e.pierce(q, n, 0.75f, -n, 11, 0.8f);
    if (hit->tile < 0) hit->tile = tiles->take(hit->e.id, fx);
    if (hit->tile >= 0) fluids.ooze(hit->e.id, hit->tile, q, n, 1.5f, 5, {0.12f, 0, 0, 0});
    fluids.spray(at, dir * -0.7f + vec3{0, 0.25f, 0}, 0.8f, 0.5f, 34, 0.0009f, 0, hit->e.id);
    hit->struckBy = a.e.id, hit->struckT = 4;
    feel(*hit, S_SHOT, 0.8f, a.e.id, from, q.y > 44 ? P_FACE : P_CHEST);
    Relation& rl = hit->e.mind.relation(a.e.id);
    rl.like = clampf(rl.like - 0.35f, -1, 1), rl.fear = sat(rl.fear + 0.25f);
    knock(*hit, dir * 0.0030f, at, 0.35f);
    fx.play(Snd::Squish, at, 0.4f, 1.7f);
}

// ------------------------------------------------------------------------------------------------- doing it
void Stage::errand(Actor& a, Actor* o, vec3 at, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a);
    const bool line = rooted(a);
    const float haste = 0.25f + 0.6f * m.arousal();
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return line || travel(a, to, reach, dt, fx, h); };
    auto lean = [&](float fwd, float side = 0, float twist = 0) { a.order.lean = {fwd, side, twist}; };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    auto face = [&](const Actor& x) { return restToWorld(x, {0, 55, 8}); };
    auto one = [&](std::initializer_list<Act> l) { return fitting(a, l); };
    const bool fresh = w.t < dt * 1.5f;                              // the first moment of this step

    switch (now.deed) {
        // ================================================================================ a life of its own
        case D_STROLL: {
            const int legs = 2 + int(2.5f * m.trait[VIGOUR] + 1.5f * a.waitUp);
            if ((w.step & 1) == 0) {
                if (w.step == 0 && fresh && a.e.mind.why.due(0.35f)) talk(a, Topic::Stroll, 0.22f, fx);
                if (e.hands() && a.order.left <= 0 && !a.lying && a.e.mind.why.builds(dt * 0.4f)) act(a, one({Act::HandsBehind, Act::Hang, Act::RubHands, Act::HandsBehind}), s, 0.55f, a.e.mind.why.pause(1.5f, 3));
                if (go(now.at, now.reach, 0.10f + 0.22f * m.trait[VIGOUR]) || w.t > 10) {
                    // stops, looks about, has a scratch
                    vec3 d = a.e.mind.why.dir();
                    look(s + vec3{d.x, 0.15f * d.y, d.z} * 0.25f, a.e.mind.why.range(0.7f, 1.6f));
                    if (e.hands()) act(a, one({Act::Scratch, Act::ChinRub, Act::HandsHips, Act::RubArm, Act::Dust, Act::HandsBehind, Act::Hang, Act::WipeBrow, Act::Stretch}), a.regard, 0.7f, a.e.mind.why.pause(0.9f, 2.0f));
                    if (m.quirk[Q_SNIFF] > 0.3f && a.e.mind.why.due(0.4f)) cry(a, Voice::Mutter, 0.12f, fx);
                    next(a.e.mind.why.pause(0.6f, 2.1f) * (1 + 0.5f * m.stiff()));
                }
            } else {
                if (w.t > 0.5f * a.span && a.regardT <= 0 && a.e.mind.why.builds(dt * 1.2f)) { vec3 d = a.e.mind.why.dir(); look(s + vec3{d.x, 0.2f * d.y, d.z} * 0.25f, 0.8f); }
                if (w.t < a.span) break;
                if (w.step >= 2 * legs - 1) { a.waitUp = 0, feel(a, S_PLAYED, 0.12f), end(0.4f); break; }
                now.at = spot(a, 0.05f, 0.22f), next();
            }
            break;
        }
        case D_EXPLORE: {
            const int what = now.thing - 300;
            if (w.step == 0) {
                if (!go(at, now.reach, 0.18f + 0.3f * m.trait[CURIOUS])) { look(at + vec3{0, 0.02f, 0}); break; }
                if (a.e.mind.why.due(0.55f)) talk(a, a.e.mind.why.due(0.6f) ? Topic::Explore : Topic::Look, 0.26f, fx);
                next(a.e.mind.why.pause(1.2f, 2.6f));
            } else if (w.step == 1) {                               // bends down to it, feels it with its fingers, knocks on it
                const bool high = what == 1 || what == 2 || what == 3 || what == 4;
                const vec3 p = high ? vec3{at.x, f.y + 0.030f + 0.012f * std::sin(w.t * 1.7f), at.z} : at + vec3{0.006f * std::sin(w.t * 2.3f), 0.004f, 0.006f * std::cos(w.t * 1.9f)};
                look(p);
                if (e.hands()) act(a, high ? Act::Pat : Act::Reach, p, 1.15f, 0.25f), lean(high ? 0.18f : 0.35f);
                a.peckT -= dt;
                if (a.peckT <= 0) {
                    a.peckT = a.e.mind.why.pause(0.35f, 0.9f);
                    if (e.hands()) fx.play(high && site == HOME ? Snd::GlassTap : high && site == PIT ? Snd::Knock : Snd::Tap, p, 0.10f + 0.10f * rng.f(), rng.range(1.2f, 1.7f));
                }
                if (w.t > a.span) {
                    // most of what one learns, one learns by poking at it
                    if (what == 3 && a.e.mind.why.due(0.18f + 0.5f * m.trait[CLEVER])) m.belief[B_ESCAPE] = sat(m.belief[B_ESCAPE] + 0.10f);
                    if (what == 7 && a.e.mind.why.due(0.10f + 0.4f * m.trait[CLEVER])) m.belief[B_ESCAPE] = sat(m.belief[B_ESCAPE] + 0.08f);
                    if (what == 4) a.lore |= L_LADDER;
                    if (what == 13 && e.naked() && e.hands())
                        for (size_t i = 0; i < loose.size(); i++)
                            if (Loose& l = loose[i]; l.body >= 0 && !l.held && l.keeper < 0 && length(phys.bodies[size_t(l.body)].p - s) < 0.07f) {          // an ownerless sleeve: at last
                                const Sleeve coat = l.s;
                                removeBody(l.body), loose.erase(loose.begin() + int(i));
                                dress(a, coat, fx);
                                break;
                            }
                    if (e.hands()) act(a, one({Act::ChinRub, Act::HandsHips, Act::Scratch}), s, 0.9f, 1.4f);
                    if (a.e.mind.why.due(0.35f)) talk(a, m.trait[CLEVER] > 0.6f ? Topic::Study : Topic::Mutter, 0.22f, fx);
                    next(1.2f);
                }
            } else if (w.t > a.span) a.waitUp *= 0.4f, feel(a, S_PLAYED, 0.35f), end(0.55f);
            break;
        }
        case D_PATROL: {                                            // round its own ground, chest out
            if (!a.turf.on) { end(0); break; }
            Actor* who = nullptr;
            for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->held && owns(a, foot(*k), 0.062f) && !welcome(*k, a)) who = k.get();
            if (who) {
                look(face(*who));
                if (!go(foot(*who), 0.055f, haste + 0.15f)) break;
                if (a.peckT > 0) { a.peckT -= dt; break; }
                talk(a, Topic::TurfWarn, 0.5f, fx, who->e.id);
                act(a, one({Act::Point, Act::HandsHips, Act::ShakeFist, Act::FingerWag}), face(*who), 1.15f, 1.6f);
                if (decent(a, who->e.id, false)) feel(*who, S_MOCKED, 0.35f, e.id, s);
                a.peckT = 2.4f;
                const float fear = sat(0.5f * (might(a) - might(*who)) + 0.5f + 0.3f * who->e.mind.trait[COWARD] - 0.3f * who->e.mind.trait[STUBBORN]);
                if (a.e.mind.why.due(fear)) { Offer q; q.deed = D_STROLL, q.at = spot(*who, 0.08f, 0.22f), q.reach = 0.03f; who->will.begin(q), who->will.was = foot(*who), who->think = 1.5f; m.relation(who->e.id).respect += 0.03f; }
                else if (a.e.mind.why.due(0.5f)) queue(a, D_SHOVE, who->e.id, -1, true), end(0.2f);
                break;
            }
            const float phi = float(w.step) * 1.6f + float(e.id);
            if (go((a.turf.two && w.step > 2 ? a.turf.other : a.turf.at) + vec3{std::cos(phi), 0, std::sin(phi)} * 0.042f, 0.020f, 0.16f)) { if (a.e.mind.why.due(0.3f)) act(a, Act::HandsHips, s, 0.8f, 1); next(); }
            // is it all still there?
            float left = 0;
            for (const Crumbs& k : crumbs) if (k.owner == e.id) left += k.ml * (k.black ? 1 : 3);
            if (a.turf.had > 0.15f && left < 0.55f * a.turf.had) {
                a.turf.had = left;
                talk(a, Topic::Stolen, 0.7f, fx), act(a, one({Act::ClawHead, Act::PoundGround, Act::ShakeFist}), a.turf.at, 1.3f, 2), m.add(ANGER, 0.45f), m.add(RAGE, 0.2f);
                // whom one cannot stand it must have been
                Actor* guess = nullptr;
                float worst = 0.15f;
                for (auto& k : actors) if (k.get() != &a && !k->e.dead && way(f, foot(*k)) < 0.8f) { const Relation* r = m.knows(k->e.id); if (const float q = k->e.mind.why.range(0, 1) * 0.5f + (r ? -0.7f * r->like - r->bond : 0.f); q > worst) worst = q, guess = k.get(); }
                if (guess) { Relation& r = m.relation(guess->e.id); r.like = clampf(r.like - 0.3f, -1, 1), a.lastFoe = guess->e.id, a.foeT = 40, a.tale = {S_BURGLED, guess->e.id, -0.8f, 0}, look(face(*guess), 2.5f); }
                end(-0.2f);
                break;
            }
            if (w.step > 4) feel(a, S_PLAYED, 0.1f), end(0.4f);
            break;
        }
        case D_STAKE:
            if (w.step == 0) { if (!go(now.at, now.reach, haste)) break; if (!saying(a, Move::Turf, says::Turf::Mark, 0.45f, fx)) talk(a, Topic::Turf, 0.42f, fx); next(2.6f); break; }
            if (w.step == 1) {                                      // paces it out and pats it down all round
                const float phi = w.t * 2.4f + float(e.id);
                const vec3 p = f + vec3{std::cos(phi), 0.05f, std::sin(phi)} * 0.028f;
                look(p), act(a, w.t < 1.7f ? Act::Pat : Act::HandsHips, p, 1.15f, 0.3f), lean(w.t < 1.7f ? 0.32f : -0.08f);
                if (a.e.mind.why.builds(dt * 2.5f)) fx.play(Snd::Tap, p, 0.12f, 1.3f);
                if (a.e.mind.why.builds(dt * 1.2f)) border(f, 0.35f);
                if (w.t > a.span) a.turf = {true, f, 0, false, {}, site}, border(f, 0.6f), marked_++, feel(a, S_ROOM_GOT, 0.35f), end(0.75f);
            }
            break;
        case D_STASH: {
            if (!a.turf.on) { end(0); break; }
            if (w.step == 0) { if (go(a.turf.at, now.reach, haste)) { look(s + a.e.mind.why.dir() * 0.2f, 0.7f), next(0.7f); } break; }           // is anybody watching?
            if (w.step == 1) { if (w.t > a.span) next(1.1f); break; }
            const vec3 p = a.turf.at + vec3{0.010f, 0.001f, 0.008f};
            look(p), act(a, Act::Scratch, p, 1.2f, 0.3f), lean(0.45f);
            if (w.t < a.span) break;
            auto put_ = [&](float ml, bool black) {
                if (ml < 0.02f) return;
                for (Crumbs& k : crumbs) if (k.owner == e.id && k.black == black && !k.food) { k.ml += ml; return; }
                crumbs.push_back({p + vec3{black ? 0.010f : -0.004f, 0, 0}, ml, black, 0, e.id});
            };
            put_(a.purse.x, false), put_(a.purse.y, true), a.purse = {};
            a.turf.had = 0;
            for (const Crumbs& k : crumbs) if (k.owner == e.id) a.turf.had += k.ml * (k.black ? 1 : 3);
            fx.play(Snd::Rub, p, 0.15f, 1.4f), talk(a, Topic::Stash, 0.25f, fx), end(0.7f);
            break;
        }
        case D_BURGLE: {
            Crumbs* pile = nullptr;
            for (Crumbs& k : crumbs) if (k.owner == now.who && k.ml > 0.03f && (!pile || flat(k.p - now.at) < flat(pile->p - now.at))) pile = &k;
            if (!pile) { end(-0.2f); break; }
            Actor* owner = o;
            if (w.step == 0) {                                      // on tiptoe, with a look over its shoulder
                a.gait.press = std::max(a.gait.press, 0.05f);
                if (a.regardT <= 0) look(owner ? face(*owner) : s + a.e.mind.why.dir() * 0.2f, a.e.mind.why.range(0.4f, 1.0f));
                if (go(pile->p, 0.038f, 0.10f)) next(0.8f);
                break;
            }
            act(a, Act::Reach, pile->p, 1.25f, 0.3f), lean(0.4f);
            if (w.t < a.span) break;
            const float ml = std::min(pile->ml, 0.9f);
            (pile->black ? a.purse.y : a.purse.x) += ml, pile->ml -= ml;
            fx.play(Snd::Rub, pile->p, 0.12f, 1.5f), feel(a, S_PAID, 0.6f, now.who);
            // caught in the act, or told on by somebody who saw it
            Actor* saw = owner && seen(*owner, s) ? owner : nullptr;
            if (!saw) for (auto& k : actors) if (k.get() != &a && k.get() != owner && seen(*k, s) && k->e.mind.knows(now.who) && k->e.mind.knows(now.who)->like > 0.1f) { saw = k.get(); break; }
            if (saw && owner) {
                Relation& r = owner->e.mind.relation(e.id);
                r.like = clampf(r.like - 0.5f, -1, 1), owner->turf.had = 0;
                feel(*owner, S_BURGLED, 1, e.id, s), owner->lastFoe = e.id, owner->foeT = 60, owner->tale = {S_BURGLED, e.id, -0.9f, 0};
                if (saw == owner) {
                    owner->speaking = 0, talk(*owner, Topic::CaughtThief, 0.75f, fx, e.id);
                    if (owner->e.hands()) queue(*owner, D_FIGHT, e.id, -1, true, f, 0.034f), owner->will.drop();
                    if (a.e.mind.why.due(0.6f)) answers_.push_back({1.4f, e.id, owner->e.id, Topic::ThiefBack, 0.45f});
                    queue(a, D_FLEE, owner->e.id, -1, true, refuge(a, foot(*owner)), 0.03f);
                }
                end(-0.3f);
            } else {
                a.gloat = 0.7f, talk(a, Topic::Thief, 0.20f, fx);
                if (a.turf.on) queue(a, D_STASH, -1, -1, true, a.turf.at, 0.035f);
                end(0.8f);
            }
            break;
        }
        case D_STRUT:
            if (w.step == 0) { talk(a, Topic::Boast, 0.45f, fx), act(a, one({Act::ChestThump, Act::HandsHips, Act::Beckon}), eye, 1.1f, 1.8f), lean(-0.16f), next(1.6f); break; }
            if (w.step == 1) { if (w.t > a.span) now.at = spot(a, 0.05f, 0.16f), next(); break; }
            if (w.step == 2) {
                if (a.order.left <= 0 && e.hands()) act(a, one({Act::HandsHips, Act::SwingArms, Act::HandsBehind}), s, 0.9f, 1.2f), lean(-0.12f, 0.08f * std::sin(w.t * 5));
                if (go(now.at, 0.022f, 0.22f) || w.t > 7) next(1.2f);
                break;
            }
            if (fresh && e.hands()) act(a, one({Act::Shrug, Act::Dance, Act::MoneyRub, Act::Dust}), s, 1.0f, 1.2f);
            if (w.t > a.span) end(0.4f);
            break;
        case D_PANT:                                                // it has to get its breath back first
            if (fresh && w.step == 0) { cry(a, Voice::Gasp, 0.35f, fx), next(a.e.mind.why.pause(1.8f, 3.6f) * (0.7f + m.phys[FATIGUE])); break; }
            if (e.hands()) act(a, Act::HandsKnees, s, 1.25f, 0.25f), lean(0.42f + 0.05f * std::sin(w.t * 7.5f));
            a.gait.press = 0.045f + 0.02f * std::sin(w.t * 7.5f);
            m.phys[FATIGUE] = std::max(0.f, m.phys[FATIGUE] - 0.02f * dt);
            if (w.t > 0.45f * a.span && a.speaking <= 0 && a.e.mind.why.builds(dt * 0.9f)) talk(a, Topic::Panting, 0.30f, fx);
            if (w.t > a.span) end(0.35f);
            break;
        case D_CHECKUP: {                                           // how bad is it?
            const vec3 r = sorest(a), q = restToWorld(a, r);
            if (w.step == 0) { next(a.e.mind.why.pause(1.8f, 3.2f)); if (a.e.mind.why.due(0.65f)) talk(a, Topic::CheckWound, 0.32f, fx); break; }
            look(q);
            if (e.hands()) act(a, std::fmod(w.t, 1.5f) < 0.9f ? Act::Pat : Act::HoldWound, q, 1.2f, 0.25f), lean(0.30f, r.x > 6 ? 0.22f : r.x < -6 ? -0.22f : 0.f);
            if (a.e.mind.why.builds(dt * 0.8f) && a.speaking <= 0) cry(a, m.painTotal() > 0.5f ? Voice::Moan : Voice::Whimper, 0.28f, fx);
            if (w.t > a.span) end(0.4f);
            break;
        }
        case D_LICKWOUND: {
            Actor& v = o ? *o : a;
            if (w.step == 0) {
                if (o) { if (!go(at, now.reach, haste + 0.2f)) break; talk(a, Topic::LickWound, 0.32f, fx, o->e.id), feel(*o, S_NURSED, 0.5f, e.id, s); }
                next(v.e.mind.why.pause(4, 7)), a.peckT = 1.2f;
                break;
            }
            const vec3 r = sorest(v), q = restToWorld(v, r);
            if (o && length(q - s) > 0.08f) { w.step = 0, w.t = 0; break; }
            look(q), act(a, Act::LickHand, q, 1.25f, 0.25f), lean(0.36f + 0.06f * std::sin(w.t * 4), o ? 0.f : r.x > 6 ? 0.25f : r.x < -6 ? -0.25f : 0.f);
            const float k = std::exp(-0.22f * dt);
            for (Wound& x : v.e.wound) x.bleed *= k;
            for (Nick& x : v.e.nick) x.bleed *= k;
            for (Hole& x : v.e.hole) x.bleed *= k;
            for (Limb& x : v.e.arm) x.bleed *= k;
            v.e.germs = std::max(0.f, v.e.germs - 0.012f * dt);
            a.peckT -= dt;
            if (a.peckT <= 0) {
                a.peckT = v.e.mind.why.pause(1.1f, 2.0f), fx.play(Snd::Lick, q, 0.16f, rng.range(1.2f, 1.5f));
                if (v.e.bleeding() > 0.08f) a.a.gore = std::max(a.a.gore, 0.35f);                 // it stays about the mouth
                if (o) feel(*o, S_NURSED, 0.45f, e.id, s), closer(a, *o, 0.03f), o->regard = face(a), o->regardT = 1;
            }
            if (w.t > a.span) { if (o && o->speaking <= 0 && v.e.mind.why.due(0.4f)) talk(*o, Topic::HelpBack, 0.3f, fx, e.id); end(0.7f); }
            break;
        }
        case D_DRESS: {
            Actor& v = o ? *o : a;
            if (o && length(boxOf(v).c - s) > 0.075f) { if (!line && !go(at, now.reach, haste + 0.25f)) break; }
            if (o) v.think = std::max(v.think, 0.4f), v.will.now.deed == D_STROLL ? v.will.drop() : void();            // the other one holds still
            if (aid(a, v, dt, fx)) end(v.e.dressed(sorest(v)) || v.e.bleeding() < 0.1f ? 0.9f : 0.2f), a.think = 0;
            break;
        }
        case D_PUTTY: {                                             // the grey lump behind the sleeve
            Actor& v = o ? *o : a;
            if (a.putty <= 0) { end(-0.1f); break; }
            if (o && w.step == 0 && !go(at, now.reach, haste + 0.25f)) break;
            const vec3 q = restToWorld(v, sorest(v));
            if (w.step == 0) { talk(a, Topic::PuttyUse, 0.4f, fx), next(0.8f); break; }
            if (w.step == 1) { act(a, Act::TugCollar, s, 1.3f, 0.25f), lean(0.15f); if (w.t > a.span) next(0.8f); break; }                 // gets it out
            if (w.step == 2) { act(a, Act::Knead, s, 1.25f, 0.25f), look(restToWorld(a, {0, 35, 18})); if (w.t > a.span) next(v.e.mind.why.pause(2, 2.8f)); break; }
            look(q), act(a, Act::Wrap, q, 1.35f, 0.25f), lean(0.28f);
            if (v.e.mind.why.builds(dt * 3)) fx.play(Snd::Rub, q, 0.10f, rng.range(1.2f, 1.6f));
            if (w.t < a.span) break;
            a.putty--, v.e.seal(), fx.play(Snd::Squish, q, 0.2f, 1.1f);
            if (v.tile >= 0) for (int i = 0; i < 4; i++) fluids.onBody(v.tile, sorest(v) + v.e.mind.why.dir() * 2, {0, 0, 1}, 2.4f, 8, {-0.3f, 0, -0.2f, 0}, 0);
            feel(v, S_DRESSED_WOUND, 1, e.id, s);
            if (o) closer(a, *o, 0.14f), talk(*o, Topic::BandageBack, 0.35f, fx, e.id);
            end(1), a.think = 0;
            break;
        }
        case D_SOB:
            if (w.step == 0) { cry(a, Voice::Sob, 0.45f, fx), next(a.e.mind.why.pause(3, 6.5f)), now.thing = a.e.mind.why.turn(4); break; }
            if (e.hands()) {
                static const Act WAYS[] = {Act::FaceBuried, Act::HeadInHands, Act::HugLow, Act::SmearEyes}, LOUD[] = {Act::BawlRub, Act::BawlSky, Act::BawlRub, Act::PoundGround};
                const bool loud = m.phys[TEARS] > 0.55f;
                act(a, w.t > a.span - 1.2f ? Act::WipeTears : loud ? LOUD[(now.thing + int(w.t * 0.6f)) & 3] : WAYS[now.thing & 3], s, 1.15f, 0.25f), lean((loud && ((now.thing + int(w.t * 0.6f)) & 3) == 1 ? -0.20f : 0.30f) + (loud ? 0.13f : 0.06f) * std::sin(w.t * 9));
            }
            a.gait.press = 0.035f;
            if (a.speaking <= 0 && a.e.mind.why.builds(dt * (m.phys[TEARS] > 0.55f ? 1.6f : 0.7f))) cry(a, Voice::Sob, 0.38f + 0.4f * smooth(0.5f, 0.9f, m.phys[TEARS]), fx);
            if (w.t > a.span) m.phys[TEARS] *= 0.75f, m.emo[DISTRESS] *= 0.7f, end(0.3f);
            break;

        // ================================================================================ words that change something
        case D_TELLON: {
            Actor* k = now.thing >= 0 ? find(now.thing) : nullptr;
            if (!k) { end(-0.1f); break; }
            if (w.step == 0) {
                if (!go(at, now.reach, haste + 0.1f)) break;
                look(face(*o), 2.2f), o->regard = face(a), o->regardT = 2.5f;
                Stim what = S_PUNCHED;
                uint8_t top = 0;
                for (const Memory& q : m.memory) if (q.who == k->e.id && q.valence < 0 && q.weight >= top) top = q.weight, what = q.what;
                call(a, k->e.id, aboutWhat(what), 0.42f, fx, o->e.id);
                if (e.hands()) act(a, seen(*k, s) ? Act::CoverMouth : Act::Point, face(*k), 1.05f, 1.6f);
                a.tale = {what, k->e.id, -0.8f, 0};
                Mind& q = o->e.mind;
                const float trust = sat(0.35f + 0.5f * q.relation(e.id).like + 0.4f * q.relation(e.id).bond + 0.3f * q.trait[TRUSTING]);
                Relation& r = q.relation(k->e.id);
                r.like = clampf(r.like - 0.35f * trust, -1, 1), r.known = sat(r.known + 0.05f);
                if (std::fabs(o->tale.charge) < 0.8f) o->tale = {what, k->e.id, -0.6f * trust, 1};
                feel(*o, S_HEARD, 0.7f, e.id, s), next(2.6f);
            } else if (w.t > a.span) {
                // a true friend does not leave it at that
                const float stand = 0.8f * bond(*o, e.id) + 0.3f * o->e.mind.trait[TEMPER] + 0.3f * (o->gang >= 0 && o->gang == a.gang) + 0.4f * (chance(*o, *k) - 0.5f) - 0.5f * o->e.mind.trait[COWARD];
                if (stand > 0.28f && o->e.hands() && !line && !o->lying) queue(*o, D_FIGHT, k->e.id, -1, true, foot(*k), 0.034f), o->will.drop(), talk(*o, Topic::Revenge, 0.55f, fx);
                else if (o->speaking <= 0 && a.e.mind.why.due(0.6f)) talk(*o, bond(*o, e.id) > 0.2f ? Topic::FriendHurt : Topic::RumourBack, 0.35f, fx, e.id);
                closer(a, *o, 0.03f), a.foeT *= 0.4f, end(0.6f);
            }
            break;
        }
        case D_MEDIATE: {
            Actor* k = victimOf(*o);
            if (!k && w.step < 3) { if (w.step > 0) feel(a, S_COMFORTED, 0.3f), end(0.5f); else end(0); break; }
            if (w.step == 0) {
                const vec3 mid = (foot(*o) + foot(*k)) * 0.5f;
                if (w.t > 6) { end(-0.1f); break; }
                if (flat(mid - f) > 0.040f) { go(mid, 0.030f, haste + 0.5f); if (flat(mid - f) > 0.055f) break; }
                talk(a, Topic::Mediate, 0.75f, fx, o->e.id), next(1.0f), a.marks = 0;
                break;
            }
            if (w.step == 3) { if (w.t > a.span) end(0.9f); break; }
            // both palms out, one to each side, and its own body in between
            a.order = {Act::PalmsOut, shoulder(*o), 1.4f, 0.3f, shoulder(*k), true}, lean(-0.06f, 0.05f * std::sin(w.t * 6)), look(face(*o));
            const vec3 d = normalize(vec3{foot(*o).x - foot(*k).x, 0, foot(*o).z - foot(*k).z} + vec3{1e-4f, 0, 0});
            if (w.t < a.span) break;
            w.t = 0, a.marks++;
            if (flat(foot(*o) - f) < 0.065f) knock(*o, d * 0.0040f, shoulder(*o), 0.10f);
            if (flat(foot(*k) - f) < 0.065f) knock(*k, d * -0.0034f, shoulder(*k), 0.10f);
            act(a, Act::Push, shoulder(*o), 1.4f, 0.4f), fx.play(Snd::Slap, shoulder(*o), 0.2f, 1.1f);
            const Mind& q = o->e.mind;
            const Relation* r = q.knows(e.id);
            const float calmed = 0.24f + 0.40f * (r ? r->respect : 0.f) + 0.30f * (r ? std::max(r->like, 0.f) : 0.f) + 0.25f * m.trait[CLEVER] + 0.15f * m.trait[DOMINANT] + 0.12f * m.trait[POLITE] + 0.15f * float(a.marks) - 0.45f * q.emo[RAGE] - 0.25f * q.trait[CRUEL] - 0.15f * q.trait[STUBBORN];
            if (a.e.mind.why.due(calmed)) {
                feel(*o, S_CALMED, 1, e.id, s), feel(*k, S_CALMED, 0.8f, e.id, s);
                o->blow.on = k->blow.on = false;
                o->will.finish(o->e.mind, -0.1f);
                if (k->will.busy && k->will.now.who == o->e.id) k->will.finish(k->e.mind, -0.05f);
                o->think = k->think = 1.2f;
                queue(*o, D_PANT), queue(*k, D_CHECKUP);
                if (a.e.mind.why.due(0.7f)) answers_.push_back({0.7f, o->e.id, e.id, Topic::MediateBack, 0.45f});
                o->e.mind.relation(e.id).respect += 0.12f, k->e.mind.relation(e.id).respect += 0.12f, closer(a, *k, 0.06f);
                m.add(JOY, 0.12f), act(a, Act::WipeBrow, s, 1, 1.4f), w.step = 3, w.t = 0, a.span = 1.4f;
            } else if (a.marks >= 3 || a.e.mind.why.due(0.22f + 0.3f * q.emo[RAGE])) {
                // whoever steps in between gets one as well
                feel(a, S_PUNCHED, 0.55f, o->e.id, shoulder(*o), P_FACE), knock(a, -d * 0.0062f, s, 0.45f), hurt(a, {a.e.mind.why.range(-6, 6), 54, 8}, 0.34f, fx), fx.play(Snd::Punch, s, 0.4f, 1.1f);
                a.lastFoe = o->e.id, a.foeT = 40;
                end(-0.6f);
            } else if (a.speaking <= 0) talk(a, Topic::Mediate, 0.8f, fx, o->e.id);
            break;
        }
        case D_COMMAND: {
            if (w.step == 0) {
                talk(a, Topic::Command, 0.75f, fx), next(1.6f);
                act(a, now.thing == 5 ? Act::Beckon : Act::Point, o ? face(*o) : s + (s - (hand_.there ? hand_.p : eye)) * 0.3f, 1.3f, 1.6f), lean(0.14f);
                bool said = false;
                for (auto& up : actors) {
                    Actor& k = *up;
                    if (&k == &a || k.e.dead || k.held || k.gang != e.id || length(foot(k) - f) > 0.5f || (k.e.mind.ordeal.rules() || k.e.mind.out())) continue;
                    const Relation* r = k.e.mind.knows(e.id);
                    // not everybody does as it is told
                    if (k.e.mind.why.range(0, 1) > sat(0.45f + 0.5f * (r ? r->respect + 0.6f * r->like : 0.f) - 0.35f * k.e.mind.trait[STUBBORN] + 0.2f * k.e.mind.trait[DUTIFUL])) continue;
                    const bool can = k.e.hands() > 0;
                    if (now.thing == 1 && o && can && o != &k) queue(k, D_FIGHT, victimOf(*o) ? o->e.id : now.who, -1, true, foot(*o), 0.034f);
                    else if (now.thing == 2 && o && can) queue(k, D_FREE, o->e.id, -1, true, foot(*o), 0.045f);
                    else if (now.thing == 3 && o && can && o != &k) queue(k, k.e.naked() ? D_NURSE : D_DRESS, o->e.id, -1, true, foot(*o), 0.040f);
                    else if (now.thing == 4 && can) queue(k, D_EXPLORE, -1, 301, true, spot(k, 0.1f, 0.3f), 0.036f);
                    else if (now.thing == 5) queue(k, D_FLEE, -1, -1, true, refuge(k, hand_.there ? hand_.p : eye), 0.03f);
                    else continue;
                    k.will.drop(), k.think = 0.5f, k.regard = face(a), k.regardT = 0.8f;
                    if (!said && k.speaking <= 0) said = true, answers_.push_back({1.3f, k.e.id, -1, Topic::CommandBack, 0.4f});
                }
                break;
            }
            if (w.t > a.span) {
                if (now.thing == 5) queue(a, D_FLEE, -1, -1, true, refuge(a, hand_.there ? hand_.p : eye), 0.03f);
                else if (now.thing == 1 && o && e.hands() && m.trait[COWARD] < 0.5f) queue(a, D_FIGHT, o->e.id, -1, true, foot(*o), 0.034f);
                m.add(SWAGGER, 0.15f), end(0.7f);
            }
            break;
        }
        case D_NEGOTIATE: {
            Mind& q = o->e.mind;
            if (w.step == 0) {
                look(face(*o));
                if (!line && length(shoulder(*o) - s) > now.reach + 0.02f && !go(at, now.reach, haste)) break;
                talk(a, Topic::Negotiate, 0.5f, fx, o->e.id), act(a, one({Act::PalmsOut, Act::Steeple, Act::HandOnChest}), face(*o), 1.2f, 2.2f), o->regard = face(a), o->regardT = 2.5f;
                if (victimOf(*o) == &a) o->think = 1.4f, o->peckT = std::max(o->peckT, 1.6f), o->blow.on = false;      // it hears it out
                next(2.2f);
            } else if (w.step == 1) {
                look(face(*o));
                if (w.t < a.span) break;
                const Relation* r = q.knows(e.id);
                const float yes = 0.30f + 0.45f * m.trait[CLEVER] + 0.2f * q.trait[CLEVER] + 0.2f * q.trait[PATIENT] + 0.25f * (r ? r->respect : 0.f) + 0.25f * (might(a) - might(*o)) + 0.15f * float(w.now.value > 1) - 0.55f * q.emo[RAGE] - 0.3f * q.trait[STUBBORN] - 0.4f * q.trait[CRUEL] - 0.25f * std::max(r ? -r->like : 0.f, 0.f);
                if (a.e.mind.why.due(yes)) {
                    talk(*o, Topic::NegotiateBack, 0.42f, fx), act(*o, one({Act::Shrug, Act::Crossed, Act::HandsHips}), face(a), 1, 1.6f);
                    feel(*o, S_CALMED, 0.9f, e.id, s), feel(a, S_CALMED, 0.7f, o->e.id, shoulder(*o));
                    Relation &x = m.relation(o->e.id), &y = q.relation(e.id);
                    x.like = std::max(x.like, 0.02f), y.like = std::max(y.like, 0.02f), y.respect = sat(y.respect + 0.15f);
                    if (o->will.busy && o->will.now.who == e.id) o->will.finish(q, 0.1f);
                    truce(a, *o, 240);
                    if (worth(a.purse, 3) > 0.4f && a.e.mind.why.due(0.4f)) pay(a, *o, 0.3f);
                    end(0.9f);
                } else {
                    talk(*o, Topic::NegotiateNo, 0.6f, fx), act(*o, one({Act::Flick, Act::ShakeFist, Act::Akanbe}), face(a), 1.1f, 1.4f);
                    if (decent(*o, e.id, false)) feel(a, S_MOCKED, 0.5f, o->e.id, shoulder(*o));
                    end(-0.5f);
                }
            }
            break;
        }
        case D_RETREAT: {                                           // eyes on the foe, one step back after the other; only then does it run
            if (w.step == 0) { talk(a, Topic::Retreat, 0.45f, fx), next(a.e.mind.why.pause(0.7f, 1.2f)); break; }
            if (w.step == 1) {
                look(face(*o)), act(a, Act::PalmsOut, shoulder(*o), 1.25f, 0.25f), lean(-0.10f);
                Body& b = phys.bodies[size_t(a.body)];
                const vec3 d = normalize(vec3{f.x - foot(*o).x, 0, f.z - foot(*o).z} + vec3{1e-4f, 0, 0});
                if (!a.lying && a.gait.kind == Gait::None && a.peckT <= 0 && !a.air) b.wake(), b.v += d * 0.20f + vec3{0, 0.22f, 0}, a.peckT = 0.34f;                 // small hops backwards
                a.peckT -= dt;
                if (w.t > a.span) {
                    // to its own people if it has any, else to the best corner
                    now.at = refuge(a, foot(*o));
                    float best = 0.7f;
                    for (auto& k : actors) if (k.get() != &a && k.get() != o && !k->e.dead && !k->held && ((a.gang >= 0 && k->gang == a.gang) || bond(a, k->e.id) > 0.3f)) if (const float d2 = way(f, foot(*k)); d2 < best && flat(foot(*k) - foot(*o)) > 0.08f) best = d2, now.at = foot(*k), now.reach = 0.05f;
                    next();
                }
                break;
            }
            if (go(now.at, now.reach, 0.95f)) {
                const int foe = now.who;
                if (e.exposed() > 0.05f && e.hands()) queue(a, a.putty > 0 ? D_PUTTY : e.naked() ? D_LICKWOUND : D_DRESS);
                else queue(a, D_PANT);
                Actor* pal = dearest(a, 0.1f);
                if (pal && way(f, foot(*pal)) < 0.4f) queue(a, D_TELLON, pal->e.id, foe, false, foot(*pal), 0.08f);
                else if (m.trait[CLEVER] > 0.6f) queue(a, D_PLOT);
                end(0.7f);
            }
            break;
        }
        case D_WATCH: {
            Actor* k = victimOf(*o);
            if (!k) { end(0.2f); break; }
            const bool timid = m.trait[COWARD] > 0.55f || m.emo[FEAR] > 0.45f, cruel = m.scum() > 0.45f || m.trait[CRUEL] > 0.5f;
            const vec3 mid = (shoulder(*o) + shoulder(*k)) * 0.5f;
            if (w.step == 0) { look(mid); if (!line && !go(now.at, now.reach, haste)) break; feel(a, S_SEE_FIGHT, 0.6f, o->e.id, mid), next(a.e.mind.why.pause(4, 8)); if (a.e.mind.why.due(0.6f)) talk(a, timid ? Topic::BloodSee : Topic::WatchFight, timid ? 0.3f : 0.5f, fx); break; }
            look(mid);
            if (e.hands()) act(a, timid ? (seedFloat(e.seed) < 0.5f ? Act::PeekFingers : Act::HugSelf) : cruel ? (std::fmod(w.t, 3.f) < 1.5f ? Act::Cheer : Act::ShakeFist) : Act::CoverMouth, mid, 1.1f, 0.3f), lean(timid ? -0.15f : 0.12f);
            if (a.speaking <= 0 && a.e.mind.why.builds(dt * 0.25f)) talk(a, Topic::WatchFight, 0.45f, fx);
            if (w.t > a.span) end(0.25f);
            break;
        }
        case D_SORRY: {
            if (w.step == 0) {
                if (!go(at, now.reach, haste * 0.8f)) break;
                talk(a, Topic::Sorry, 0.42f, fx), o->regard = face(a), o->regardT = 3, next(2.0f);
                break;
            }
            if (w.step == 1) {                                      // bows, and means it
                look(foot(*o)), act(a, m.trait[PRIDE] < 0.45f && a.guilt > 0.5f ? Act::Grovel : Act::Clasp, face(*o), 1.25f, 0.3f), lean(0.55f * smooth(0.1f, 0.6f, w.t));
                if (w.t < a.span) break;
                Mind& q = o->e.mind;
                Relation& r = q.relation(e.id);
                const bool taken = 0.30f + 0.4f * r.like + 0.6f * r.bond + 0.3f * q.trait[EMPATHY] - 0.5f * q.trait[GRUDGE] - 0.4f * q.emo[RAGE] - 0.25f * r.hurt > 0;      // whether it is forgiven is up to the one who was hurt
                talk(*o, taken ? Topic::SorryBack : Topic::InsultBack, 0.4f, fx, -1);
                if (taken) feel(*o, S_CALMED, 0.7f, e.id, s), r.like = clampf(r.like + 0.3f, -1, 1), r.fear *= 0.6f, act(*o, Act::Shrug, face(a), 0.9f, 1.2f);
                else act(*o, Act::Crossed, face(a), 1, 1.6f);
                a.guilt = 0, a.lastFoe = -1;
                if (Relation& mine = m.relation(o->e.id); true) mine.sorry = true, mine.rue = std::max(mine.rue, 0.5f);
                if (taken) r.eased = true, r.hurt *= 0.4f;
                if (taken) truce(a, *o, 240);
                if (taken && o->e.exposed() > 0.05f && e.hands()) queue(a, e.naked() ? D_LICKWOUND : D_DRESS, o->e.id, -1, true, foot(*o), 0.038f);
                end(taken ? 0.8f : -0.2f);
            }
            break;
        }
        case D_WARN: {
            const bool gun = hand_.tool == 4;
            if (w.step == 0) {
                if (o) call(a, o->e.id, gun ? Topic::WarnGun : Topic::WarnHand, 0.85f, fx); else talk(a, Topic::WarnHand, 0.8f, fx);
                act(a, Act::PointTremble, hand_.there ? hand_.p : eye, 1.35f, 1.2f), look(hand_.there ? hand_.p : eye, 1.2f), next(0.9f);
                for (auto& k : actors)
                    if (k.get() != &a && !k->e.dead && !k->held && length(foot(*k) - f) < 0.35f) {
                        const Relation* r = k->e.mind.knows(e.id);
                        feel(*k, S_WARNED, sat(0.45f + (r ? 0.4f * r->like : 0.f)), e.id, hand_.there ? hand_.p : eye), k->regard = hand_.there ? hand_.p : eye, k->regardT = 1.2f;
                        k->think = std::min(k->think, k->e.mind.why.range(0.2f, 0.6f));
                    }
                if (o) closer(a, *o, 0.03f);
            } else if (w.t > a.span) end(0.6f), a.think = 0;
            break;
        }
        default: comrade(a, o, at, dt, fx); break;
    }
}
