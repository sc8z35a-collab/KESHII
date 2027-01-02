// What lives in the works and eats what lives there: a giant spider, rats, a stray cat, venomous ants, earthworms; and at home the spider.
// They come when they are hungry. Whoever has been seen by one is hunted until it has shaken it off altogether: hidden, or long enough out
// of sight. Then it is held, bitten, dragged off, and eaten slowly in the nest, by all of them. The others are not a crowd that looks on:
// each decides whether to stand by it, and says so; and when it is stronger than all of them they let go, one after the other.
// Nothing here is drawn by lot: hunger, sight, strength and what they are to each other decide.
#include "game/stage.h"
#include "game/rules.h"

using namespace mind;
using namespace will;
using life::Beast;
namespace T_ = says::Tide;
namespace A_ = says::Alarm;
namespace S_ = says::Stand;
namespace P_ = says::Prey;

namespace {
// kind in the table of fauna.cpp; how far it sees, how it creeps and how it runs (m/s); strength in erasers; mm it bites out; s until it is hungry again; its young
struct Pred { int kind; float sees, creep, rush, power, bite, every; int young; bool small, venom; int alarm; };
constexpr Pred PRED[] = {
    {Stage::GIANT, 1.10f, .10f, .30f, 5.0f, 3.4f, 1900, 3, false, true, A_::Spider},
    {Stage::RAT, 0.90f, .12f, .36f, 3.4f, 3.0f, 1500, 3, false, false, A_::Rat},
    {Stage::CAT, 1.60f, .16f, .75f, 9.0f, 4.6f, 3000, 2, false, false, A_::Cat},
    {Stage::VENOM, 0.45f, .030f, .055f, 0.55f, 1.2f, 1200, 0, true, true, A_::Ant},
    {Stage::WORM, 0.30f, .010f, .022f, 0.95f, 1.6f, 1500, 0, true, false, A_::Worm},
    {Stage::HOUSE, 0.70f, .07f, .22f, 2.2f, 2.2f, 1800, 2, false, true, A_::Spider},
};
const Pred& pred(int kind) { for (const Pred& p : PRED) if (p.kind == kind) return p; return PRED[0]; }
// The way between the floor below and where the erasers are: one place where they climb.
struct Rim { float low, high; vec3 at, out; };
const Rim& rim(int s) {
    static const Rim R[3] = {{-0.86f, 0, {-0.90f, 0, -0.16f}, {-1, 0, 0}}, {-0.58f, 0.07f, {0.22f, 0, 0.25f}, {0, 0, 1}}, {-0.845f, -0.125f, {-0.75f, 0, -0.30f}, {-1, 0, 0}}};
    return R[s];
}
float off(const Rim& r, vec3 p) { return dot(vec3{p.x - r.at.x, 0, p.z - r.at.z}, r.out); }      // > 0: outside, down there
float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
float wrapPi(float a) { return std::remainder(a, 2 * PI); }
}  // namespace

