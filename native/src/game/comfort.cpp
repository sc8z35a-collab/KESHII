// What makes their lives sweeter or worse at home: straw to nest in, mandarins, a small room for two, the heater,
// little cups, what comes of drinking, and those who have become a family.
#include "game/game.h"
#include "sim/nature.h"

using namespace mind;
using namespace rules;
using namespace will;
using phys::Body;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// ------------------------------------------------------------------------------------------------- the small room
// It has weight, six walls with a door and a lid among them, and whoever is inside is held by nothing but these.
bool Stage::inPod(vec3 p, float slack) const {
    if (!podThere) return false;
    const vec3 l = podLocal(p);
    return std::fabs(l.x) < POD_H.x + slack && std::fabs(l.z) < POD_H.z + slack && l.y > -POD_H.y - 0.008f - slack && l.y < POD_H.y + 0.010f + slack;
}
phys::Box Stage::podLeaf() const {
    if (!podThere || podAt_ < 0) return {{0, -100, 0}, {}, {}};
    const phys::Static& s = phys.statics[size_t(podAt_ + phys::W_DOOR)];
    return {s.c, s.r, s.h};
}
void Stage::podStatics() {
    podAt_ = int(phys.statics.size());
    phys::shell(phys.statics, podBody, POD_H, POD_T);
    for (int k = 0; k < phys::WALLS; k++) {
        phys::Static& s = phys.statics[size_t(podAt_ + k)];
        s.anchor = 3, s.open = true, s.id = k == phys::W_FLOOR ? ST_FLOOR : ST_GLASS;
    }
    podBuild();
}
void Stage::podBuild() {
    if (podBody >= int(phys.bodies.size()) || (podBody >= 0 && phys.bodies[size_t(podBody)].user != POD_ID)) podBody = -1;
    if (podThere && podBody < 0) {
        Body b;
        b.hollow = true, b.h = POD_H + vec3{POD_T, POD_T, POD_T}, b.mass(POD_MASS), b.p = b.p0 = podP, b.q = b.q0 = podQ = normalize(podQ);
        b.friction = 0.60f, b.restitution = 0.22f, b.angDamp = 0.4f, b.user = POD_ID, b.mat = phys::M_PLASTIC;
        podBody = phys.add(b);
    } else if (!podThere && podBody >= 0) phys.remove(podBody), podBody = -1;
    if (podAt_ < 0) return;
    for (int k = 0; k < phys::WALLS; k++) phys.statics[size_t(podAt_ + k)].rides = podBody, phys.statics[size_t(podAt_ + k)].on = podThere;
    phys::swing(phys.statics[size_t(podAt_ + phys::W_DOOR)], phys::W_DOOR, POD_H, POD_T, 1.9f * podDoorA);
    phys::swing(phys.statics[size_t(podAt_ + phys::W_LID)], phys::W_LID, POD_H, POD_T, 1.7f * podLidA);
}
// Is there room for it, standing there?
bool Stage::podFree(vec3 at) const {
    const vec3 h = POD_H + vec3{0.004f, -0.004f, 0.004f};
    bool free = true;
    phys.near(at, length(h), [&](int i) {
        const phys::Static& s = phys.statics[size_t(i)];
        if (!s.on || s.anchor == 3) return;
        const vec3 l = s.r.tmul(at - s.c);
        const auto reach = [&](int k) { return std::fabs(s.r.c[k].x) * h.x + std::fabs(s.r.c[k].y) * h.y + std::fabs(s.r.c[k].z) * h.z; };
        free &= std::fabs(l.x) > s.h.x + reach(0) || std::fabs(l.y) > (s.disc ? s.h.y : s.h.y) + reach(1) || std::fabs(l.z) > (s.disc ? s.h.x : s.h.z) + reach(2);
    });
    for (const Body& b : phys.bodies) if (b.on && !b.hollow) { const vec3 d = vabs(b.p - at); const float r = length(b.h); free &= d.x > h.x + r || d.y > h.y + r || d.z > h.z + r; }
    return free;
}
// Its door leads out onto the ground it stands on.
bool Stage::podGate() const {
    if (!podThere || podDoorA < 0.7f || !podUpright()) return false;
    vec3 n;
    const vec3 sill = podPoint({0, -POD_H.y + 0.010f, POD_H.z + 0.020f});
    const float t = phys.cast(sill, {0, -1, 0}, 0.06f, [&](int i) { return phys.statics[size_t(i)].anchor != 3; }, &n);
    return t > 0 && t < 0.020f && n.y > 0.8f;
}
void Stage::podTick(float dt, Fx& fx) {
    if (!podThere || podBody < 0) return;
    podLid = std::max(0.f, podLid - dt);
    // ---- the door and the lid turn on their hinges. Whatever is in the way is pushed, and until it gives way the door waits
    const auto turn = [&](phys::Wall w, float& at, float want, float rate, float most) {
        if (at == want) return;
        float to = approach(at, want, rate, dt);
        if (std::fabs(to - want) < 0.006f) to = want;
        phys::Static& s = phys.statics[size_t(podAt_ + w)];
        const phys::Static was = s;
        phys::swing(s, w, POD_H, POD_T, most * to);
        const mat3 r = toMat(podQ);
        s.c = podP + r * s.c0, s.r = r * s.r0;
        bool stuck = false;
        const int thin = w == phys::W_DOOR ? 2 : 1;
        for (Body& b : phys.bodies) {
            if (!b.on || b.hollow || (b.held && (b.through || b.lifted)) || len2(b.p - s.c) > sq(length(s.h) + length(b.h))) continue;
            const vec3 l = s.r.tmul(b.p - s.c);
            const mat3 br = toMat(b.q);
            float in = 1e9f;
            for (int k = 0; k < 3; k++) in = std::min(in, s.h[k] + std::fabs(dot(br.c[0], s.r.c[k])) * b.h.x + std::fabs(dot(br.c[1], s.r.c[k])) * b.h.y + std::fabs(dot(br.c[2], s.r.c[k])) * b.h.z - std::fabs(l[k]));
            if (in < 0.0012f) continue;
            stuck = true, b.wake();
            vec3 push = s.r.c[thin] * sgn(l[thin]);
            if (podJam_ > 0.5f && w == phys::W_DOOR && want < at) push = toMat(podQ).c[2] * (podLocal(b.p).z > POD_H.z ? 1.f : -1.f);        // wedged in the frame: right in or right out
            podJam_ += dt;                                 // at first as hard as a finger's tip, then harder: whoever stands in the door is shoved aside
            const float hard = 1.2f + 5 * std::min(podJam_, 1.f);
            if (dot(b.v, push) < 0.25f) b.v += push * std::min(hard * dt * b.invM, 0.25f);
            if (Actor* k = b.user > 0 ? find(b.user) : nullptr; k && !k->held) knock(*k, {}, b.p, 0.25f);
        }
        phys.near(s.c, length(s.h), [&](int i) {
            const phys::Static& g = phys.statics[size_t(i)];
            if (stuck || !g.on || g.anchor == 3 || g.disc) return;
            const vec3 l = g.r.tmul(s.c - g.c);
            float in = 1e9f;
            for (int k = 0; k < 3; k++) in = std::min(in, g.h[k] + std::fabs(dot(s.r.c[0], g.r.c[k])) * s.h.x + std::fabs(dot(s.r.c[1], g.r.c[k])) * s.h.y + std::fabs(dot(s.r.c[2], g.r.c[k])) * s.h.z - std::fabs(l[k]));
            stuck = in > 0.002f;
        });
        if (stuck) { s = was; return; }
        at = to, podJam_ = 0;
        if (to == want && w == phys::W_DOOR) fx.play(want > 0 ? Snd::GlassTap : Snd::Latch, s.c, want > 0 ? 0.25f : 0.6f, want > 0 ? 1.3f : 1.15f), fx.haptic(want > 0 ? 0.15f : 0.4f, 1);
    };
    turn(phys::W_DOOR, podDoorA, podOpen ? 1.f : 0.f, 9, 1.9f), turn(phys::W_LID, podLidA, podLid > 0 ? 1.f : 0.f, 9, 1.7f);
}
// After the bodies have moved: where the vessels are now, how they are being jerked about, and what lies in them loose.
void Stage::vessels(float dt) {
    const float g = 9.81f;
    fluids.pull[1] = vec3{0, -g, 0} - shakeA, fluids.stand[1] = shakeP;
    if (site == HOME) for (size_t k = 0; k < 4 && k < fluids.patches.size(); k++) fluids.patches[k].o = vec3{-0.29f, k < size_t(plan().floors) ? plan().level(int(k)) : -50.f, -0.09f} + shakeP;
    if (podThere && podBody >= 0) {
        const Body& b = phys.bodies[size_t(podBody)];
        podA = approach(podA, clampLen(b.v - podV_, 60 * dt) * (1 / std::max(dt, 1e-4f)), 40, dt), podV_ = b.v;
        podWas_ = podP, podWasQ_ = podQ, podP = b.p, podQ = b.q;
        podRough = approach(podRough, sat(length(podA) / 14 + 0.10f * length(b.w) + (podUpright() ? 0.f : 0.5f)), 12, dt);
        fluids.pull[3] = vec3{0, -g, 0} - podA, fluids.stand[3] = {};
        if (podRough > 0.25f) for (auto& a : actors) if (!a->e.dead && !a->held && inPod(boxOf(*a).c) && a->e.mind.why.builds(dt * 4 * podRough)) feel(*a, S_SHAKE, sat(podRough));
    }
    // ---- heaps and cups: no bodies, but points with friction. They stay behind when the floor is pulled away, and run off a slope
    for (Crumbs& c : crumbs) {
        if (inPod(c.p, 0.012f)) {
            vec3 l = rotate(conj(podWasQ_), c.p - podWas_), v = c.v;               // in the room as it stood a moment ago; v: along its floor
            const vec3 pull = rotate(conj(podQ), fluids.pull[3]);
            const float top = POD_H.y - POD_T, press = std::fabs(pull.y);
            const bool floor_ = pull.y < 0;
            v += vec3{pull.x, 0, pull.z} * dt;
            const float grip = 0.55f * press * dt, sp = length(v);
            v = sp <= grip ? vec3{} : v * (1 - grip / sp);
            l += v * dt;
            const float to = floor_ ? -top : top - 0.004f;
            l.y = to > l.y ? std::min(to, l.y + (0.05f + 3 * dt * g) * dt * 8) : std::max(to, l.y - (0.05f + 3 * dt * g) * dt * 8);
            const vec3 m = POD_H - vec3{0.006f, 0, 0.006f};
            if (std::fabs(l.x) > m.x) l.x = sgn(l.x) * m.x, v.x = 0;
            if (l.z < -m.z || (l.z > m.z && podDoorA < 0.5f)) l.z = sgn(l.z) * m.z, v.z = 0;
            c.v = v, c.p = podPoint(l);
            if (l.z > POD_H.z + 0.008f || (podLidA > 0.5f && !floor_ && l.y > POD_H.y)) {        // out of the open door
                const float t = phys.cast(c.p, {0, -1, 0}, 4, [&](int i) { return phys.statics[size_t(i)].anchor != 3; });
                if (t > 0) c.p.y -= t;
                c.v = {};
            }
        } else if (site == HOME && len2(shakeP) + len2(shakeV) > 1e-9f && plan().inside(c.p - shakeWas_, 0.01f)) {
            const vec3 d = shakeV - c.v;
            const float grip = 0.5f * g * dt, sp = length(d);
            c.v = sp <= grip ? shakeV : c.v + d * (grip / sp);
            vec3 l = c.p + c.v * dt - shakeP;
            const vec3 m{plan().w / 2 - 0.006f, 0, plan().d / 2 - 0.006f};
            if (std::fabs(l.x) > m.x) l.x = sgn(l.x) * m.x, c.v.x = shakeV.x;
            if (std::fabs(l.z) > m.z) l.z = sgn(l.z) * m.z, c.v.z = shakeV.z;
            c.p = l + shakeP;
        } else c.v = {};
    }
    shakeWas_ = shakeP;
}
// The whole room with all that is in it goes over to another part of the world.
void Stage::podPass(Stage& to, vec3 d, int place) {
    if (!podThere || podBody < 0) return;
    std::vector<int> in;
    for (auto& a : actors) if (inPod(boxOf(*a).c, 0.006f)) in.push_back(a->e.id);
    std::vector<std::pair<int, int>> loose_;
    to.podThere = true, to.podOpen = podOpen, to.podDoorA = podDoorA, to.podLidA = podLidA, to.podLid = podLid, to.podP = podP + d, to.podQ = podQ, to.podA = podA, to.podV_ = podV_, to.podWas_ = podWas_ + d, to.podWasQ_ = podWasQ_;
    Body v = phys.bodies[size_t(podBody)];
    for (int id : in) {
        Actor* a = find(id);
        Body b = phys.bodies[size_t(a->body)];
        const vec3 f = foot(*a) + d;
        Actor& n = to.spawn(take(id), f, 0);
        b.p += d, b.p0 += d, b.target += d, b.held = false, to.phys.bodies[size_t(n.body)] = b, n.place = mind::Place(place), to.transform(n);
    }
    for (Thing& t : things) if (t.body >= 0 && inPod(phys.bodies[size_t(t.body)].p)) loose_.push_back({10, t.id});
    for (Bit& t : bits) if (t.body >= 0 && inPod(phys.bodies[size_t(t.body)].p)) loose_.push_back({2, t.id});
    for (Loose& t : loose) if (t.body >= 0 && inPod(phys.bodies[size_t(t.body)].p)) loose_.push_back({3, t.id});
    for (auto [k, id] : loose_) pass(k, id, to, d);
    for (size_t i = 0; i < crumbs.size();) if (inPod(crumbs[i].p, 0.01f)) { Crumbs c = crumbs[i]; c.p += d, to.crumbs.push_back(c), crumbs.erase(crumbs.begin() + long(i)); } else i++;
    podThere = false, podBuild(), to.podBuild();
    v.p += d, v.p0 += d, v.target += d, to.phys.bodies[size_t(to.podBody)] = v;
    to.phys.carry();
}

