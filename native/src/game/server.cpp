// The crumb server on the tray of the inspected ones: one blow, one white crumb. Who may hit it, who has to wait, who keeps it for himself.
// And the round toys beside it.
#include "game/stage.h"

using namespace mind;
using namespace will;
using phys::Body;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

const vec3 PEN_AT{0.222f, 0.007f, -0.082f}, PEN_H{0.094f, 0, 0.066f};      // inside of the rim
constexpr float CRUMB_EACH = 0.055f;                                        // ml that come out at one blow

bool Stage::penned(vec3 p) const { return site == FACTORY && std::fabs(p.x - PEN_AT.x) < PEN_H.x + 0.004f && std::fabs(p.z - PEN_AT.z) < PEN_H.z + 0.004f && p.y > -0.004f && p.y < 0.03f; }
vec3 Stage::inPen(vec3 p) const { return {clampf(p.x, PEN_AT.x - PEN_H.x + 0.017f, PEN_AT.x + PEN_H.x - 0.017f), PEN_AT.y, clampf(p.z, PEN_AT.z - PEN_H.z + 0.012f, PEN_AT.z + PEN_H.z - 0.012f)}; }

void Stage::serverBuild() {
    server = {};
    if (site != FACTORY) return;
    server.there = true, server.at = PEN_AT + vec3{PEN_H.x - 0.016f, 0, -PEN_H.z + 0.014f};
    addStatic(server.at + vec3{0, 0.029f, 0}, {0.013f, 0.029f, 0.011f}, phys::M_PLASTIC, ST_FEEDER);
}
// Balls that are new every morning, if the old ones have gone.
void Stage::serverToys() {
    if (!server.there) return;
    int n = 0;
    for (const Thing& t : things) n += t.kind == Thing::Ball && !t.held;
    for (int i = n; i < 3; i++) put(Thing::Ball, PEN_AT + vec3{-0.055f + 0.045f * float(i), 0.012f, PEN_H.z - 0.016f});
}
// The place of the n-th in the line; the first one stands at the machine.
vec3 Stage::serverPlace(int n) const { return inPen(server.at + vec3{-0.034f * float(n), 0, 0.027f}); }
int Stage::serverTurn(int id) const { for (size_t i = 0; i < server.line.size(); i++) if (server.line[i] == id) return int(i); return -1; }