vec3 Stage::denOf(const Beast& b) const {
    const Rim& r = rim(site);
    const vec3 side{-r.out.z, 0, r.out.x};
    vec3 p = r.at + r.out * (0.34f + 0.09f * float(b.kind % 4)) + side * (0.22f * float(b.kind % 5) - 0.44f);
    p.y = r.low;
    const float g = phys.cast(p + vec3{0, 0.35f, 0}, {0, -1, 0}, 0.6f, [](int) { return true; });
    if (g >= 0) p.y += 0.35f - g;
    return p;
}
Beast* Stage::hunter(int id) { for (Beast& b : hunters) if (b.id == id) return &b; return nullptr; }
void Stage::huntersBorn() {
    auto add = [&](int kind, int n) {
        for (int i = 0; i < n; i++) {
            Beast b;
            b.kind = uint8_t(kind), b.id = 100000 + ++beastId_, b.family = kind, b.age = 12, b.size = 0.92f + 0.16f * why.lean(uint32_t(beastId_ * 37)), b.state = Beast::Brood;
            b.p = b.to = denOf(b) + vec3{0.03f * float(i), 0, 0.05f * float(i)}, b.fed = 0.55f + 0.4f * why.lean(uint32_t(beastId_ * 91 + day)), b.yaw = why.lean(uint32_t(beastId_)) * 2 * PI;
            const int me = b.id;
            hunters.push_back(b);
            for (int y = 0; y < (i ? 0 : pred(kind).young); y++) {
                Beast c = b;
                c.id = 100000 + ++beastId_, c.parent = me, c.size = 0.30f + 0.12f * why.lean(uint32_t(beastId_ * 53)), c.age = 1, c.p = c.to = b.p + vec3{0.05f * std::sin(2.1f * float(y)), 0, 0.05f * std::cos(2.1f * float(y))};
                hunters.push_back(c);
            }
        }
    };
    if (site == FACTORY) add(GIANT, 1), add(RAT, 2), add(CAT, 1), add(VENOM, 5), add(WORM, 2);
    if (site == PIT) add(GIANT, 1), add(RAT, 1), add(VENOM, 4), add(WORM, 2);
    if (site == HOME) add(HOUSE, 1);
}
// One stretch of its way: over the floor as it is, and up or down at the one place where that can be climbed. True: it is there.
bool Stage::prowls(Beast& b, vec3 to, float speed, float dt) {
    const Rim& r = rim(site);
    const bool up = off(r, b.p) < 0, wants = off(r, to) < 0;
    vec3 goal = to;
    if (up != wants || b.node) {
        const vec3 wall = r.at + r.out * 0.025f;
        const float top = r.high, h = wants ? top : r.low;
        if (!b.node) {
            goal = {wall.x, b.p.y, wall.z};
            if (flat(goal - b.p) < 0.03f + speed * dt) b.node = 1;
        } else {                                                  // on the wall
            b.p.x = approach(b.p.x, wall.x, 12, dt), b.p.z = approach(b.p.z, wall.z, 12, dt);
            const float d = h - b.p.y, s = 0.6f * speed * dt;
            b.gait += s / std::max(0.05f, 0.35f * 0.2f * b.size), b.high = 0;
            if (std::fabs(d) > s) { b.p.y += sgn(d) * s; return false; }
            b.p = vec3{r.at.x, h, r.at.z} + r.out * (wants ? -0.03f : 0.06f), b.node = 0;
            return false;
        }
    }
    const vec3 d{goal.x - b.p.x, 0, goal.z - b.p.z};
    const float L = flat(d), s = std::min(L, speed * dt);
    if (L > 1e-4f) {
        b.yaw += wrapPi(std::atan2(d.x, d.z) - b.yaw) * std::min(1.f, dt * 7);
        b.p += d * (s / L), b.gait += s / std::max(0.02f, 0.35f * beastLen(b));
    }
    const float g = phys.cast(b.p + vec3{0, 0.12f, 0}, {0, -1, 0}, 0.5f, [](int) { return true; });
    if (g >= 0) b.p.y = approach(b.p.y, b.p.y + 0.12f - g, 16, dt);
    return L < 0.012f;
}
// Has it still got its eyes on it?
bool Stage::spots(const Beast& b, const Actor& a) const {
    if (a.held || a.hidden || a.place == AT_BOX || a.place == AT_HAND) return false;
    const vec3 p = shoulder(a), e = b.p + vec3{0, 0.02f + 0.25f * beastLen(b), 0}, d = p - e;
    const float L = length(d);
    if (L > pred(b.kind).sees * (1 - 0.35f * dark * float(b.kind == VENOM || b.kind == WORM))) return false;
    if (site == HOME && storeyOf(foot(a)) >= 0 && !cageAt(foot(a)).door) return false;      // behind glass
    if (site == HOME && inPod(boxOf(a).c)) return false;
    return L < 0.06f || phys.cast(e, d * (1 / L), L - 0.02f, [](int) { return true; }) < 0;
}
float Stage::strengthOf(const Beast& b) const { return pred(b.kind).power * b.size * (0.25f + 0.75f * b.life); }
int Stage::beastWord(int kind) { return pred(kind).alarm; }