// ----------------------------------------------------------------------------------------------- straw, fruit, cups
Thing* Stage::nestOf(const Actor& a) {
    for (Thing& t : things) if (t.kind == Thing::Bale && t.owner == a.e.id && t.body >= 0 && t.holder < 0 && !t.held) return &t;
    return nullptr;
}
// Somebody has laid hands on its home.
void Stage::baleGone(Thing& t, int thief, vec3 at, Fx& fx) {
    Actor* a = t.owner >= 0 ? find(t.owner) : nullptr;
    t.owner = -1;
    if (!a || a->e.dead) return;
    if (a->turf.on && flat(a->turf.at - at) < 0.09f) { if (a->turf.two) a->turf.at = a->turf.other, a->turf.two = false; else a->turf.on = false; }
    if (thief == -1 || seen(*a, at)) {
        const Mind& m = a->e.mind;
        feel(*a, S_BALE_LOST, 1, thief, at), a->regard = thief < 0 ? eye : at, a->regardT = 3;
        // every one of them takes it in its own way
        const Act how = m.trait[TEMPER] > 0.62f ? Act::ShakeFist : m.trait[COWARD] > 0.62f ? Act::Supplicate : m.trait[TEARFUL] > 0.55f ? Act::HeadInHands : m.trait[STUBBORN] > 0.6f ? Act::Cling : why.due(0.5f) ? Act::Beg : Act::ReachNothing;
        if (a->e.hands()) act(*a, how, at, 1.4f, 2.4f);
        a->wear = m.trait[TEMPER] > 0.62f ? Mien::Furious : m.trait[TEARFUL] > 0.55f ? Mien::Weeping : m.trait[COWARD] > 0.62f ? Mien::Begging : Mien::Despair, a->wearT = 2.6f;
        say(*a, Topic::BaleLost, 0.8f, fx, thief);
        if (Actor* k = thief >= 0 ? find(thief) : nullptr) { a->lastFoe = thief, a->foeT = 60; if (chance(*a, *k) > 0.4f) queue(*a, D_FIGHT, thief, -1, true); }
    }
}
void Stage::mikanGone(Actor& a, vec3 at, Fx& fx) {
    const Mind& m = a.e.mind;
    feel(a, S_MIKAN_LOST, 1, -1, at), a.regard = at, a.regardT = 3, a.wants_ = 0;
    if (a.e.hands()) act(a, m.trait[TEMPER] > 0.6f ? Act::ShakeFist : m.trait[TEARFUL] > 0.5f ? Act::WipeTears : Act::ReachNothing, at, 1.3f, 2.2f);
    a.wear = m.trait[TEMPER] > 0.6f ? Mien::Indignant : a.e.mind.why.due(0.5f) ? Mien::Forlorn : Mien::Weeping, a.wearT = 2.5f;
    say(a, Topic::MikanTaken, 0.7f, fx);
}
void Stage::spew(Actor& a, float how, Fx& fx) {
    if (a.belly < 0.15f) return;
    const float out = std::min(a.belly, 0.25f + 0.5f * how);
    a.belly -= out;
    const vec3 p = restToWorld(a, {0, 46, 9});
    fluids.spray(p, body::dirWorld(a.g, {0, -0.25f, 1}), 0.55f, 0.5f, int(70 * out), 0.0011f, 1, JUICE);
    fluids.spray(p, body::dirWorld(a.g, {0, -0.25f, 1}), 0.45f, 0.6f, int(20 * out), 0.0009f, 2);
    fx.play(Snd::Splat, p, 0.45f, 1.3f), a.e.mouth = 1, a.wear = Mien::Queasy, a.wearT = 1.6f;
    if (!a.pinned && a.e.hands()) act(a, Act::GripBelly, p, 1.3f, 1.4f);
    say(a, Topic::Spew, 0.45f, fx);
}
static void remove(Stage& s, int id) {
    if (Thing* t = s.thing(id)) s.removeBody(t->body);
    std::erase_if(s.things, [&](const Thing& q) { return q.id == id; });
}