void Stage::serverTick(float dt, Fx& fx) {
    Server& k = server;
    if (!k.there) return;
    k.push = std::max(0.f, k.push - 5 * dt), k.said = std::max(0.f, k.said - dt);
    std::erase_if(k.line, [&](int id) { const Actor* a = find(id); return !a || a->e.dead || a->held || !penned(foot(*a)) || (!(a->will.busy && a->will.now.deed == D_SERVER) && k.boss != id); });
    if (k.boss >= 0) {                                             // whoever keeps it for himself, as long as he stands there
        const Actor* a = find(k.boss);
        if (!a || a->e.dead || a->held || flat(foot(*a) - serverPlace(0)) > 0.05f || (k.bossT -= dt) <= 0) k.boss = -1;
    }
    for (size_t i = 0; i < k.falling.size();) {
        Server::Drop& d = k.falling[i];
        d.v.y -= 9.81f * dt, d.p += d.v * dt, d.t += dt;
        const vec3 in{clampf(d.p.x, PEN_AT.x - PEN_H.x, PEN_AT.x + PEN_H.x), d.p.y, clampf(d.p.z, PEN_AT.z - PEN_H.z, PEN_AT.z + PEN_H.z)};
        if (in.x != d.p.x) d.v.x *= -0.3f;
        if (in.z != d.p.z) d.v.z *= -0.3f;
        d.p = in;
        if (d.p.y < PEN_AT.y + 0.0015f && d.v.y < 0) d.p.y = PEN_AT.y + 0.0015f, d.v = {0.7f * d.v.x, std::fabs(d.v.y) > 0.12f ? -0.32f * d.v.y : 0.f, 0.7f * d.v.z}, fx.play(Snd::Tap, d.p, 0.05f, 2.2f);
        if (d.t > 0.25f && len2(d.v) < 4e-4f) crumbs.push_back({{d.p.x, PEN_AT.y + 0.0005f, d.p.z}, CRUMB_EACH, false, 0, d.from}), k.falling.erase(k.falling.begin() + long(i));
        else i++;
    }
    // a crumb nobody has picked up belongs to everybody after a while
    if (m_free_ += dt; m_free_ > 9) { m_free_ = 0; for (Crumbs& c : crumbs) if (c.owner >= 0 && penned(c.p)) c.owner = -1; }
}
void Stage::serverHit(Actor& a, Fx& fx) {
    Server& k = server;
    k.push = 1, k.hits++;
    const float j = float(k.hits);
    k.falling.push_back({k.at + vec3{0.0015f * std::sin(j * 2.4f), 0.020f, 0.0135f}, {0.02f * std::sin(j * 1.7f), 0, 0.075f + 0.02f * std::sin(j * 3.1f)}, 0, a.e.id});
    fx.play(Snd::Tap, k.at + vec3{0, 0.045f, 0.012f}, 0.45f, 0.8f), fx.play(Snd::Clank, k.at, 0.12f, 1.8f);
}
// What it is worth to this one just now.
void Stage::serverOffers(Actor& a, std::vector<Offer>& out) {
    const vec3 f = foot(a);
    if (!server.there || !penned(f) || !a.e.hands() || a.e.dead) return;
    const Mind& m = a.e.mind;
    const int me = serverTurn(a.e.id), n = int(server.line.size());
    const float hunger = sat(m.hunger / 9 + 0.35f * m.need[N_FOOD]), calm = sat(0.5f * m.strain());
    const float like = 0.25f + 0.55f * hunger + 0.30f * calm + 0.15f * m.trait[GREED] - (me < 0 ? 0.07f * float(n) : 0.f) - (server.boss >= 0 && server.boss != a.e.id ? 0.25f * (1 - hunger) : 0.f)
        - 1.1f * sat((m.painTotal() - 0.45f) / 0.45f) * (1 - 0.6f * hunger);      // who is badly hurt sees to that first
    if (like > 0.05f) propose(a, out, D_SERVER, serverPlace(me < 0 ? n : me), 0.016f, like);
}
bool Stage::atServer(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Mind& m = a.e.mind;
    Server& k = server;
    const vec3 f = foot(a), s = shoulder(a), knob = k.at + vec3{0, 0.044f, 0.012f};
    auto end = [&](float outcome) { std::erase(k.line, a.e.id); if (k.boss == a.e.id) k.boss = -1; a.foe = -1, a.waitT = 0, a.span = 0; came[D_SERVER][outcome > 0]++; w.finish(m, outcome); };
    if (!k.there || !penned(f) || !a.e.hands()) { end(-0.2f); return true; }
    if (m.painTotal() > 0.7f && m.hunger < 8 && w.step < 10) { end(-0.1f); return true; }      // it hurts too much to stand in line
    int me = serverTurn(a.e.id);
    if (me < 0) k.line.push_back(a.e.id), me = int(k.line.size()) - 1, a.marks = 0;
    Actor* first = me > 0 ? find(k.line[0]) : nullptr;
    const vec3 to = serverPlace(me);
    const float selfish = 0.5f * m.trait[GREED] + 0.45f * m.trait[SELFISH] + 0.35f * m.trait[DOMINANT] - 0.55f * m.trait[EMPATHY] - 0.35f * m.social + 0.35f * sat(m.starved());
    if (flat(to - f) > 0.012f && w.step < 10) { travel(a, to, 0.008f, dt, fx, 0.4f); if (w.t > 25) end(-0.3f); return true; }
    faces(a, me ? shoulder(*first) : knob, dt, fx);
    if (me == 0) {                                                   // its turn
        if (w.step < 1) w.step = 1, w.t = 0;
        a.regard = knob, a.regardT = 0.3f;
        const int others = int(k.line.size()) - 1;
        if (w.step == 1) {                                          // hits it
            act(a, w.t < 0.22f ? Act::Fists : Act::Punch, knob, 1.3f, 0.2f);
            if (w.t < 0.42f) return true;
            serverHit(a, fx), a.marks++, m.ease(0.25f), w.step = 2, w.t = 0;
            if (a.marks == 1) talk(a, Topic::ServerWant, 0.3f, fx);
            return true;
        }
        if (w.step == 2) {                                          // and eats what has come out, or fills its pockets
            Crumbs* c = nullptr;
            for (Crumbs& q : crumbs) if (penned(q.p) && !q.black && q.ml > 0.02f && (q.owner == a.e.id || q.owner < 0) && flat(q.p - f) < 0.045f) { c = &q; break; }
            if (!c) { if (w.t > 1.2f) w.step = 1, w.t = 0; return true; }
            a.regard = c->p, act(a, Act::Eat, c->p, 1.1f, 0.4f);
            if (w.t < 0.55f) return true;
            if (m.hunger > 1.5f || m.need[N_FOOD] > 0.35f || a.marks < 3) bite(a, *c, fx), m.ease(0.3f);
            else a.purse.x = std::min(a.purse.x + c->ml, 3.f), c->ml = 0;                // for later, or for somebody
            w.step = 3, w.t = 0;
            return true;
        }
        if (w.t < 0.9f) return true;
        // enough? That depends on its stomach, its heart, and on who is standing behind it
        const int enough = 2 + int(4 * sat(m.hunger / 8) + 5 * std::max(selfish, 0.f) + 2 * m.strain()) - (others ? int(2 * m.trait[POLITE] + 2 * m.trait[EMPATHY]) : 0);
        if (k.boss != a.e.id && others && selfish > 0.42f && a.marks >= std::clamp(enough - 4, 2, 4)) k.boss = a.e.id, k.bossT = 14 + 40 * selfish, k.kept++, say(a, Topic::ServerMine, 0.6f, fx);
        if (k.boss == a.e.id) {                                      // sits on it: takes when it likes, and looks at them
            if (w.step == 3) {
                act(a, anyOf(a, {Act::Crossed, Act::HandsHips, Act::ShooAway}), others ? shoulder(*find(k.line[1])) : knob, 1.1f, 1.5f), a.wear = Mien::Smug, a.wearT = 1;
                if (k.said <= 0 && a.speaking <= 0) k.said = 9, talk(a, Topic::ServerMine, 0.45f, fx);
                if (w.t > 4.5f) w.step = 1, w.t = 0;
            }
            return true;
        }
        if (a.marks < std::max(enough, 1)) { w.step = 1, w.t = 0; return true; }
        if (others) {
            Actor* next = find(k.line[1]);
            if (next && (m.trait[EMPATHY] > 0.45f || bond(a, next->e.id) > 0.2f)) {       // one more, for the next one
                serverHit(a, fx), k.falling.back().from = next->e.id, k.shared++;
                say(a, Topic::ServerShare, 0.4f, fx, next->e.id), feel(*next, S_HELPED, 0.7f, a.e.id, s), closer(a, *next, 0.03f);
            }
            queue(a, D_STROLL, -1, -1, true, spot(a, 0.04f, 0.12f), 0.02f);              // makes room
        }
        end(0.8f);
        return true;
    }
    // ---- waits; and how long that goes well is a matter of patience, hunger and strength
    if (!first) return true;
    a.regard = w.step == 5 ? shoulder(*first) : knob, a.regardT = 0.4f;
    if (w.step != 5) w.step = 5, w.t = 0, k.waited++;
    if (a.speaking <= 0 && m.why.builds(dt * 0.09f)) talk(a, Topic::ServerWait, 0.3f, fx);
    if (a.order.left <= 0) act(a, anyOf(a, {Act::DrumFingers, Act::HandsLap, Act::Crossed, Act::RubHands}), s, 0.8f, 3);
    const float limit = 6 + 26 * m.trait[PATIENT] - 8 * sat(m.starved()) + (k.boss >= 0 ? 0.f : 14.f);
    if (w.t < limit) return true;
    w.t = 0, a.marks++;
    const float brave = chance(a, *first) + 0.35f * m.trait[TEMPER] + 0.3f * sat(m.starved()) - 0.4f * m.trait[COWARD] - 0.4f * m.trait[POLITE];
    const float soft = first->e.mind.trait[EMPATHY] + 0.8f * bond(*first, a.e.id) - 0.6f * first->e.mind.trait[GREED] - 0.3f * first->e.mind.trait[CRUEL];
    auto turn = [&](bool well) { if (k.boss == first->e.id) k.boss = -1; std::erase(k.line, first->e.id); if (first->will.busy && first->will.now.deed == D_SERVER) first->will.finish(first->e.mind, well ? 0.5f : -0.5f); queue(*first, D_STROLL, -1, -1, true, spot(*first, 0.04f, 0.12f), 0.02f), first->think = 0; };
    if (me == 1 && brave > 0.75f && !bound(a, *first)) {             // out of the way
        say(a, Topic::ServerWant, 0.6f, fx, first->e.id), act(a, Act::PushAway, shoulder(*first), 1.5f, 0.6f);
        if (m.why.due(sat(chance(a, *first) + 0.15f))) knock(*first, normalize(vec3{-0.4f, 0, 1} * 1.f) * 0.0045f, shoulder(*first), 0.5f), feel(*first, S_PUSHED, 0.8f, a.e.id, s), k.fights++, sighted(a, says::Tide::ServerFight, s, 0.5f), sighted(*first, says::Tide::ServerFight, s, 0.5f), turn(false);
        else feel(a, S_PUSHED, 0.6f, first->e.id, shoulder(*first)), knock(a, normalize(vec3{-1, 0, 0.6f}) * 0.0035f, s, 0.4f), queue(*first, D_QUARREL, a.e.id, -1, true, f, 0.055f), end(-0.6f);
    } else if (worth(a.purse, 3) > 0.12f && k.boss >= 0) pay(a, *first, 0.12f), say(a, Topic::ServerWait, 0.4f, fx, first->e.id), k.paid++, turn(true);
    else if (first->e.mind.why.due(sat(soft))) say(*first, Topic::ServerShare, 0.45f, fx, a.e.id), closer(*first, a, 0.03f), k.shared++, turn(true);
    else if (k.boss >= 0 || a.marks > 2) { m.vexed(first->e.id, 0.2f), m.stress += 0.6f; if (Relation& r = m.relation(first->e.id); true) r.like = clampf(r.like - 0.12f, -1, 1); end(-0.4f); }
    return true;
}