// Stand by it, or run, or say that it is not worth it: that is decided by what they are to each other and by what they are up against.
void Stage::takesStand(Actor& o, Beast& b, Actor* prey, Fx& fx) {
    o.perilT = 3;                                                // nothing else counts now
    if (o.standT > 0) return;
    o.standT = 2.5f, aside(o);                                   // whatever they were talking about has to wait
    const Mind& m = o.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const float P = strengthOf(b);
    float F = 0.8f * might(o);
    int with = 0;
    for (auto& k : actors) if (k.get() != &o && k->will.busy && k->will.now.deed == D_FEND && k->will.now.thing == b.id) F += might(*k), with++;
    const float love = prey ? bond(o, prey->e.id) + 0.5f * std::max(0.f, m.knows(prey->e.id) ? m.knows(prey->e.id)->like : 0.f) : 0;
    const bool ours = prey && ((o.gang >= 0 && o.gang == prey->gang) || (communeOf(o.e.id) && communeOf(o.e.id) == communeOf(prey->e.id)));
    const Thing* t = o.item >= 0 ? thing(o.item) : nullptr;
    const bool armed = t && (t->sharp() || t->kind == Thing::Gun), fought = o.will.busy && o.will.now.deed == D_FEND;
    const float courage = 0.55f * T(BRAVADO) + 0.35f * T(LOYAL) + 0.9f * love + (ours ? 0.25f + 0.2f * m.social : 0.f) + 0.3f * m.emo[RAGE] + (armed ? 0.2f : 0.f) + (fought ? 0.15f : 0.f)
                        - 0.6f * T(COWARD) - 0.35f * m.emo[FEAR] - 0.3f * T(SELFISH) - 0.4f * m.painTotal();
    const float lost = sat((P - F) / P), w = courage - 0.75f * lost;
    o.regard = b.p, o.regardT = 1.5f, uproar = std::max(uproar, 4.f), heartbeat(o, 0);
    if (w > 0.10f && o.e.hands() && !rooted(o)) {
        if (!fought) {
            const int line = with ? love > 0.4f && prey && prey->bind == 3 ? S_::Pull : S_::Eyes : armed ? S_::Together : ours ? S_::Together : S_::Shield;
            o.will.drop(), queue(o, D_FEND, prey ? prey->e.id : -1, b.id, true, b.p, 0.05f), o.think = 0, stood_++;
            speaks(o, {Move::Stand, line}, prey ? prey->e.id : -1, 0.85f, fx);
        }
        return;
    }
    if (fought || (prey && prey->bind == 3 && (love > 0.05f || ours))) {      // it gives him up. How it says so is its character
        const int line = love > 0.35f ? S_::Forgive : T(SELFISH) > 0.6f && T(EMPATHY) < 0.45f ? S_::NotNeeded : T(CLEVER) > 0.6f && love < 0.15f ? S_::CutOff : lost > 0.45f ? S_::TooStrong : T(COWARD) > 0.5f ? S_::Retreat : S_::NoSave;
        if (o.fled != b.id) {
            o.fled = b.id, abandoned_++, speaks(o, {Move::Stand, line}, prey ? prey->e.id : -1, 0.8f, fx), befalls(o, T_::Fled, 0.55f, 0);
            if (love > 0.3f) o.guilt = 1, o.e.mind.add(SHAME, 0.5f);
            if (prey && !prey->e.dead && prey->e.sees() && length(foot(*prey) - foot(o)) < 0.8f) {
                Relation& r = prey->e.mind.relation(o.e.id);
                r.like = std::max(-1.f, r.like - 0.35f - 0.3f * love), r.bond *= 0.6f, prey->e.mind.feel(S_BETRAYED, 0.6f + 0.4f * love, o.e.id), prey->shouted = o.e.id;
                if (!knownTiding(*prey, T_::LeftBehind, prey->e.id, 1)) tide(*prey, T_::LeftBehind, prey->e.id, foot(*prey), 0.9f);
            }
        }
    }
    if (!rooted(o) && !(o.will.busy && o.will.now.deed == D_FLEE)) o.will.drop(), queue(o, D_FLEE, -1, -1, true, refuge(o, b.p), 0.03f), o.think = 0;
}
// "There it is!": the first who sees it shouts, and whoever hears it knows.
void Stage::raises(Beast& b, Actor* prey, Fx& fx) {
    const Pred& k = pred(b.kind);
    Actor* first = nullptr;
    for (auto& a : actors) {
        if (a->e.dead || a->held || a->e.mind.out() || a->will.nap > 0 || a->e.mind.phys[AWAKE] < 0.35f || length(shoulder(*a) - b.p) > 0.8f || !seen(*a, b.p + vec3{0, 0.02f, 0})) continue;
        if (!first || a.get() == prey || a->e.mind.trait[TALKATIVE] > first->e.mind.trait[TALKATIVE]) first = a.get();
    }
    if (!first) return;
    b.scare = 8, uproar = 6;
    first->e.mind.add(FEAR, 0.5f), heartbeat(*first, 0);
    speaks(*first, {Move::Alarm, k.alarm}, -1, 0.95f, fx), alarms_++;
    for (auto& a : actors) {
        if (a->e.dead || a->held || length(shoulder(*a) - shoulder(*first)) > 0.9f || a->e.mind.out() || a->e.organs.hears() < 0.2f) continue;
        a->e.mind.add(FEAR, (k.small ? 0.18f : 0.5f) * (0.4f + 0.8f * a->e.mind.trait[COWARD])), a->e.mind.phys[ADRENALINE] = sat(a->e.mind.phys[ADRENALINE] + 0.4f);
        sighted(*a, beastEvent(b.kind, 2), b.p, 0.55f);
        if (rouses(*a) && a->talking >= 0) for (Convo& c : convos_) if (c.who[0] == a->e.id || c.who[1] == a->e.id) shelve(c), part(c, 0);
        if (a.get() != prey && rouses(*a)) takesStand(*a, b, prey, fx);
    }
    if (prey && rouses(*prey) && !rooted(*prey) && !(prey->will.busy && prey->will.now.deed == D_FLEE)) prey->will.drop(), queue(*prey, D_FLEE, -1, -1, true, refuge(*prey, b.p), 0.03f), prey->think = 0;
}
void Stage::grips(Beast& b, Actor& a, Fx& fx) {
    const Pred& k = pred(b.kind);
    a.pinned = true, a.bind = 3, a.pinT = 0, a.jaws = b.id, a.lying = false, a.slot = -1, a.freed = 0;
    if (a.place == AT_BELT || a.place == AT_TABLE) a.place = AT_LOOSE;
    stopGait(a), a.will.drop(), letGo(a);
    b.state = Beast::Seize, b.hold = 0, b.bite = 0.4f, b.prey = a.e.id;
    attacks_[b.kind]++;
    if (!a.e.dead) befalls(a, beastEvent(b.kind, 0), 0.9f, 1.2f), cry(a, Voice::Scream, 1, fx), a.e.mind.add(PANIC, 0.7f);
    bites(b, a, k.bite, fx);
}
void Stage::looses(Actor& a) {
    if (a.bind != 3) return;
    a.pinned = false, a.bind = 0, a.jaws = -1, a.shouted = -1;
    if (a.body >= 0) { phys::Body& q = phys.bodies[size_t(a.body)]; q.held = false, q.mask = 1, q.gravity = 1, q.wake(); }
}
// A bite: rubber is torn out where the teeth are, and it hurts, and it bleeds.
void Stage::bites(Beast& b, Actor& a, float mm, Fx& fx) {
    const Pred& k = pred(b.kind);
    const vec3 m = worldToRest(a, b.p + vec3{0, 0.3f * beastLen(b), 0});
    const float u = why.lean(uint32_t(a.e.id * 131 + bitten_ * 17));                          // where its teeth happen to be
    const vec3 r{clampf(m.x, -12, 12) * 0.6f + 8 * (u - 0.5f), a.e.dead || b.state == Beast::Feed ? lerp(14.f, 58.f, u) : clampf(m.y, 14, 50), m.z >= 0 ? 8.f : -8.f};
    if (!a.e.gouge(r, mm, true)) {                                // full of holes already: the nearest one gets bigger
        Nick* n = nullptr;
        for (auto& k : a.e.nick) if (k.r > 0 && (!n || length(k.c - r) < length(n->c - r))) n = &k;
        if (n) n->r = n->r0 = std::cbrt(n->r * n->r * n->r + mm * mm * mm), n->fresh = 1, a.e.measure();
    }
    refit(a), bitten_++;
    if (a.body >= 0) phys.bodies[size_t(a.body)].held = a.bind == 3;
    fluids.spray(restToWorld(a, r), body::dirWorld(a.g, {0, 0.25f, sgn(r.z)}), 0.7f, 0.8f, int(14 + 8 * mm), 0.0010f, 0, a.e.id), fx.play(Snd::Slice, b.p, 0.45f, k.small ? 1.6f : 1.0f);
    if (a.e.dead) return;
    feel(a, S_STABBED, 0.45f + 0.1f * mm, -3, b.p), a.e.mind.stress += 1.2f;
    if (k.venom) a.e.mind.phys[INFLAMED] = sat(a.e.mind.phys[INFLAMED] + 0.18f), a.venom = sat(a.venom + (k.small ? 0.10f : 0.22f));
    if (a.e.health.expose(k.small ? plague::Rust : plague::Gripe, 0.10f, a.e.strength(), rng)) poisoned_++;
    if (a.speaking <= 0 && b.prey != a.e.id) cry(a, Voice::Scream, 0.9f, fx);
    if (a.e.blood < rules::BLOOD_FATAL) kill(a, fx);
}
// It has lost: the small ones die of it, the others run.
void Stage::beaten(Beast& b, Actor* prey, Fx& fx) {
    const Pred& k = pred(b.kind);
    std::vector<Actor*> by;
    for (auto& a : actors) if (!a->e.dead && ((a->will.busy && a->will.now.deed == D_FEND && a->will.now.thing == b.id) || a.get() == prey) && length(shoulder(*a) - b.p) < 0.25f + beastLen(b)) by.push_back(a.get());
    std::sort(by.begin(), by.end(), [&](Actor* x, Actor* y) { return might(*x) > might(*y); });
    if (prey) {
        looses(*prey);
        if (!prey->e.dead) { feel(*prey, S_RESCUED, 1, by.empty() || by[0] == prey ? -3 : by[0]->e.id, foot(*prey)); for (Actor* o : by) if (o != prey) closer(*prey, *o, 0.18f), befalls(*o, T_::SavedOne, 0.8f, 0.6f), pulled_++; }
    }
    for (Actor* a : by) a->e.mind.add(SWAGGER, 0.35f), a->e.mind.add(RELIEF, 0.5f), a->e.mind.social = std::min(0.97f, a->e.mind.social + 0.02f);
    if (k.small) {
        b.life = 0, b.state = Beast::Rest, b.prey = -1, b.t = 45, b.high = 0, slain_++;
        // the kill belongs to whoever did the most, and he shares it or he does not
        int fed = 0;
        for (Actor* a : by) if (a->e.hands() && (fed == 0 || (fed < 3 && by[0]->e.mind.trait[SELFISH] < 0.6f))) devours(*a, b, fed++, fx);
        for (Actor* a : by) befalls(*a, b.kind == WORM ? T_::WormWon : T_::AntWon, 0.9f, 0.5f);
    } else {
        repelled_++, b.state = Beast::Flee, b.prey = -1, b.scare = 0, b.wait = 150;
        if (!by.empty()) speaks(*by[0], {Move::Stand, S_::Won}, by.size() > 1 ? by[1]->e.id : -1, 0.9f, fx), befalls(*by[0], T_::DroveOff, 0.9f, 1);
        fx.play(Snd::Whoosh, b.p, 0.4f, 1.4f);
    }
    for (auto& a : actors) if (a->will.busy && a->will.now.deed == D_FEND && a->will.now.thing == b.id) a->will.finish(a->e.mind, 0.8f), a->fled = -1;
}
// Meat of something that wanted to eat it. Nothing makes it as strong and as happy; and nothing is as full of germs.
void Stage::devours(Actor& a, const Beast& b, int rank, Fx& fx) {
    Mind& m = a.e.mind;
    const float k = rank ? 0.6f : 1.f;
    m.need[N_FOOD] = std::max(0.f, m.need[N_FOOD] - 0.95f * k), m.add(JOY, 0.9f * k), m.add(SWAGGER, 0.6f * k), m.emo[DESPAIR] *= 0.4f, m.emo[SADNESS] *= 0.5f, m.phys[ENDORPHIN] = sat(m.phys[ENDORPHIN] + 0.6f * k), m.phys[FATIGUE] *= 0.6f;
    a.e.toll.vigor = sat(a.e.toll.vigor + 0.10f * k);
    a.bellyT = 40, ate_++;
    if (a.body < 0) return;                                       // out there, where nobody is looking
    act(a, Act::Eat, b.p + vec3{0, 0.012f, 0}, 1.3f, 5), a.regard = b.p, a.regardT = 3;
    if (rank == 0) speaks(a, {Move::Stand, m.trait[SELFISH] > 0.6f ? S_::Mine : S_::Eat}, -1, 0.7f, fx); else speaks(a, {Move::Stand, S_::Power}, -1, 0.6f, fx);
    for (int g : {int(plague::Gripe), int(plague::Rust), int(plague::Blaze)}) if (a.e.health.expose(g, (g == plague::Gripe ? 0.85f : 0.40f) * k * (b.kind == VENOM ? 1.2f : 1.f), a.e.strength(), rng)) poisoned_++;
    if (b.kind == VENOM) a.venom = sat(a.venom + 0.15f * k), a.e.germs = std::min(1.4f, a.e.germs + 0.10f);
}