// The glow of the heater: strongest before its bars, and gone a hand's breadth or two further on. Whoever is cold or naked, wet or has lost
// blood, cools down; before it, everybody gets warm again, skin and all.
float Stage::glow(vec3 p) const {
    if (site != HOME || stove < 0.05f) return 0;
    const vec3 e = p - stoveP;
    const float d2 = len2(e), d = std::sqrt(d2), face = d > 1e-3f ? dot(e, stoveN) / d : 1;
    return stove * std::min(1.5f, (sq(0.09f) + sq(0.04f)) / (d2 + sq(0.04f))) * lerp(0.15f, 1.f, sat(face));       // with the square of the way, 1 at nine centimetres
}
// Its own small stove burns on, and the room takes it away again: through the air that moves past it, through what it wears and lies in, by what
// dries off it, and less of it where others stand close. 32 degrees is what it likes.
void Stage::warmth(Actor& a, float dt) {
    namespace N = nature;
    Eraser& e = a.e;
    if (e.dead) return;
    Mind& m = e.mind;
    float& w = m.phys[WARMTH];
    const vec3 f = foot(a), p = shoulder(a);
    const float wet = std::max(e.sleeve.wet, 0.f), skin = 10 + 45 * w, size = std::max(e.volume, 0.15f), g = glow(f);
    const float room = (site == PIT ? 16.f : site == FACTORY ? 22.f : 21 + 9 * heat_) - (site == HOME ? 4.f : 1.f) * smooth(0.45f, 0.95f, dark);      // at night the cold comes through the panes
    const float wind = length(airAt(p) - (a.body >= 0 ? phys.bodies[size_t(a.body)].v : vec3{}));
    const float h = N::exchange(skin, room, 0.03f, wind, 0.9f);
    float straw = 0;                                                // still air between the stalks
    if (const Thing* n = nestOf(a); n && n->body >= 0 && flat(phys.bodies[size_t(n->body)].p - f) < 0.035f) straw = 0.16f;
    const float card = e.naked() ? 0.f : 0.048f * std::exp(-2.5f * wet);
    int close = 0;
    for (const auto& o : actors) if (o.get() != &a && !o->e.dead && !o->hidden && std::fabs(foot(*o).y - f.y) < 0.02f && flat(foot(*o) - f) < 0.036f) close++;
    const float area = 0.0074f * std::pow(size, 0.667f), open = area * (1 - 0.13f * float(std::min(close, 3)));
    const float lets = open * (0.4f / (1 / h + straw) + 0.6f / (1 / h + card + straw));                                      // W/K
    const float pace = a.body >= 0 ? sat(length(phys.bodies[size_t(a.body)].v) / 0.12f) : 0.f, shakes = a.a.mien == Mien::Shivering ? 1.f : smooth(0.34f, 0.20f, w);
    const float made = size * (0.86f * lerp(0.35f, 1.f, sat(e.blood)) * (1 - 0.2f * sat(m.starved())) + 0.45f * pace + 0.30f * shakes);      // W
    const float lost = 2.45e6f * N::dries(skin, site == PIT ? 0.85f : 0.5f, wind) * area * (0.35f * std::min(wet, 1.f) + 0.30f * m.phys[SWEAT]);
    const float shone = g * 1.3f * size;                            // 26 W go out before the bars; its front catches this much of them a hand's breadth away
    w = sat(w + dt * SWIFT * (made + shone - lets * (skin - room) - lost) / (0.045f * size * 1500) / 45);
    if (g > 0.1f) m.phys[CORTISOL] *= std::exp(-0.03f * g * dt);
    // whoever stands still gets its breath back, whoever sits down to rest much sooner; not in the cold, and not in pain
    if (pace < 0.15f && !a.held && will::stanceOf(a.will.now.deed) != will::Stance::Hostile) m.phys[FATIGUE] = std::max(0.f, m.phys[FATIGUE] - dt * (a.lying || (a.will.busy && a.will.now.deed == will::D_REST) ? 0.011f : 0.0035f) * smooth(0.10f, 0.42f, w) * (1 - 0.7f * m.painTotal()));
}
// What the straw, the fruit and a full bladder make possible.
void Stage::sweets(Actor& a, std::vector<Offer>& out) {
    if (site != HOME || a.e.dead) return;
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 f = foot(a), s = shoulder(a);
    const int hands = e.hands();
    auto offer = [&](Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0) { return propose(a, out, d, at, reach, value, who, thg, odds, risk); };
    Thing* nest = nestOf(a);
    if (nest) offer(D_NEST, phys.bodies[size_t(nest->body)].p, 0.034f, 0.45f + 0.35f * m.phys[CORTISOL], -1, nest->id);
    for (Thing& t : things) {
        if (t.held || t.holder >= 0 || t.body < 0 || !hands) continue;
        const vec3 p = phys.bodies[size_t(t.body)].p;
        if (way(s, p) > 0.9f) continue;
        if (t.kind == Thing::Mikan && a.belly < 0.95f) offer(D_FEAST, p, 0.036f, 1.2f - a.belly, -1, t.id);
        if (t.kind == Thing::Bale && t.owner != e.id && a.load < 0 && a.strawT <= 0) {
            Actor* o = t.owner >= 0 ? find(t.owner) : nullptr;
            const bool guarded = o && !o->e.dead && seen(*o, p);
            if (nest && m.trait[GREED] < 0.6f) continue;
            offer(D_BALE, p, 0.036f, o ? 0.35f + 0.4f * m.trait[GREED] : nest ? 0.5f : 1.1f, -1, t.id, guarded ? chance(a, *o) : 1, guarded ? 0.4f : 0.1f);
        }
    }
    if (a.bladder > 0.40f && a.urge >= 0 && e.organs.feelsBelow() > 0.3f && e.organs.works(anat::O_URETHRA) > 0.4f) offer(D_PEE, a.bladder > 0.9f ? f : abroadFrom(a, f), 0.03f, a.bladder);
    // ---- cold, and there is something warm: to its place before the bars, each beside the others
    if (stove > 0.3f && m.phys[WARMTH] < 0.52f) {
        const float side = 0.030f * (float(e.id % 7) - 3);
        vec3 at = stoveP + stoveN * (0.090f + 0.012f * float(e.id % 3)) + normalize(cross(vec3{0, 1, 0}, stoveN)) * side;
        at.y = f.y;
        if (std::fabs(stoveP.y - f.y) < 0.05f) offer(D_WARM, at, 0.024f, sat(1.9f * (0.62f - m.phys[WARMTH])));
    }
    // ---- held out to it, and not given
    if (hand_.there && hand_.holding)
        if (Thing* t = thing(hand_.holding); t && t->kind == Thing::Mikan && length(hand_.p - s) < 0.17f && hands) {
            a.wants_ += 0.3f;
            a.regard = hand_.p, a.regardT = 0.6f;
            if (!a.will.busy && a.order.left <= 0.05f) act(a, m.trait[POLITE] > 0.5f ? Act::Supplicate : Act::Reach, hand_.p, 1.3f, 0.7f);
        }
    // ---- three against one: the others hold its arms
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->held || !hands || a.gang < 0 || o->gang != a.gang) continue;
        Actor* v = victimOf(*o);
        if (!v || v == &a || bond(a, v->e.id) > 0.2f || length(foot(*v) - f) > 0.35f) continue;
        const int side = v->grabT[0] <= 0 && v->e.arm[0].usable() ? 0 : v->grabT[1] <= 0 && v->e.arm[1].usable() ? 1 : -1;
        if (side >= 0) offer(D_HOLDARM, foot(*v), 0.04f, 0.8f, v->e.id, side, 0.9f, 0.1f);
    }
}

// True: it was one of these.
bool Stage::treat(Actor& a, Actor* o, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a);
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return travel(a, to, reach, dt, fx, h); };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    Thing* t = now.thing >= 0 && now.deed != D_HOLDARM ? thing(now.thing) : nullptr;
    switch (now.deed) {
        case D_BALE: {
            if (!t || t->held || (t->holder >= 0 && t->holder != e.id)) { a.load = -1, end(-0.4f); break; }
            const vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) {
                look(p);
                if (!go(p, 0.036f, 0.55f + 0.3f * m.trait[GREED])) break;
                if (Actor* k = t->owner >= 0 && t->owner != e.id ? find(t->owner) : nullptr; k && !k->e.dead) talk(a, Topic::BaleSteal, 0.45f, fx, k->e.id), baleGone(*t, e.id, p, fx);
                t->owner = -1, t->holder = e.id, a.load = t->id;
                // beside what it already has, or where it feels safe
                Thing* mine = nestOf(a);
                now.at = mine ? phys.bodies[size_t(mine->body)].p + vec3{0.03f, 0, 0} : a.turf.on ? a.turf.at : refuge(a, f);
                now.at.y = f.y, fx.play(Snd::Straw, p, 0.35f, 0.9f), next();
                break;
            }
            if (a.load != t->id) { end(-0.3f); break; }
            if (!go(now.at, 0.030f, 0.32f) && w.t < 16) break;
            a.load = -1, t->holder = -1, t->owner = e.id;
            if (phys::Body& b = phys.bodies[size_t(t->body)]; true) b.held = false, b.mask = 1, b.wake();
            a.strawT = a.e.mind.why.pause(150, 420), a.turf.on = true, a.turf.at = f, a.turf.had = 0, a.turf.site = site;
            feel(a, S_BALE_GOT, 1, -1, p), talk(a, Topic::BaleJoy, 0.45f, fx), a.wear = Mien::Beam, a.wearT = 2.5f, act(a, Act::Hug, p, 1.1f, 2);
            end(1), queue(a, D_NEST, -1, t->id, true, p, 0.034f);
            break;
        }
        case D_NEST: {
            if (!t || t->owner != e.id || t->held || t->holder >= 0) { end(-0.2f); break; }
            const vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) { if (go(p, 0.034f, 0.25f)) next(a.e.mind.why.pause(9, 22)), fx.play(Snd::Straw, p, 0.28f, 1); break; }
            if (a.e.mind.why.builds(dt / 3.5f)) fx.play(Snd::Straw, p, 0.09f, rng.range(0.95f, 1.3f));          // it rustles whenever one turns over in it
            if (!a.lying && a.gait.kind == Gait::None && able(a) && w.t > 1 && w.t < 1.1f && a.e.mind.why.due(0.5f)) lower(a);
            if (a.order.left <= 0 && e.hands()) act(a, a.e.mind.why.due(0.5f) ? Act::HandsLap : a.e.mind.why.due(0.5f) ? Act::Hug : Act::HandOnChest, p, 0.8f, a.e.mind.why.pause(2, 4));
            m.phys[CORTISOL] *= std::exp(-0.10f * dt), m.phys[FATIGUE] = std::max(0.f, m.phys[FATIGUE] - 0.03f * dt), m.emo[FEAR] *= std::exp(-0.12f * dt), m.emo[DISTRESS] *= std::exp(-0.12f * dt);
            if (a.e.mind.why.builds(dt / 4)) feel(a, S_NEST, 0.7f, -1, p);
            if (a.e.mind.why.builds(dt / 14)) talk(a, a.e.mind.why.due(0.6f) ? Topic::BaleJoy : Topic::BaleMine, 0.25f, fx);
            if (w.t > a.span) befalls(a, says::Tide::Nest, 0.4f, 0.2f), end(0.6f);
            break;
        }
        case D_WARM: {                                                // hands held out to the bars, then rubbed, then in the lap; it stays till it is warm through
            if (stove < 0.15f) { end(-0.1f); break; }
            if (w.step == 0) { if (go(now.at, 0.026f, 0.3f)) next(10 + 45 * sat(0.8f - m.phys[WARMTH])); break; }
            look(stoveP + vec3{0, 0.03f, 0}, 0.5f);
            if (a.order.left <= 0 && e.hands()) act(a, m.phys[WARMTH] < 0.4f ? (int(w.t / 4) & 1 ? Act::RubHands : Act::HugSelf) : m.phys[WARMTH] < 0.62f ? Act::PalmsOut : Act::HandsLap, stoveP, 0.9f, 3.5f);
            m.add(JOY, 0.03f * dt), m.add(RELIEF, 0.05f * dt), m.emo[LONELY] *= std::exp(-0.03f * dt);
            for (auto& k : actors) if (k.get() != &a && !k->e.dead && k->will.busy && k->will.now.deed == D_WARM && length(foot(*k) - f) < 0.12f) closer(a, *k, 0.0015f * dt);      // side by side in the warmth
            if (m.phys[WARMTH] > 0.74f || w.t > a.span) end(0.6f);
            break;
        }
        case D_FEAST: {
            if (!t || t->held || (t->holder >= 0 && t->holder != e.id)) { end(-0.3f); break; }
            vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) {
                look(p);
                if (a.e.mind.why.builds(dt * 0.3f)) talk(a, Topic::MikanWant, 0.45f, fx);
                if (!go(p, 0.036f, 0.6f + 0.35f * m.trait[GREED])) break;
                if (a.item < 0) t->holder = e.id, t->side = e.arm[0].usable() ? 0 : 1, a.item = t->id;
                next(a.e.mind.why.pause(2.4f, 3.6f));
                break;
            }
            a.a.chew = std::max(a.a.chew, 0.4f), act(a, Act::Eat, restToWorld(a, {0, 47, 10}), 1.2f, 0.4f);
            if (a.e.mind.why.builds(dt * 2.2f)) fx.play(rng.chance(0.6f) ? Snd::Juice : Snd::Munch, s, 0.16f, rng.range(1.2f, 1.6f));
            if (a.e.mind.why.builds(dt * 3)) fluids.spray(restToWorld(a, {0, 45, 9}), {0, 0.2f, 0.3f}, 0.25f, 0.8f, 2, 0.0007f, 1, JUICE);
            if (w.t < a.span) break;
            a.item = a.item == t->id ? -1 : a.item, remove(*this, now.thing);
            a.belly = std::min(a.belly + 0.16f, 1.3f), a.bladder = sat(a.bladder + 0.06f);
            feel(a, S_ATE_MIKAN, 1), eatenWhite[e.id] += 0.4f, a.gas += 0.12f;
            m.phys[CORTISOL] *= 0.6f, m.phys[FATIGUE] *= 0.7f, m.emo[FEAR] *= 0.6f, m.emo[DISTRESS] *= 0.6f, m.emo[SADNESS] *= 0.6f, m.emo[DESPAIR] *= 0.8f;
            a.wear = a.belly > 0.85f ? Mien::Relieved : Mien::Beam, a.wearT = 2.5f;
            talk(a, a.belly > 0.85f ? Topic::MikanFull : Topic::MikanJoy, 0.45f, fx);
            end(1), w.tired[D_FEAST] = a.belly > 0.6f + 0.4f * m.trait[GREED] ? 0.9f : 0;
            break;
        }
        case D_PEE: {
            if (w.step == 0) {
                if (w.t < dt * 1.5f) talk(a, Topic::PeeNeed, 0.35f, fx);
                if (!go(now.at, now.reach, 0.35f + 0.5f * a.bladder) && w.t < 12) break;
                next(2 + 2 * a.bladder);
                break;
            }
            // the hem lifted a little; it comes out of a small hole underneath
            if (w.t < dt * 1.5f) happen(Happening::Pee, e.id, f), puddles++;
            const vec3 hem = restToWorld(a, {0, 6, 10});
            Actor* near = nullptr;
            const bool peep = among(a, 0.13f, &near) && seen(*near, s);
            if (e.hands()) act(a, Act::HoldSleeve, hem, 0.9f, 0.3f), a.order.lean = {-0.10f, 0.03f * std::sin(w.t * 2.3f), 0};
            if (!e.naked()) e.sleeve.shift = approach(e.sleeve.shift, w.t < a.span - 0.4f ? 4.f : 0.f, 6, dt);
            if (peep && m.trait[SHAMEFUL] > 0.45f) {               // somebody is watching
                if (a.e.mind.why.builds(dt * 0.6f)) saying(a, Move::Wind, says::Wind::DontLook, 0.5f, fx, near->e.id), a.regard = restToWorld(*near, {0, 55, 8}), a.regardT = 1.2f, a.wear = Mien::Indignant, a.wearT = 1.4f;
                if (near->e.mind.trait[POLITE] > 0.5f) near->regard = shoulder(*near) + (shoulder(*near) - s), near->regardT = 1.5f;
            } else if (a.wearT <= 0) look(a.e.mind.why.due(0.5f) ? f - vec3{0, 0.02f, 0} : s + vec3{0, 0.08f, 0.02f}), a.wear = w.t > 0.8f ? Mien::Relieved : Mien::HeldBreath, a.wearT = 1.2f;
            if (w.t < a.span - 0.5f) {
                // strong at first, then less, then a few last drops
                const float flow = smooth(0, 0.25f, w.t) * (0.25f + 0.75f * sat(a.bladder * 1.4f)) * (w.t > a.span - 1.3f ? 0.5f + 0.5f * std::sin(w.t * 14) : 1.f);
                makeWater(a, flow, dt, fx), a.bladder = std::max(0.f, a.bladder - dt * 0.30f);
            }
            if (w.t < a.span) break;
            // that shudder afterwards
            fx.play(Snd::PeeDrip, f, 0.16f, 1.1f), fx.play(Snd::Shiver, s, 0.10f, 1.4f);
            if (e.hands()) act(a, Act::HugSelf, s, 1.2f, 0.9f);
            a.a.wiggle = 1, a.wear = Mien::Relieved, a.wearT = 2.4f;
            a.bladder = 0, e.sleeve.shift = std::min(e.sleeve.shift, 0.f), m.add(RELIEF, 0.3f);
            if (!saying(a, Move::Wind, says::Wind::Relief, 0.35f, fx)) talk(a, Topic::PeeDone, 0.3f, fx);
            end(0.7f);
            break;
        }
        case D_HOLDARM: {
            const int side = now.thing & 1;
            Actor* boss = nullptr;
            for (auto& k : actors) if (k.get() != &a && victimOf(*k) == o && k->gang == a.gang) boss = k.get();
            if (!o->e.arm[size_t(side)].usable() || (!boss && w.step > 0 && w.t > 1.5f)) { end(0.4f); break; }
            const vec3 at = restToWorld(*o, {side ? -30.f : 30.f, 0, 2}), hand = o->arms[side].w;
            if (w.step == 0) { if (go(vec3{at.x, f.y, at.z}, 0.024f, 0.8f) || length(hand - s) < 0.030f) next(), talk(a, Topic::HoldHim, 0.45f, fx); else if (w.t > 6) end(-0.3f); break; }
            if (length(hand - s) > 0.075f) { w.step = 0, w.t = 0; break; }
            a.order = {Act::Grip, hand, 1.45f, 0.25f, hand, true}, a.order.lean = {-0.12f + 0.05f * std::sin(w.t * 11), 0, 0}, look(restToWorld(*o, {0, 55, 8}));
            if (o->grabT[side] <= 0) feel(*o, S_HELD_FAST, 1, e.id, hand, side ? P_ARM_R : P_ARM_L), talk(*o, Topic::Unhand, 0.7f, fx);
            o->grabT[side] = 0.3f, m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.02f * dt);
            // now and then one tears itself loose
            if (a.e.mind.why.builds(dt * 0.10f * std::max(0.1f, might(*o) * 3 - might(a)))) knock(a, normalize(s - hand + vec3{0, 0.01f, 0}) * 0.005f, s, 0.5f), o->grabT[side] = 0, end(-0.6f);
            else if (w.t > 9) end(0.7f);
            break;
        }
        case D_HAULOFF: {                                             // off with it, to where nobody disturbs them
            if (o->body < 0 || o->e.dead) { end(0); break; }
            const vec3 v = foot(*o);
            if (w.step == 0) {
                if (!go(v, 0.040f, 0.55f)) break;
                talk(a, Topic::HaulOff, 0.5f, fx);
                const TankPlan& tp = planAt(f);
                now.at = tp.rooms && storeyOf(f) == tp.floors - 1 ? tp.roomAt(cage.owner[1] == e.id || v.x > tp.x0 ? 2 : 1) : a.turf.on && storeyOf(a.turf.at) == storeyOf(f) ? a.turf.at : refuge(a, eye);
                now.at.y = f.y, next(16);
                break;
            }
            const float gap = flat(v - f);
            if (gap > 0.10f) { if (w.t > a.span) end(-0.3f); else w.step = 0; break; }
            const vec3 d = now.at - v;
            if (flat(d) < 0.04f || w.t > a.span) {                    // here it goes on
                end(0.8f);
                if (e.hands()) queue(a, m.trait[CRUEL] > 0.7f && !o->e.naked() ? D_HUMILIATE : D_BULLY, o->e.id, -1, true, v, 0.034f);
                break;
            }
            act(a, Act::Grip, restToWorld(*o, {0, 52, 0}), 1.4f, 0.3f), a.order.lean = {-0.25f, 0, 0}, look(now.at);
            if (gap < 0.054f) go(f + normalize(vec3{d.x, 1e-4f, d.z}) * 0.05f, 0.008f, 0.3f);
            phys::Body& q = phys.bodies[size_t(o->body)];
            const vec3 want = normalize(vec3{f.x - q.p.x, 0, f.z - q.p.z} + vec3{1e-5f, 0, 0}) * clampf((gap - 0.034f) * 6, 0, 0.070f);
            tug(*o, want, dt);
            if (!o->e.mind.out() && o->order.left <= 0.05f && o->e.hands()) act(*o, a.e.mind.why.due(0.5f) ? Act::ClawFloor : Act::PushAway, s, 1.4f, 0.8f), o->think = std::max(o->think, 0.6f);
            if (a.e.mind.why.builds(dt * 0.35f)) talk(*o, Topic::Unhand, 0.7f, fx);
            if (a.e.mind.why.builds(dt * 0.8f)) fx.play(Snd::Rub, v, 0.16f, 0.8f);
            // a trail on the floor, if it bleeds
            if (o->e.bleeding() > 0.05f && a.e.mind.why.builds(dt * 14)) fluids.shed(o->e.id, v, {0, 1, 0}, 0.006f, 0.006f, 0, {0.05f, 0, 0.01f, 0});
            break;
        }
        default: return false;
    }
    return true;
}