// ------------------------------------------------------------------------------------------------- all of them
void Stage::hunting(float dt, Fx& fx) {
    if (!predators) return;
    if (hunters.empty()) huntersBorn();
    uproar = std::max(0.f, uproar - dt);
    for (auto& a : actors) {
        if (a->bind == 3 && !hunter(a->jaws)) looses(*a);
        a->venom = std::max(0.f, a->venom - dt / 160), a->standT = std::max(0.f, a->standT - dt);
        if (a->venom > 0.05f && !a->e.dead) a->e.mind.phys[INFLAMED] = std::max(a->e.mind.phys[INFLAMED], 0.8f * a->venom), a->a.dizzy = std::max(a->a.dizzy, 0.7f * a->venom);
        if (a->bellyT > 0 && (a->bellyT -= dt) <= 0 && !a->e.dead && a->e.health.any() && speaks(*a, {Move::Stand, S_::Bellyache}, -1, 0.5f, fx)) act(*a, Act::GripBelly, foot(*a), 1.2f, 2.5f);
    }
    // whatever died out or was driven off comes back some day
    if ((hunterT_ += dt) > 500) {
        hunterT_ = 0;
        std::erase_if(hunters, [](const Beast& b) { return b.life <= 0; });
        for (const Pred& k : PRED) {
            int n = 0;
            for (const Beast& b : hunters) n += b.kind == k.kind && b.parent < 0;
            const int want = site == HOME ? int(k.kind == HOUSE) : k.kind == HOUSE ? 0 : k.kind == CAT ? int(site == FACTORY) : k.small ? 3 : 1;
            if (n >= want) continue;
            Beast b;
            b.kind = uint8_t(k.kind), b.id = 100000 + ++beastId_, b.age = 8, b.state = Beast::Brood, b.fed = 0.7f, b.p = b.to = denOf(b), b.size = 0.9f + 0.2f * why.lean(uint32_t(beastId_));
            hunters.push_back(b);
        }
    }
    int busy = 0;
    for (const Beast& b : hunters) busy += b.state == Beast::Stalk || b.state == Beast::Seize || b.state == Beast::Carry;
    for (size_t i = 0; i < hunters.size(); i++) {
        Beast& b = hunters[i];
        if (b.life <= 0) { if ((b.t -= dt) < 0) { hunters.erase(hunters.begin() + long(i)); i--; } continue; }
        const Pred& k = pred(b.kind);
        b.scare = std::max(0.f, b.scare - dt), b.wait = std::max(0.f, b.wait - dt), b.t += dt;
        if (b.parent >= 0) {                                      // the young: they wait, and come running when something is brought
            const Beast* p = hunter(b.parent);
            if (!p) { b.parent = -1; continue; }
            const float phi = 2.4f * float(b.id % 7);
            const bool meal = p->state == Beast::Feed;
            prowls(b, (meal ? p->to : denOf(*p)) + vec3{std::sin(phi), 0, std::cos(phi)} * (meal ? 0.035f : 0.07f), meal ? 0.09f : 0.02f, dt);
            b.state = meal ? Beast::Feed : Beast::Brood;
            continue;
        }
        b.fed = std::max(0.f, b.fed - dt / k.every), b.life = std::min(1.f, b.life + dt / 240);
        Actor* a = b.prey >= 0 ? find(b.prey) : nullptr;
        // the giant's hand: that is stronger than any of them
        if (hand_.there && b.state != Beast::Brood && b.state != Beast::Flee && length(hand_.p - b.p) < 0.09f + 0.4f * beastLen(b) && off(rim(site), b.p) < 0) {
            if (a && a->bind == 3) { looses(*a), saved_++; if (!a->e.dead) feel(*a, S_RESCUED, 1, -1, hand_.p), a->e.mind.trust = std::min(1.f, a->e.mind.trust + 0.12f), tide(*a, T_::HSpared, a->e.id, foot(*a), 0.8f); }
            b.state = Beast::Flee, b.prey = -1, b.wait = 120, b.life = std::max(0.3f, b.life - 0.25f);
            if (k.small) b.life = 0, b.t = 30, b.state = Beast::Rest, fx.play(Snd::Squish, b.p, 0.3f, 1.7f);
            for (auto& o : actors) if (o->will.busy && o->will.now.deed == D_FEND && o->will.now.thing == b.id) o->will.finish(o->e.mind, 0.6f);
            continue;
        }
        if (a && a->bind == 3) pleads(b, *a, dt, fx);
        switch (b.state) {
            case Beast::Brood: case Beast::Rest:
                prowls(b, denOf(b), k.creep, dt);
                if (b.fed < 0.35f && b.wait <= 0 && (k.small || busy == 0)) b.state = Beast::Roam, b.t = 0, busy++;
                break;
            case Beast::Roam: {                                   // it follows its nose to where they are; whom it sees and could have, it goes for
                Actor *best = nullptr, *near_ = nullptr;
                float top = 0.15f, close = 1e9f;
                for (auto& up : actors) {
                    Actor& o = *up;
                    if (o.held || o.hidden || o.place == AT_BOX || o.place == AT_PRESS || o.place == AT_GATE || o.body < 0 || o.bind || o.jaws >= 0) continue;
                    const float d = length(foot(o) - b.p);
                    if (d < close && !(o.e.dead && k.small)) close = d, near_ = &o;
                    if (!spots(b, o)) continue;
                    int with = 0;
                    for (auto& q : actors) with += q.get() != &o && !q->e.dead && length(foot(*q) - foot(o)) < 0.10f;
                    // alone, hurt, asleep, slow, or dead already: that is what it looks for
                    const float w = 1.2f - d / k.sees - (k.power < 4 ? 0.12f : 0.05f) * float(with) + 0.35f * float(o.will.nap > 0) + 0.30f * float(o.lying) + 0.5f * o.e.bleeding() + 0.2f * (1 - o.e.toll.vigor) + (o.e.dead ? -0.1f : 0.f);
                    if (w > top) top = w, best = &o;
                }
                if (best) { b.state = Beast::Stalk, b.prey = best->e.id, b.t = 0, b.lost = 0, hunts_++; break; }
                if (!near_ || b.t > 90) { b.state = Beast::Flee, b.wait = 60; break; }
                prowls(b, foot(*near_), 0.7f * k.creep + 0.3f * k.rush, dt);
                break;
            }
            case Beast::Stalk: {
                if (!a || a->held || a->body < 0 || (a->bind && a->bind != 3)) { b.prey = -1, b.state = Beast::Roam, b.t = 0; break; }
                const vec3 f = foot(*a);
                const float d = length(f - b.p), reach = 0.035f + 0.30f * beastLen(b);
                const bool eyes = spots(b, *a);
                b.lost = eyes ? 0.f : b.lost + dt;
                if (eyes) b.to = f;
                if (b.lost > 7 || (b.lost > 1.5f && a->hidden)) {      // shaken off, altogether
                    if (!a->e.dead) befalls(*a, T_::Escaped, 0.8f, 0.4f), a->e.mind.add(RELIEF, 0.6f), speaks(*a, {Move::Alarm, A_::Gone}, -1, 0.5f, fx);
                    b.prey = -1, b.state = Beast::Roam, b.t = 0, shaken_++;
                    break;
                }
                if (b.scare <= 0) raises(b, a, fx);
                prowls(b, b.to, d < 0.38f || b.scare > 0 ? k.rush : k.creep, dt);
                if (d < reach && eyes) grips(b, *a, fx);
                break;
            }
            case Beast::Seize: {
                if (!a || a->bind != 3) { b.prey = -1, b.state = Beast::Roam, b.t = 0; break; }
                b.hold += dt;
                float F = a->e.dead ? 0 : 0.35f * might(*a);
                int with = 0;
                for (auto& o : actors) if (o->will.busy && o->will.now.deed == D_FEND && o->will.now.thing == b.id && length(shoulder(*o) - b.p) < 0.08f + 0.35f * beastLen(b)) F += might(*o), with++;
                mouths(b, *a, dt);
                // what is smaller than itself it beats with its own hands, the timid one later and less
                if (Mind& am = a->e.mind; k.small && !a->e.dead && a->e.hands() && am.phys[AWAKE] > 0.3f && !am.ordeal.rules() && int((b.hold - dt) / 0.9f) != int(b.hold / 0.9f) && am.why.due(1 - 0.5f * am.trait[COWARD])) {
                    b.life -= 0.085f * might(*a) / k.power, blows_++, am.phys[FATIGUE] = sat(am.phys[FATIGUE] + 0.02f);
                    act(*a, Act::Punch, b.p + vec3{0, 0.004f, 0}, 1.4f, 0.5f), fx.play(Snd::Slap, b.p, 0.3f, 1.1f);
                }
                if ((b.bite -= dt) <= 0) {
                    // it snaps at the strongest of them, or goes on with what it has
                    Actor* worst = nullptr;
                    for (auto& o : actors) if (!o->e.dead && o->will.busy && o->will.now.deed == D_FEND && o->will.now.thing == b.id && length(shoulder(*o) - b.p) < 0.10f + 0.35f * beastLen(b) && (!worst || might(*o) > might(*worst))) worst = o.get();
                    b.bite = k.small ? 1.7f : 2.0f;
                    if (worst && !(int(b.hold / 2) & 1)) bites(b, *worst, 0.55f * k.bite, fx), knock(*worst, normalize(shoulder(*worst) - b.p + vec3{0, 0.02f, 0}) * 0.004f * std::min(k.power, 5.f) / 5, shoulder(*worst), 0.5f);
                    else bites(b, *a, 0.8f * k.bite, fx);
                    if (k.small) b.fed = std::min(1.f, b.fed + 0.09f);              // so small a thing is full of a few mouthfuls
                    for (auto& o : actors) if (o.get() != a && off(rim(site), b.p) < -0.02f && rouses(*o) && length(shoulder(*o) - b.p) < 0.8f && (seen(*o, b.p) || o->will.now.deed == D_FEND)) takesStand(*o, b, a, fx);
                }
                if (b.life < (k.small ? 0.02f : 0.45f)) { beaten(b, a, fx); break; }
                if (k.small && b.fed > 0.95f && !a->e.dead && (b.life > 0.97f || b.hold > 32)) {           // while it is being beaten it does not let go: then it is it or them
                    looses(*a), b.prey = -1, b.wait = 60, b.state = Beast::Flee, eaten_++; break; }
                if (k.small ? a->e.dead : (a->e.dead || (b.hold > 3.5f && F < strengthOf(b)))) {
                    b.state = k.small ? Beast::Feed : Beast::Carry, b.t = 0, b.to = k.small ? b.p : denOf(b);
                    if (!k.small) dragged_++, befalls(*a, beastEvent(b.kind, 1), 1, 2.5f);
                    for (auto& o : actors) if (o.get() != a && !o->e.dead && length(foot(*o) - foot(*a)) < 1.2f && seen(*o, foot(*a))) feel(*o, bond(*o, a->e.id) > 0.3f ? S_FRIEND_DYING : S_SEE_THROWN, 1, a->e.id, foot(*a)), learnt(*o, Ken::Deed, a->e.id, says::News::Gone, foot(*a), true, -1);
                }
                break;
            }
            case Beast::Carry: {                                  // off to the nest with it, over the edge
                if (!a || a->bind != 3) { b.prey = -1, b.state = Beast::Flee; break; }
                mouths(b, *a, dt);
                if ((b.bite -= dt) <= 0) b.bite = 3.2f, a->tile >= 0 ? fluids.spray(shoulder(*a), {0, -1, 0}, 0.1f, 0.4f, 8, 0.0012f, 0, a->e.id) : void();
                for (auto& o : actors) if (o.get() != a && off(rim(site), b.p) < -0.02f && !b.node && !o->e.dead && rouses(*o) && o->fled != b.id && length(foot(*o) - b.p) < 0.8f && (seen(*o, b.p) || o->will.now.deed == D_FEND)) takesStand(*o, b, a, fx);
                if (b.life < 0.45f) { beaten(b, a, fx); break; }
                if (prowls(b, denOf(b), 0.45f * k.rush, dt)) { b.state = Beast::Feed, b.t = 0, b.to = b.p, b.bite = 1; if (!a->e.dead && (b.kind == GIANT || b.kind == HOUSE)) befalls(*a, T_::WebStuck, 0.9f, 0); }
                break;
            }
            case Beast::Feed: {                                   // slowly, with all its family round it
                if (!a) { b.prey = -1, b.fed = 1, b.wait = 60, b.state = Beast::Brood; break; }
                mouths(b, *a, dt), b.to = foot(*a);
                if ((b.bite -= dt) <= 0) {
                    b.bite = k.small ? 3.5f : 2.6f;
                    bites(b, *a, a->e.dead ? (k.small ? 3.f : 8.f) : k.bite * 0.9f, fx), b.fed = std::min(1.f, b.fed + 0.05f);
                }
                if (a->e.dead && (a->e.volume < 0.30f || b.t > 150)) {      // nothing left of it
                    const int id = a->e.id;
                    looses(*a), b.prey = -1, b.fed = 1, b.wait = 60, b.state = Beast::Brood, eaten_++;
                    if (a->e.volume < 0.5f) take(id);
                } else if (k.small && b.t > 60) { eaten_++; looses(*a), b.prey = -1, b.fed = 1, b.state = Beast::Flee; }
                break;
            }
            case Beast::Flee: if (prowls(b, denOf(b), k.rush, dt)) b.state = Beast::Brood, b.t = 0; break;
            default: b.state = Beast::Brood; break;
        }
    }
}
// What it has got hangs in its jaws, or is dragged along by one end; the body itself is thrown about by its own struggle.
void Stage::mouths(Beast& b, Actor& a, float dt) {
    if (a.body < 0) return;
    phys::Body& q = phys.bodies[size_t(a.body)];
    const float L = beastLen(b);
    const vec3 ahead{std::sin(b.yaw), 0, std::cos(b.yaw)};
    const bool small = pred(b.kind).small;
    if (small) { q.held = false, b.p = lerp(b.p, foot(a) + ahead * -0.012f + vec3{0, 0.004f, 0}, std::min(1.f, 6 * dt)); return; }
    const float up = b.kind == CAT ? 0.10f : 0.018f + 0.10f * L;
    q.held = true, q.through = false, q.lifted = true, q.mask = 1, q.grip = {0, 0.024f, 0}, q.target = b.p + ahead * (0.30f * L + 0.012f) + vec3{0, up, 0}, q.holdForce = 1.2f, q.holdTorque = 0.012f, q.holdRate = 20, q.holdRateQ = 8;
    q.targetQ = axisAngle({0, 1, 0}, b.yaw + PI) * axisAngle({1, 0, 0}, -1.15f), q.wake();
    if (!a.e.dead) { const float w = 7 + 6 * a.e.mind.trait[VIGOUR], j = a.e.blood * (1 - 0.7f * a.e.mind.phys[FATIGUE]); q.w += vec3{noise1(time * w, uint32_t(a.e.id)), noise1(time * w, uint32_t(a.e.id) + 3), noise1(time * w, uint32_t(a.e.id) + 4)} * (60 * j * dt); }
}
// What it still has to say: to those who let go of it, to its friends, to the thing that eats it. One after the other, as it gets worse.
void Stage::pleads(Beast& b, Actor& a, float dt, Fx& fx) {
    uproar = std::max(uproar, 1.f);
    if (a.e.dead || a.speaking > 0 || a.e.mind.out() || (a.pleaT -= dt) > 0) return;
    a.pleaT = 0.7f + 0.8f * a.e.mind.phys[FATIGUE], a.breath = 0;
    act(a, a.e.hands() ? (int(time) & 1 ? Act::Flail : Act::ReachOut) : Act::Convulse, b.p, 1.5f, 1.2f);
    std::vector<Line> say_;
    auto add = [&](Move m, int arg) { say_.push_back({m, arg}); };
    if (a.shouted >= 0) add(Move::Stand, S_::Traitor), add(Move::Stand, S_::DontLeave);
    if (b.state == Beast::Carry) add(Move::Prey, P_::Drag), add(Move::Prey, P_::Call);
    if (b.state == Beast::Seize) add(Move::Alarm, A_::Caught), add(Move::Prey, P_::Loose), add(Move::Prey, P_::Bite);
    if (b.state == Beast::Feed) { add(Move::Prey, P_::Lair); for (const Beast& y : hunters) if (y.parent == b.id) { add(Move::Prey, P_::Young); break; } add(Move::Prey, P_::Alive), add(Move::Prey, P_::Bite); }
    if (a.e.blood < 0.6f) add(Move::Prey, P_::Cold);
    if (a.e.blood < 0.45f) add(Move::Prey, a.e.mind.trait[EMPATHY] > 0.5f ? P_::Sorry : P_::Tell), add(Move::Alarm, A_::Dying);
    int best = -1;
    float low = 0.9f;
    for (size_t i = 0; i < say_.size(); i++) if (const float s = stale(a, a.shouted, int(say_[i].move), say_[i].arg) - 0.02f * float(i); s < low && sayable(a, say_[i])) low = s, best = int(i);
    if (best < 0) { cry(a, a.e.blood < 0.5f ? Voice::Moan : Voice::Scream, 0.9f, fx); return; }
    if (speaks(a, say_[size_t(best)], a.shouted, 0.95f, fx)) remembers(a, -1, say_[size_t(best)]), a.shouted = -1; else cry(a, Voice::Scream, 0.9f, fx);
}