// ----------------------------------------------------------------------------------------------- every moment of it
void Stage::cosy(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    a.belly = std::max(0.f, a.belly - dt / 420), a.strawT = std::max(0.f, a.strawT - dt);
    for (float& g : a.grabT) g = std::max(0.f, g - dt);
    if (a.load >= 0) if (Thing* t = thing(a.load); !t || t->holder != e.id || a.held || e.dead || !a.will.busy || a.will.now.deed != D_BALE) {
        if (t && t->holder == e.id) { t->holder = -1; if (t->body >= 0) phys.bodies[size_t(t->body)].held = false, phys.bodies[size_t(t->body)].mask = 1; }
        a.load = -1;
    }
    if (e.dead) return;
    ties(a, dt, fx);
    if (a.spill > 0) spew(a, a.spill, fx), a.spill = 0;
    if (a.wants_ > 0) {                                               // it was so near
        const Thing* t = hand_.there && hand_.holding ? thing(hand_.holding) : nullptr;
        const bool there = t && t->kind == Thing::Mikan;
        if (there && length(hand_.p - shoulder(a)) < 0.17f) { if (a.speaking <= 0 && a.e.mind.why.builds(dt * 0.35f)) say(a, Topic::MikanWant, 0.5f, fx); }
        else if (a.wants_ > 1.2f) mikanGone(a, there ? hand_.p : eye, fx);
        else a.wants_ = std::max(0.f, a.wants_ - dt);
    }
    if (a.grabT[0] > 0 && a.grabT[1] > 0 && !m.out()) {               // both arms held: it can only throw itself about
        a.will.drop(), a.think = std::max(a.think, 0.3f);
        if (phys::Body& b = phys.bodies[size_t(a.body)]; a.e.mind.why.builds(dt * 6)) b.wake(), b.w += rotate(b.q, a.e.mind.why.dir()) * a.e.mind.why.range(0.6f, 2);
        if (a.wearT <= 0) a.wear = a.e.mind.why.due(0.5f) ? Mien::Teeth : Mien::Terror, a.wearT = 1;
    }
    if (inPod(foot(a)) && !a.held && podRough < 0.25f) {              // nobody can get at it in here
        m.phys[CORTISOL] *= std::exp(-0.05f * dt), m.need[N_PRIVACY] *= std::exp(-0.3f * dt), m.need[N_SAFETY] *= std::exp(-0.2f * dt);
        if (a.e.mind.why.builds(dt / 9)) feel(a, S_NEST, 0.4f);
        if (podRough < 0.05f && podUpright() && a.e.mind.why.builds(dt / 40)) talk(a, Topic::PodJoy, 0.3f, fx);
        for (auto& o : actors) if (o.get() != &a && !o->e.dead && inPod(foot(*o)) && o->e.mind.why.builds(dt / 8)) closer(a, *o, 0.02f);
    }
    a.kinT = std::max(0.f, a.kinT - dt);
    a.burn = std::max(0.f, a.burn - dt / 900);
}

// ---------------------------------------------------------------------------------------------------- the heater
// The worst there is for rubber. It takes neither life nor consciousness, and that is what is bad about it.
void Stage::scorch(Actor& a, float heat, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead) return;
    a.burn = sat(a.burn + heat * dt / 150);
    m.swoon = 0, m.torment = std::min(m.torment, 0.5f), m.phys[AWAKE] = std::max(m.phys[AWAKE], 0.92f), a.dying = 0, e.blood = std::max(e.blood, 0.62f), m.phys[SHOCK] = std::min(m.phys[SHOCK], 0.4f);
    if (heat < 0.12f) return;
    m.phys[SWEAT] = sat(m.phys[SWEAT] + 0.5f * dt), m.phys[WARMTH] = 1;
    if (a.e.mind.why.builds(dt * 1.1f * heat)) fx.play(Snd::Sizzle, shoulder(a), 0.20f * heat, rng.range(0.85f, 1.1f));
    if ((a.burnT -= dt) <= 0) a.burnT = a.e.mind.why.pause(0.7f, 1.3f), feel(a, S_BURN, 0.55f + 0.45f * heat, -1, shoulder(a), a.e.mind.why.due(0.6f) ? P_BACK : P_BASE);
    a.burnWay -= dt;
    if (a.burnWay <= 0) {                                             // no two moments of it look alike
        static const Mien FACE[] = {Mien::Scream, Mien::Howl, Mien::AgonyShut, Mien::AgonyWide, Mien::Contorted, Mien::Teeth, Mien::Groan, Mien::HeldBreath, Mien::Grimace, Mien::Begging, Mien::Despair, Mien::Weeping, Mien::Horror, Mien::Panic, Mien::Hollow, Mien::Choking, Mien::OneEye, Mien::Ouch, Mien::Terror, Mien::RolledEyes, Mien::Shivering, Mien::Furious, Mien::Roar, Mien::Cower};
        static const Act WAY[] = {Act::Flail, Act::ClawHead, Act::ReachNothing, Act::Convulse, Act::ArmsToHeaven, Act::FrozenHands, Act::Supplicate, Act::PushAway, Act::DragCheeks, Act::BiteFingers, Act::ShakeFist, Act::ClutchThroat, Act::ArmOverBrow, Act::ShakeHand, Act::Beg, Act::CoverEyes, Act::HugSelf, Act::ClaspOverhead, Act::RubSpot, Act::Rigid, Act::WipeBrow, Act::GripBelly};
        a.burnWay = a.e.mind.why.range(0.8f, 2.1f);
        a.wear = FACE[a.e.mind.why.turn(int(std::size(FACE)))], a.wearT = a.burnWay + 0.2f;
        if (e.hands()) act(a, WAY[a.e.mind.why.turn(int(std::size(WAY)))], a.e.mind.why.due(0.5f) ? eye : shoulder(a) + a.e.mind.why.dir() * 0.05f, 1.5f, a.burnWay);
        a.order.lean = {a.e.mind.why.range(-0.1f, 0.35f), a.e.mind.why.range(-0.25f, 0.25f), a.e.mind.why.range(-0.3f, 0.3f)};
        // whom it trusts it calls by name
        if (a.speaking <= 0.1f) {
            Actor* pal = dearest(a, 0.10f);
            const float k = a.e.mind.why.range(0, 1);
            if (pal && k < 0.30f) call(a, pal->e.id, Topic::HotHelp, 1, fx, pal->e.id), feel(*pal, S_SCREAM, 1, e.id, shoulder(a)), pal->regard = shoulder(a), pal->regardT = 3;
            else if (k < 0.62f) say(a, Topic::Hot, 1.1f, fx);
            else if (k < 0.85f) say(a, Topic::HotBeg, 0.9f, fx);
            else cry(a, Voice::Scream, 1.1f, fx);
        }
        for (auto& up : actors) {
            Actor& o = *up;
            if (&o == &a || o.e.dead || o.held || !o.e.mind.why.due(0.12f)) continue;
            feel(o, S_SEE_TORN, 0.5f, e.id, shoulder(a)), o.regard = shoulder(a), o.regardT = 2.5f;
            const bool care = bond(o, e.id) > 0.15f || o.e.mind.trait[EMPATHY] + o.e.mind.social > 0.8f;
            if (care) { talk(o, Topic::HotSee, 0.6f, fx); if (o.e.hands() && storeyOf(foot(o)) >= 0) queue(o, D_WALL, -1, -1, true, {foot(o).x, foot(o).y, planAt(foot(o)).d / 2}, 0.034f); }
        }
    }
    // the surface goes brown and glossy, and sweats
    if (a.tile < 0) a.tile = tiles->take(e.id, fx);
    if (a.tile >= 0 && a.e.mind.why.builds(dt * 1.1f * heat)) {
        const bool back = a.e.mind.why.due(0.7f);
        fluids.onBody(a.tile, {a.e.mind.why.range(-13, 13), a.e.mind.why.range(4, 60), back ? -8.f : 8.f}, {0, 0, back ? -1.f : 1.f}, a.e.mind.why.range(2.5f, 5), 2, {0, 0.10f, 0.05f, back ? 0.16f : 0.05f}, a.e.mind.why.range(0, 6));
    }
    if (a.e.mind.why.builds(dt * 2.5f * heat)) fluids.emit(restToWorld(a, {a.e.mind.why.range(-14, 14), a.e.mind.why.range(10, 60), 9}), {0, -0.05f, 0.05f}, 0.0006f, 1, e.id);
    if (a.e.mind.why.builds(dt * 0.5f * heat)) fx.play(Snd::Steam, shoulder(a), 0.14f, rng.range(1.5f, 1.9f));
}