// Whoever stands up to it: gets near, hits where it can, with whatever it has in its hand; or gets hold of its friend and pulls.
bool Stage::fends(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Offer& now = w.now;
    Mind& m = a.e.mind;
    Beast* b = hunter(now.thing);
    auto end = [&](float v) { came[D_FEND][v > 0]++, a.waitT = 0, w.finish(m, v); };
    if (!b || b->life <= 0) { end(0.5f); return true; }
    if (b->state == Beast::Brood || b->state == Beast::Flee || off(rim(site), b->p) > 0.03f || b->node) { end(-0.2f); return true; }      // down there nobody can follow
    const float L = beastLen(*b);
    Actor* prey = b->prey >= 0 ? find(b->prey) : nullptr;
    a.regard = b->p + vec3{0, 0.2f * L, 0}, a.regardT = 0.3f, a.wear = m.trait[COWARD] > 0.5f ? Mien::Dread : Mien::Furious, a.wearT = 0.5f;
    // they come from all sides
    const float phi = 2.39996f * float(a.e.id % 97);
    const vec3 side = b->p + vec3{std::sin(phi), 0, std::cos(phi)} * (0.022f + 0.26f * L);
    if (flat(b->p - foot(a)) > 0.055f + 0.30f * L) { if (w.t > 14) end(-0.1f); else travel(a, {side.x, foot(a).y, side.z}, 0.03f, dt, fx, 1); return true; }
    a.waitT -= dt;
    if (a.waitT > 0) return true;
    a.waitT = 0.75f + 0.35f * m.phys[FATIGUE];
    Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    const bool sharp = t && t->sharp(), pull = prey && prey->bind == 3 && !sharp && bond(a, prey->e.id) > 0.45f && (w.step & 1);
    const float hit = (pred(b->kind).small ? 0.085f : 0.050f) * might(a) * (sharp ? 2.4f : t && t->kind == Thing::Gun ? 3.0f : pull ? 0.7f : 1.f) / pred(b->kind).power;
    b->life -= hit, w.step++, blows_++;
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.02f);
    if (pull) act(a, Act::Haul, shoulder(*prey), 1.5f, 0.7f); else act(a, sharp ? Act::Stab : w.step % 3 ? Act::Punch : Act::Push, b->p + vec3{0, 0.25f * L, 0}, 1.5f, 0.55f);
    fx.play(sharp ? Snd::Stab : Snd::Slap, b->p, 0.4f, 0.9f + 0.1f * float(w.step % 3));
    if (w.step % 4 == 2 && a.speaking <= 0) {
        int with = 0;
        for (auto& o : actors) with += o.get() != &a && o->will.busy && o->will.now.deed == D_FEND && o->will.now.thing == b->id;
        speaks(a, {Move::Stand, pull ? S_::Pull : with ? w.step % 8 == 2 ? S_::Legs : S_::Hold : S_::LetGo}, prey ? prey->e.id : -1, 0.85f, fx);
    }
    if (b->life < (pred(b->kind).small ? 0.02f : 0.45f)) beaten(*b, prey, fx);
    return true;
}
// A worm or an ant that comes too near is also something to eat, for one who dares.
void Stage::preyOffers(Actor& a, std::vector<Offer>& out) {
    if (hunters.empty() || rooted(a) || a.held || !a.e.hands()) return;
    const Mind& m = a.e.mind;
    for (const Beast& b : hunters) {
        if (!pred(b.kind).small || b.life <= 0 || off(rim(site), b.p) > 0) continue;
        const float d = length(b.p - foot(a));
        if (d > 0.40f || !seen(a, b.p + vec3{0, 0.006f, 0})) continue;
        propose(a, out, D_FEND, b.p, 0.05f, sat(0.8f * m.need[N_FOOD] + 0.5f * m.trait[BRAVADO] - 0.5f * m.trait[COWARD]), b.prey, b.id, sat(might(a) / (0.4f + pred(b.kind).power * b.life)), 0.35f);
    }
}