// ---------------------------------------------------------------------------------------------------- the seven steps
// Whether two of them, looking at both sides, have nothing between them that a family could not bear.
bool Stage::whole(const Actor& a, const Actor& o) const {
    const Relation *r = a.e.mind.knows(o.e.id), *q = o.e.mind.knows(a.e.id);
    if (!r || !q || !r->named || !q->named) return false;
    return r->like > 0.5f && q->like > 0.5f && r->fear < 0.25f && q->fear < 0.25f && r->owes <= 0.05f && q->owes <= 0.05f && a.vow != o.e.id && o.vow != a.e.id;
}
void Stage::rise(Actor& a, Actor& o, Fx& fx) {
    const Tie t = a.e.mind.tie(o.e.id);
    a.kinT = o.kinT = 5;
    if (t < Tie::Family) return;
    a.e.mind.relation(o.e.id).kin = o.e.mind.relation(a.e.id).kin = true;
    a.mate = o.e.id, o.mate = a.e.id;
    call(a, o.e.id, Topic::Family, 0.45f, fx, o.e.id), feel(a, S_FAMILY, 1, o.e.id), feel(o, S_FAMILY, 1, a.e.id);
    if (a.e.hands()) queue(a, D_HUG, o.e.id, -1, true, foot(o), 0.034f);
}
void Stage::ties(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    if ((a.tieT -= dt) > 0) return;
    a.tieT += 2;
    const float days = 2 / rules::TRUST_DAY;
    for (size_t i = 0; i < m.relations.size(); i++) {
        Actor* o = find(m.relations[i].id);
        if (!o || o->e.dead) continue;
        Relation& r = m.relations[i];
        Relation& q = o->e.mind.relation(a.e.id);
        if (way(foot(a), foot(*o)) < 0.25f && r.like > 0 && r.trust.pts < rules::TRUST_AT[3]) r.trust.gain(0.02f);       // simply being around each other
        // the higher steps are taken together or not at all
        const bool ok = whole(a, *o) && q.trust.pts >= 0.75f * rules::TRUST_AT[5];
        const Tie was = r.trust.tie;
        if (r.trust.settle(days, ok) && r.trust.tie >= Tie::Family) {
            q.trust.tie = std::max(q.trust.tie, r.trust.tie), q.trust.held = 0;
            rise(a, *o, fx);
        } else if (was >= Tie::Family && r.trust.tie < Tie::Family) r.kin = q.kin = false, q.trust.tie = std::min(q.trust.tie, Tie::Best);
        else if (r.trust.tie > was && r.trust.tie >= Tie::Friend) a.kinT = 3;
    }
    m.hand.settle(days, m.trust > 0.55f && m.belief[B_HAND_CRUEL] < 0.35f);
}
void Stage::tiesNight() {
    for (auto& a : actors) {
        if (a->e.dead) continue;
        for (Relation& r : a->e.mind.relations)
            if (Actor* o = find(r.id); o && !o->e.dead) {
                if (r.like > 0.1f && r.trust.pts < rules::TRUST_AT[3]) r.trust.gain(4);
                const bool ok = whole(*a, *o) && o->e.mind.relation(a->e.id).trust.pts >= 0.75f * rules::TRUST_AT[5];
                if (ok && r.trust.pts >= rules::TRUST_AT[5]) r.trust.held += 0.9f;                        // the step itself is taken awake
            }
        Mind& m = a->e.mind;
        if (m.trust > 0.55f && m.hand.pts >= rules::TRUST_AT[5]) m.hand.held += 0.9f;
    }
}
