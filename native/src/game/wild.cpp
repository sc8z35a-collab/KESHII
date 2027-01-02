// The world beyond the table: erasers on their way through it, cars that do not see them, animals that do, and the drains.
// Whoever is near the one who watches walks there with body, hands and feet like everybody else (journey). All others are kept as a point on
// the net of ways and get on without a picture: half a metre a second, as a day here is only an hour long.
#include <queue>

#include "game/place.h"
#include "game/poi.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Beast;
using life::Spot;
using life::Tour;
using phys::Body;
using phys::Static;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

constexpr float FAR_PACE = 0.5f, FAR_CLIMB = 0.12f, NEAR_R = 11, GONE_R = 15, STREET = -2.5f;

// ------------------------------------------------------------------------------------------------- the net
namespace {
struct Net {
    std::vector<std::vector<std::pair<uint16_t, uint8_t>>> to;
    std::vector<uint8_t> inlet;                                    // a drain is there
    Net() : to(poi::NODES), inlet(poi::NODES) {
        for (const poi::Edge& e : poi::EDGE) to[e.a].push_back({e.b, e.way}), to[e.b].push_back({e.a, e.way});
        for (uint16_t d : poi::DRAIN) inlet[d] = 1;
    }
};
const Net& net() { static const Net n; return n; }
bool onRoad(vec3 p) { return p.y < STREET && p.y < -3.80f && ((-p.z > 11 && -p.z < 17) || (p.x > -62 && p.x < -54) || (-p.z > -12 && -p.z < -8 && p.x > -54)); }
}  // namespace

int Stage::crossing(vec3 p) {
    int best = 0;
    float d = 1e9f;
    for (int i = 0; i < poi::NODES; i++) { const vec3 q = poi::NODE[i] - p; if (const float k = q.x * q.x + q.z * q.z + 6 * q.y * q.y; k < d) d = k, best = i; }
    return best;
}
// The best way from one crossing to another; roads count double, climbs a good deal more.
bool Stage::route(int from, int to, std::vector<uint16_t>& path) {
    path.clear();
    const Net& n = net();
    static thread_local std::vector<float> best;
    static thread_local std::vector<int> back;
    best.assign(poi::NODES, 1e9f), back.assign(poi::NODES, -1);
    auto guess = [&](int i) { return length(poi::NODE[i] - poi::NODE[to]); };
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<>> q;
    best[size_t(from)] = 0, q.push({guess(from), from});
    while (!q.empty()) {
        const auto [k, i] = q.top();
        q.pop();
        if (i == to) break;
        if (k > best[size_t(i)] + guess(i) + 1e-3f) continue;
        for (const auto& [j, w] : n.to[size_t(i)]) {
            const vec3 d = poi::NODE[j] - poi::NODE[i];
            const float c = best[size_t(i)] + length(d) * (onRoad(poi::NODE[j]) ? 1.9f : 1.f) + (w == poi::CLIMB ? 3 + 6 * std::fabs(d.y) : w == poi::SLIP ? 0.6f : 2 * std::fabs(d.y));
            if (c < best[j]) best[j] = c, back[j] = i, q.push({c + guess(j), j});
        }
    }
    if (best[size_t(to)] > 1e8f) return false;
    for (int i = to; i >= 0; i = back[size_t(i)]) path.push_back(uint16_t(i));
    std::reverse(path.begin(), path.end());
    return true;
}
static uint8_t wayOf(int a, int b) { for (const auto& [j, w] : net().to[size_t(a)]) if (j == b) return w; return poi::WALK; }

// ------------------------------------------------------------------------------------------------- setting out
bool Stage::setOut(Actor& a, int goal, uint8_t plan, int party) {
    Tour& t = a.tour;
    const vec3 f = t.away() && a.body < 0 ? t.at : foot(a);
    const int from = t.path.empty() || size_t(t.step) >= t.path.size() ? crossing(f) : t.path[size_t(t.step)];
    std::vector<uint16_t> p;
    if (goal < 0 || goal >= poi::COUNT || poi::ALL[goal].site != HOME || !route(from, crossing(poi::ALL[goal].p), p)) return false;
    if (!t.away()) t.seen = 0, t.days = 0, t.hops = 0, trips_++;
    t.leg = Tour::Out, t.goal = int16_t(goal), t.plan = plan, t.party = party < 0 ? a.e.id : party, t.path = std::move(p), t.step = 0, t.at = f, t.t = t.stuck = t.wait = 0;
    return true;
}
void Stage::turnBack(Actor& a) {
    Tour& t = a.tour;
    if (t.den >= 0) { std::vector<uint16_t> p; if (route(crossing(a.body < 0 ? t.at : foot(a)), crossing(poi::ALL[t.den].p), p)) t.path = std::move(p), t.step = 0, t.goal = t.den; t.leg = Tour::Vagrant; return; }
    std::vector<uint16_t> p;
    if (!route(crossing(a.body < 0 ? t.at : foot(a)), poi::TABLE_NODE, p)) return;
    t.leg = Tour::Back, t.goal = -1, t.path = std::move(p), t.step = 0, t.t = t.stuck = 0;
}
// Where it would like to go when nobody goes with it: what it has not seen yet, not too far for what it knows of the world; or once more where it was happy.
int Stage::wish(Actor& a) {
    const Mind& m = a.e.mind;
    const float reach = 5 + 5.5f * float(a.atlas.kinds()) + 45 * sat(float(a.atlas.outside()) / 8) * (0.4f + m.trait[CURIOUS]) - 4 * m.trait[COWARD];
    const vec3 f = a.body < 0 ? a.tour.at : foot(a);
    uint64_t knows = 0;
    for (const life::Known& k : a.atlas.all) knows |= uint64_t(1) << int(k.spot);
    int best = -1;
    float top = -1e9f;
    for (int i = 0; i < poi::OUTSIDE + poi::INSIDE; i++) {
        const poi::Poi& q = poi::ALL[i];
        const float d = flat(q.p - f) + 2 * std::fabs(q.p.y - f.y);
        if (d < 0.5f || d > reach || Spot(q.spot) == Spot::Drain) continue;
        float s = 0.55f * m.why.lean(uint32_t(i) * 2654435761u + uint32_t(day)) + (knows >> int(q.spot) & 1 ? 0.f : 0.6f * (0.4f + m.trait[CURIOUS])) - 0.35f * d / reach;
        if (const life::Known* k = a.atlas.find(Spot(q.spot), site, q.p, 3)) s += 0.5f * k->joy - 1.2f * k->dread;
        if (Spot(q.spot) == Spot::Cars || Spot(q.spot) == Spot::Road) s -= 0.4f * m.trait[COWARD];
        if (Spot(q.spot) == Spot::Kitchen || Spot(q.spot) == Spot::Shop) s += 0.5f * sat(m.starved());
        if (s > top) top = s, best = i;
    }
    return best;
}
// Can it get off the table at all? The house has to be open.
bool Stage::mayLeave(const Actor& a) const {
    if (site != HOME || a.e.dead || a.held || a.hidden || a.pinned || !a.e.hands() || a.lodger) return false;
    const vec3 f = foot(a);
    return storeyOf(f) >= 0 ? cageAt(f).door : !inPod(f) || podDoorA > 0.5f;
}
void Stage::journeyOffers(Actor& a, std::vector<Offer>& out) {
    if (a.tour.away()) { propose(a, out, D_JOURNEY, foot(a), 1, 1.2f + (a.tour.leg == Tour::Back ? 0.3f : 0.f)); return; }
    const Mind& m = a.e.mind;
    if (!mayLeave(a) || !a.e.sees() || a.e.bleeding() > 0.1f || m.starved() > 1 || m.emo[FEAR] > 0.6f || a.tour.rest > 0 || calledUp(a)) return;
    const float want = a.aims.pull[size_t(life::Goal::Travel)] * (0.35f + 0.7f * m.trait[CURIOUS]) + 0.35f * m.need[N_NOVELTY] + 0.25f * m.need[N_FREEDOM] - 0.35f * m.trait[COWARD] - 0.3f * m.trait[LAZY];
    if (want > 0.22f) propose(a, out, D_JOURNEY, foot(a), 1, want);
}
// ------------------------------------------------------------------------------------------------- up and down
// By its hands up something steep, or down again with its back to the open; and flat on its back under a door.
void Stage::scale(Actor& a, vec3 to, bool slip) {
    stopGait(a);
    Guide& g = a.guide;
    const vec3 f = foot(a);
    g = {};
    g.kind = slip ? Guide::Slip : Guide::Scale;
    g.at = f, g.along = to, g.dir = to.y > f.y ? 1 : -1;
    vec3 d{to.x - f.x, 0, to.z - f.z};
    d = length(d) > 1e-4f ? normalize(d) : vec3{0, 0, 1};
    g.yaw = std::atan2(d.x, d.z);
    // where the wall is, or the edge above it: the line it goes up and down by
    const vec3 low = g.dir > 0 ? f : to, high = g.dir > 0 ? to : f, in = g.dir > 0 ? d : d * -1.f;
    const float L = flat(high - low), rise_ = high.y - low.y;
    // whatever sticks out furthest between the bottom and the top, so that it does not go up under an overhanging edge
    float at = -1;
    for (float y = std::min(0.03f, 0.5f * rise_); y < rise_; y += 0.018f) if (const float q = phys.cast(low + vec3{0, y, 0}, in, L, [](int) { return true; }); q >= 0 && (at < 0 || q < at)) at = q;
    float edge = L;
    for (float x = 0; x < L; x += 0.004f) if (phys.cast(low + in * x + vec3{0, rise_ + 0.02f, 0}, {0, -1, 0}, 0.05f, [](int) { return true; }) >= 0) { edge = x; break; }
    at = at < 0 ? edge : std::min(at, edge);
    g.q = quat{at - 0.0105f, 0, 0, 0};                             // (how far from the foot of it that line stands)
    g.t = 0, g.phase = 0, g.y = f.y;
}
void Stage::scaling(Actor& a, float dt, Fx& fx) {
    Guide& g = a.guide;
    Body& b = phys.bodies[size_t(a.body)];
    Mind& m = a.e.mind;
    auto hold = [&](vec3 ft, quat q) { b.held = true, b.through = true, b.grip = {}, b.targetQ = q, b.target = ft + rotate(q, a.e.centre() * 0.001f), b.holdForce = 1.8f, b.holdTorque = 0.035f, b.holdRate = 20, b.holdRateQ = 12, b.mask = 0; };
    auto done = [&] { b.mask = 1, letGo(a), b.v = b.w = {}; };
    const float strong = (0.5f + 0.5f * a.e.blood) * (1 - 0.35f * m.phys[FATIGUE]) * (a.e.hands() == 1 ? 0.7f : a.e.hands() ? 1.f : 0.45f);
    if (g.kind == Guide::Slip) {                                   // on its back, feet first
        const float L = flat(g.along - g.at), pace = 0.045f, u = sat((g.t - 0.9f) * pace / std::max(L, 0.01f));
        const float down = smooth(0, 0.8f, g.t) * (1 - smooth(0, 0.8f, g.t - 0.9f - L / pace));
        const quat q = axisAngle({0, 1, 0}, g.yaw + PI) * axisAngle({1, 0, 0}, -0.5f * PI * down);
        hold(lerp(g.at, g.along, u) + vec3{0, 0.009f * down, 0}, q);
        act(a, Act::Brace, foot(a), 0.8f, 0.2f);
        if (g.t > 1.8f + L / pace) done();
        return;
    }
    const vec3 low = g.dir > 0 ? g.at : g.along, high = g.dir > 0 ? g.along : g.at;
    vec3 in{high.x - low.x, 0, high.z - low.z};
    in = length(in) > 1e-4f ? normalize(in) : vec3{0, 0, 1};
    const vec3 line = low + in * g.q.x;
    const quat face_ = axisAngle({0, 1, 0}, std::atan2(in.x, in.z));
    auto hands = [&](float y) {
        Order o{Act::Climb, {}, 1.4f, 0.25f, {}, true};
        for (int k = 0; k < 2; k++) {
            const float ph = g.stroke * 0.5f + (k ? 0.5f : 0.f), fr = ph - std::floor(ph);
            const vec3 side = cross(vec3{0, 1, 0}, in) * (k ? -0.0095f : 0.0095f);
            (k ? o.target2 : o.target) = vec3{line.x, std::min(y + 0.055f + 0.014f * (fr < 0.5f ? smooth(0, 0.35f, fr) * 1.6f : lerp(1.6f, -0.4f, (fr - 0.5f) * 2)), high.y + 0.003f), line.z} + in * 0.0115f + side;
        }
        a.order = o;
    };
    if (g.phase == 0) {                                            // to the foot of the wall, or backwards to the edge
        const vec3 to = g.dir > 0 ? vec3{line.x, low.y, line.z} : vec3{line.x, high.y, line.z};
        const float T = 0.35f + flat(to - g.at) / 0.05f;
        hold(lerp(g.at, to, smooth(0.15f, T, g.t)) + vec3{0, 0.0015f, 0}, face_), hands(g.dir > 0 ? low.y : high.y - 0.05f);
        if (g.t > T + 0.15f) g.phase = 1, g.t = 0, g.y = to.y;
    } else if (g.phase == 1) {
        const float was = std::floor(g.stroke);
        g.stroke += dt * 1.7f * strong;
        g.y += float(g.dir) * dt * 0.050f * strong * (0.35f + 1.3f * sq(std::sin(PI * g.stroke)));
        const float goal = g.dir > 0 ? high.y + 0.002f : low.y + 0.0015f;
        const bool there = g.dir > 0 ? g.y >= goal : g.y <= goal;
        if (there) g.y = goal;
        hold({line.x, g.y, line.z}, face_ * axisAngle({0, 0, 1}, 0.05f * std::sin(PI * g.stroke))), hands(g.y);
        if (std::floor(g.stroke) != was) {
            fx.play(Snd::Rub, foot(a), 0.10f, rng.range(0.8f, 1.1f)), m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.006f);
            if (a.speaking <= 0 && m.why.due(0.10f)) cry(a, Voice::Effort, 0.2f, fx);
            // tired arms let go sooner or later
            if (high.y - low.y > 0.2f && m.why.due(0.0015f + 0.03f * sq(m.phys[FATIGUE]) + 0.02f * m.phys[TREMOR] + (a.e.hands() == 1 ? 0.02f : 0.f))) { b.mask = 1, letGo(a), feel(a, S_FALL, 0.7f), lostHold_++; return; }
        }
        if (there) g.phase = 2, g.t = 0;
    } else {
        const vec3 end = g.along;
        const float T = std::max(flat(end - line) / 0.05f, 0.25f);
        hold(lerp(vec3{line.x, end.y, line.z}, end, smooth(0, T, g.t)) + vec3{0, 0.002f, 0}, face_);
        act(a, Act::Brace, foot(a), 0.8f, 0.2f);
        if (g.t > T + 0.2f) done();
    }
}
// ------------------------------------------------------------------------------------------------- on foot, before our eyes
bool Stage::journey(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Tour& t = a.tour;
    Mind& m = a.e.mind;
    const vec3 f = foot(a);
    if (a.guide.kind != Guide::None) return true;
    if (!t.away()) {                                               // makes up its mind, and says so
        if (w.step == 0) {
            const int to = wish(a);
            if (to < 0 || !setOut(a, to, 0, -1)) { w.finish(m, -0.2f), t.rest = 60; return true; }
            t.leg = Tour::Home, w.step = 1, w.t = 0;
            act(a, Act::ChinRub, shoulder(a), 1, 1.6f), talk(a, Topic::PlanSolo, 0.45f, fx), solo_++;
        }
        if (w.t > 2.2f) t.leg = Tour::Out;
        return true;
    }
    t.at = f, w.t = std::min(w.t, 30.f);
    if (storeyOf(f) >= 0) {                                        // first out of the glass house
        const TankPlan& tp = planAt(f);
        if (!cageAt(f).door) { t.leg = Tour::Home, w.finish(m, -0.4f); return true; }
        travel(a, {tp.x0, tp.level(0), tp.d / 2 + 0.09f}, 0.02f, dt, fx, 0.4f);
        return true;
    }
    if (t.leg == Tour::There) { sights(a, dt, fx); return true; }
    if (t.leg == Tour::Lost && t.path.empty()) { const auto& n = net().to[size_t(crossing(f))]; t.path = {uint16_t(crossing(f)), n[size_t(m.why.turn(int(n.size())))].first}, t.step = 1; }
    if (size_t(t.step) >= t.path.size()) { arrived(a, fx); return true; }
    // it has lost its hold and fallen, or somebody has carried it off: from here the way is another
    if (!a.air && t.path.size() > 1) {
        const vec3 q = poi::NODE[t.path[size_t(t.step)]], p = poi::NODE[t.path[size_t(std::max(t.step - 1, 0))]];
        const bool off = std::fabs(q.y - f.y) > 0.25f && std::fabs(p.y - f.y) > 0.25f, under = std::fabs(q.y - f.y) > 0.25f && t.step > 0 && flat(p - f) > 1.2f + 0.5f * flat(q - p);
        if (off || under) {
            std::vector<uint16_t> way_;
            if (route(crossing(f), t.path.back(), way_) && way_.size() > 0) { t.path = std::move(way_), t.step = 0, t.stuck = 0, detours_++; return true; }
        }
    }
    const vec3 to = poi::NODE[t.path[size_t(t.step)]];
    const uint8_t kind = t.step > 0 ? wayOf(t.path[size_t(t.step) - 1], t.path[size_t(t.step)]) : uint8_t(poi::WALK);
    // the others are not to be left behind
    if (t.party >= 0 && t.party != a.e.id) if (const Actor* k = find(t.party); k && k->tour.away() && k->body >= 0 && k->tour.step < t.step && flat(foot(*k) - f) > 0.5f) { a.regard = shoulder(*k), a.regardT = 1; return true; }
    if (kind == poi::SLIP && flat(to - f) < 1.5f) { scale(a, to, true), t.step++, t.node = int16_t(t.path[size_t(t.step) - 1]); return true; }
    if (kind == poi::CLIMB && std::fabs(to.y - f.y) > 0.05f && t.step > 0 && flat(poi::NODE[t.path[size_t(t.step) - 1]] - f) < 0.06f) { scale(a, to, false), t.step++, t.node = int16_t(t.path[size_t(t.step) - 1]); return true; }
    if (flat(to - f) < (kind == poi::CLIMB || wayNext(t) != poi::WALK ? 0.045f : 0.12f) && std::fabs(to.y - f.y) < 0.35f) { t.node = int16_t(t.path[size_t(t.step)]), t.step++, t.stuck = 0; return true; }
    // a kerb, a step, the edge of a mat: up or down it with the hands
    const vec3 d = normalize(vec3{to.x - f.x, 0, to.z - f.z});
    if (!a.air && !a.lying && flat(phys.bodies[size_t(a.body)].v) < 0.2f) {
        const float wall = phys.cast(f + vec3{0, 0.016f, 0}, d, 0.040f, [](int) { return true; });
        if (wall >= 0) {
            const vec3 over = f + d * (wall + 0.032f);
            const float top = phys.cast(over + vec3{0, 0.40f, 0}, {0, -1, 0}, 0.42f, [](int) { return true; });
            if (top >= 0 && 0.40f - top > 0.010f && 0.40f - top < 0.34f && phys.cast(f + vec3{0, 0.40f - top + 0.02f, 0}, d, wall + 0.05f, [](int) { return true; }) < 0) { scale(a, {over.x, f.y + 0.40f - top, over.z}, false); return true; }
        } else {
            const vec3 ahead = f + d * 0.042f;
            const float drop = phys.cast(ahead + vec3{0, 0.01f, 0}, {0, -1, 0}, 0.36f, [](int) { return true; });
            if (drop > 0.030f) { scale(a, {ahead.x, f.y + 0.01f - drop, ahead.z}, false); return true; }
        }
    }
    const float L = flat(to - f);
    travel(a, L > 0.6f ? f + d * 0.6f + vec3{0, 0, 0} : vec3{to.x, f.y, to.z}, 0.03f, dt, fx, 0.55f + 0.3f * m.emo[FEAR]);
    if (flat(f - a.will.was) > 0.05f) a.will.was = f, t.stuck = 0, w.stuck = 0;
    if ((t.stuck += dt) > 9) {                                     // no way through: round the other side of it
        t.stuck = 0, w.stuck = 0, detours_++;
        if (++t.hops > 6) t.hops = 0, t.step = std::min(t.step + 1, int(t.path.size()));
        else { const vec3 side = cross(vec3{0, 1, 0}, d) * (m.why.turn(2) ? 0.10f : -0.10f); scale(a, onFloor(f + side - d * 0.02f, f), true); }
    }
    return true;
}
uint8_t Stage::wayNext(const Tour& t) { return size_t(t.step) + 1 < t.path.size() ? wayOf(t.path[size_t(t.step)], t.path[size_t(t.step) + 1]) : uint8_t(poi::WALK); }
// It is where it wanted to be: stands there, looks, tells the others, has something to eat where there is something.
void Stage::sights(Actor& a, float dt, Fx& fx) {
    Tour& t = a.tour;
    Mind& m = a.e.mind;
    if (t.t <= 0) { t.leg = Tour::There, t.t = 25 + 40 * m.trait[CURIOUS]; if (t.goal >= 0) takeIn(a, t.goal, fx); }
    t.t -= dt;
    if (t.goal >= 0) {
        const Spot s = Spot(poi::ALL[t.goal].spot);
        a.regard = poi::ALL[t.goal].look, a.regardT = 1;
        if ((s == Spot::Kitchen || s == Spot::Shop || s == Spot::Park || s == Spot::Grounds) && m.hunger > 2) { m.eat(dt * 0.25f); if (s == Spot::Kitchen) a.stole |= 1; }      // crumbs, drops from a tap, what has fallen down
    }
    m.add(JOY, dt * 0.012f), m.ease(dt * 0.05f);
    if (a.body >= 0 && a.order.left <= 0 && m.why.builds(dt * 0.12f)) act(a, anyOf(a, {Act::Peer, Act::ArmsWide, Act::HandsHips, Act::Point}), a.regard, 1, 2.4f);
    if (t.t > 0) return;
    t.t = 0;
    // on to the next thing, or home: that depends on strength, hunger, courage and how much it has left to see
    const float more = 0.45f + 0.5f * m.trait[CURIOUS] + 0.3f * a.aims.pull[size_t(life::Goal::Travel)] - 0.16f * float(t.seen) - 0.5f * m.phys[FATIGUE] - 0.4f * sat(m.starved()) - 0.5f * m.emo[FEAR] - (t.party == a.e.id ? 0.f : 0.6f);
    if (t.den >= 0) { t.leg = Tour::Vagrant; return; }
    if (m.why.due(sat(more)) && (t.party == a.e.id || t.party < 0)) if (const int k = wish(a); k >= 0 && setOut(a, k, t.plan, t.party)) { for (Actor* o : party(a)) if (o != &a) setOut(*o, k, t.plan, a.e.id); return; }
    if (t.party >= 0 && t.party != a.e.id) if (const Actor* k = someone(t.party); k && k->tour.away() && k->tour.leg != Tour::Back) { if (k->tour.goal != t.goal && k->tour.goal >= 0) setOut(a, k->tour.goal, t.plan, t.party); else t.t = 5; return; }
    turnBack(a);
    if (a.speaking <= 0 && a.body >= 0) talk(a, Topic::PlanBack, 0.35f, fx);
}
// The first time it sees a thing of that sort, there is something to tell.
int Stage::sightEvent(Spot s) const {
    using namespace says::Tide;
    switch (s) {
        case Spot::Sky: return Sky; case Spot::Sun: return Sun; case Spot::Endless: case Spot::FirstRoof: case Spot::Buildings: return View; case Spot::People: return Crowd; case Spot::Signs: return Sign;
        case Spot::Exhaust: return Fumes; case Spot::Shop: case Spot::Glass: return Lights; case Spot::Grounds: case Spot::Park: return Grass; case Spot::Cars: case Spot::Road: return CarSeen; case Spot::Balcony: return Sun;
        case Spot::Memorable: case Spot::Living: case Spot::Kitchen: return Fun; case Spot::Drain: return Danger; default: return -1;
    }
}
void Stage::arrived(Actor& a, Fx& fx) {
    Tour& t = a.tour;
    Mind& m = a.e.mind;
    if (t.leg == Tour::War) { t.t += 0.016f; return; }              // they wait for the others
    if (t.leg == Tour::Back) {                                     // home again
        t.leg = Tour::Home, t.path.clear(), t.rest = 90 + 120 * m.trait[LAZY], t.party = -1, t.goal = -1, homecomings_++, a.stole |= uint8_t(m.trust > 0.1f ? 2 : 0);          // it went without a word to him
        m.add(JOY, 0.4f), m.add(RELIEF, 0.6f), m.ease(4), m.social = std::min(0.97f, m.social + 0.05f);
        if (a.body >= 0) talk(a, Topic::HomeAgain, 0.6f, fx), came[D_JOURNEY][1]++, a.will.busy && a.will.now.deed == D_JOURNEY ? a.will.finish(m, 1) : void();
        a.tale = {S_ESCAPED, a.e.id, 0.6f, 0}, befalls(a, says::Tide::CameHome, 0.45f);
        return;
    }
    if (t.leg == Tour::Lost) {                                     // is there anything here it knows?
        t.path.clear(), t.step = 0;
        const vec3 f = a.body >= 0 ? foot(a) : t.at;
        bool knows = false;
        for (const life::Known& k : a.atlas.all) knows |= k.site == HOME && k.times > 0 && flat(k.p - f) < 7 && std::fabs(k.p.y - f.y) < 1.5f;
        if (knows || ++t.hops > 45) { t.hops = 0, tide(a, says::Tide::FoundWay, a.e.id, f, 0.6f), t.told = false, turnBack(a); if (a.body >= 0) talk(a, Topic::PlanBack, 0.4f, fx); return; }
        m.stress += 0.25f, m.add(FEAR, 0.03f), m.add(LONELY, 0.04f);
        if (a.body >= 0 && a.speaking <= 0 && m.why.due(0.3f)) talk(a, Topic::LostWay, 0.4f, fx);
        return;
    }
    if (t.leg == Tour::Vagrant) { t.path.clear(), t.step = 0; return; }
    t.leg = Tour::There, t.t = 0, sights(a, 0.01f, fx), reached_++;
}
std::vector<Actor*> Stage::party(const Actor& lead) {
    std::vector<Actor*> v;
    for (auto& a : actors) if (!a->e.dead && a->tour.away() && a->tour.party == lead.e.id) v.push_back(a.get());
    for (auto& a : rovers) if (!a->e.dead && a->tour.away() && a->tour.party == lead.e.id) v.push_back(a.get());
    return v;
}
Actor* Stage::someone(int id) {
    if (Actor* a = find(id)) return a;
    for (auto& a : rovers) if (a->e.id == id) return a.get();
    return nullptr;
}
// ------------------------------------------------------------------------------------------------- out of sight
// Leaves the stage and goes on as a point on the map; and comes back before our eyes.
void Stage::outOfSight(int id) {
    Actor* a = find(id);
    if (!a) return;
    Tour& t = a->tour;
    t.at = foot(*a);
    auto up = take(id);
    if (!t.away()) turnBack(*up), t.at = up->tour.at;             // left somewhere by the hand: it wants to go home, if it knows where that is
    rovers.push_back(std::move(up));
}
bool Stage::inSight(size_t i) {
    Actor& a = *rovers[i];
    Tour& t = a.tour;
    if (t.leg == Tour::Down || t.leg == Tour::Prey) return false;
    const float drop = phys.cast(t.at + vec3{0, 0.3f, 0}, {0, -1, 0}, 1.5f, [](int) { return true; });
    if (drop < 0) return false;
    const vec3 p{t.at.x, t.at.y + 0.302f - drop, t.at.z};
    for (auto& o : actors) if (len2(foot(*o) - p) < sq(0.045f)) return false;
    if (t.path.size() > size_t(t.step) && t.step > 0 && wayOf(t.path[size_t(t.step) - 1], t.path[size_t(t.step)]) == poi::CLIMB) return false;      // not in the middle of a wall
    auto up = std::move(rovers[i]);
    rovers.erase(rovers.begin() + long(i));
    const vec3 d = t.path.size() > size_t(t.step) ? poi::NODE[t.path[size_t(t.step)]] - p : vec3{0, 0, 1};
    Actor& n = spawn(std::move(up), p, std::atan2(d.x, d.z));
    n.place = AT_HOME, n.penT = 0, n.freeT = 5;
    if (!n.e.dead && t.leg != Tour::Vagrant) queue(n, D_JOURNEY, -1, -1, true, p, 1);
    return true;
}
void Stage::drift(Actor& a, float dt, Fx& fx) {
    Tour& t = a.tour;
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead) return;
    // it goes on living: gets hungry, bleeds, calms down
    t.tick += dt;
    if (t.tick > 0.5f) {
        Context c = e.context(AT_HOME);
        c.dt = t.tick, c.day = day, c.now = now(), c.dark = e.sees() ? dark : 1.f, c.company = float(party(a).size());
        m.tick(c), e.innards(t.tick), m.blind = e.sees() == 0;
        if (t.bug > 0) e.blood -= t.tick * 0.00025f, t.bug += t.tick / 60, m.stress += t.tick * 0.004f;      // something is drinking
        if (t.bug > 9) t.bug = 0;
        aiming(a, t.tick);
        t.tick = 0;
        if (e.blood < rules::BLOOD_FATAL) { perish(a, -1, fx); return; }
    }
    if (t.leg == Tour::Prey) return;
    const float pace = FAR_PACE * (0.35f + 0.65f * e.blood) * (e.sees() ? 1.f : 0.25f) * (m.phys[AWAKE] < 0.3f ? 0.f : 1.f);
    if (t.leg == Tour::Down) { down(a, dt, fx); return; }
    if (t.leg == Tour::There) { sights(a, dt, fx); return; }
    if (t.leg == Tour::Vagrant || t.leg == Tour::Home) { t.leg = Tour::Vagrant, vagrant(a, dt, fx); if (t.path.empty()) return; }
    if (t.leg == Tour::Lost && t.path.empty()) { const int at = crossing(t.at); const auto& n = net().to[size_t(at)]; t.path = {uint16_t(at), n[size_t(m.why.turn(int(n.size())))].first}, t.step = 1; }
    if (size_t(t.step) >= t.path.size()) { arrived(a, fx); return; }
    const vec3 to = poi::NODE[t.path[size_t(t.step)]], d = to - t.at;
    const uint8_t kind = t.step > 0 ? wayOf(t.path[size_t(t.step) - 1], t.path[size_t(t.step)]) : uint8_t(poi::WALK);
    // the first ones wait at the crossings for the last
    if (t.party >= 0) for (Actor* o : party(someoneOr(t.party, a))) if (o != &a && o->tour.leg == t.leg && o->tour.path.size() == t.path.size() && o->tour.step < t.step - 1) return;
    const float go = dt * (kind == poi::CLIMB ? FAR_CLIMB : pace), L = length(d);
    if (go < L) { t.at += d * (go / L); return; }
    t.at = to, t.node = int16_t(t.path[size_t(t.step)]), t.step++;
    // what lies by the wayside
    for (int i = 0; i < poi::OUTSIDE; i++) if (i != t.goal && flat(poi::ALL[i].p - to) < 1.6f && std::fabs(poi::ALL[i].p.y - to.y) < 0.4f) { takeIn(a, i, fx); break; }
    if (net().inlet[size_t(t.node)] && t.leg != Tour::Back && t.leg != Tour::War && m.why.due(0.10f + 0.25f * m.trait[CURIOUS] + 0.5f * m.emo[PANIC])) { fallsIn(a); return; }
    // whoever has not been out here before takes a wrong turning somewhere
    if (t.leg == Tour::Back && t.at.y < STREET && t.party == a.e.id && m.why.due(0.012f * (1.4f - m.trait[MEMORY]) * (e.sees() ? 1.f : 6.f) / (1 + 0.15f * float(a.atlas.outside())))) t.leg = Tour::Lost, t.path.clear(), t.step = t.hops = 0, strayed_++;
}
// ------------------------------------------------------------------------------------------------- drains
// Between the bars, down into the dark. Below there are pipes from one grating to the next; without light nobody knows which way.
void Stage::fallsIn(Actor& a) {
    Tour& t = a.tour;
    t.leg = Tour::Down, t.hops = 0, t.path.clear(), t.t = 4 + a.e.mind.why.range(0, 5), t.goal = t.goal, drains_++;
    befalls(a, says::Tide::DrainFall, 0.85f, 1.5f), a.e.mind.add(FEAR, 0.45f), a.e.mind.add(PANIC, 0.25f), a.e.mind.stress += 3, a.e.dirt = sat(a.e.dirt + 0.3f);
    int k = 0;
    for (int i = 1; i < poi::DRAINS; i++) if (length(poi::NODE[poi::DRAIN[i]] - t.at) < length(poi::NODE[poi::DRAIN[k]] - t.at)) k = i;
    t.node = int16_t(k), t.at = poi::NODE[poi::DRAIN[k]] - vec3{0, 0.45f, 0};
}
void Stage::down(Actor& a, float dt, Fx& fx) {
    Tour& t = a.tour;
    Mind& m = a.e.mind;
    m.stress += dt * 0.05f, m.emo[FEAR] = std::max(m.emo[FEAR], 0.35f);
    if ((t.t -= dt) > 0) return;
    // the next pipe, with the water: it never carries anybody back to where he has been
    int next = t.node;
    float best = 1e9f;
    for (int i = 0; i < poi::DRAINS; i++) if (i != t.node && std::find(t.path.begin(), t.path.end(), uint16_t(i)) == t.path.end()) if (const float d = length(poi::NODE[poi::DRAIN[i]] - poi::NODE[poi::DRAIN[t.node]]) * (0.7f + 0.9f * m.why.lean(uint32_t(i * 77 + t.hops * 1313))); d < best) best = d, next = i;
    if (t.path.size() + 3 > size_t(poi::DRAINS)) t.path.clear();
    t.path.push_back(uint16_t(t.node)), t.hops++, t.node = int16_t(next), t.at = poi::NODE[poi::DRAIN[next]] - vec3{0, 0.45f, 0}, t.t = best / 0.35f;
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.03f);
    // light above it, and strength enough to climb up to it
    const float odds = t.hops < 3 ? 0.f : 0.12f + 0.05f * float(t.hops) + 0.15f * m.trait[AGILE] + 0.1f * m.trait[CLEVER];
    if (a.e.hands() && m.why.due(sat(odds))) {
        if (!t.path.empty()) if (const vec3 in = poi::NODE[t.path[0]], out = poi::NODE[poi::DRAIN[next]]; length(out - HOME_DOOR) < length(in - HOME_DOOR) - 4) tide(a, says::Tide::Shortcut, a.e.id, out, 0.7f);      // it comes up nearer to home than it went down
        t.at = poi::NODE[poi::DRAIN[next]], t.leg = Tour::Lost, t.path.clear(), t.step = 0, t.t = 0, climbed_++;
        m.add(RELIEF, 0.7f), m.add(JOY, 0.4f), m.ease(1), visit(a, Spot::Drain, -1, t.at, 3), tide(a, says::Tide::DrainOut, a.e.id, t.at, 0.8f);
        if (a.atlas.find(Spot::Roadside, HOME, t.at, 9) || a.atlas.find(Spot::Road, HOME, t.at, 9)) turnBack(a);
    }
    (void)fx;
}
// ------------------------------------------------------------------------------------------------- without a home
void Stage::vagrant(Actor& a, float dt, Fx& fx) {
    Tour& t = a.tour;
    Mind& m = a.e.mind;
    if (!t.path.empty()) return;
    if ((t.t -= dt) > 0) { m.eat(dt * 0.06f); return; }
    t.t = 20 + 50 * m.trait[LAZY];
    // strolls about its quarter: food, a place in the sun, others
    if (t.den < 0) t.den = int16_t(int(a.e.id * 7919u % uint32_t(poi::OUTSIDE)));
    int best = -1;
    float top = -1e9f;
    for (int i = 0; i < poi::OUTSIDE; i++) {
        const float d = flat(poi::ALL[i].p - poi::ALL[t.den].p);
        if (d > 18 || Spot(poi::ALL[i].spot) == Spot::Drain) continue;
        const Spot s = Spot(poi::ALL[i].spot);
        const float v = m.why.lean(uint32_t(i) * 31337u + uint32_t(t.hops)) + (s == Spot::Shop || s == Spot::Park ? 0.4f * sat(m.starved() + 0.3f) : 0.f) - (s == Spot::Road ? 0.6f : 0.f) - 0.02f * d;
        if (v > top) top = v, best = i;
    }
    t.hops++;
    std::vector<uint16_t> p;
    if (best >= 0 && route(crossing(t.at), crossing(poi::ALL[best].p), p)) t.path = std::move(p), t.step = 0, t.goal = int16_t(best);
    (void)fx;
}
// It is over with it, out there. Whoever was with it knows; the others only find that it does not come back.
void Stage::perish(Actor& a, int by, Fx& fx) {
    if (a.e.dead) return;
    if (a.body >= 0) { kill(a, fx); return; }
    a.e.dead = true, a.e.blood = std::min(a.e.blood, 0.2f), a.e.mind.phys[AWAKE] = 0, deaths++, fallen_++;
    a.tour.gps = false;                                            // nothing comes from it any more
    for (Actor* o : party(a)) if (o != &a) o->e.mind.feel(bond(*o, a.e.id) > 0.3f ? S_FRIEND_DEAD : S_SEE_DEATH, 1, a.e.id), tide(*o, says::Tide::Died, a.e.id, a.tour.at, 1), o->tidings.back().beast = by >= 0, learnt(*o, Ken::Deed, a.e.id, says::News::Gone, a.tour.at, true, -1);
    (void)by;
}
// ------------------------------------------------------------------------------------------------- all of them
void Stage::roam(float dt, Fx& fx) {
    if (site != HOME) return;
    for (size_t i = 0; i < actors.size(); i++) {                   // too far away to be seen
        Actor& a = *actors[i];
        a.tour.rest = std::max(0.f, a.tour.rest - dt);
        if (a.held || a.air || a.guide.kind != Guide::None || a.talking >= 0) continue;
        const vec3 f = foot(a);
        const bool out = f.y < STREET || f.x > 2.9f || f.x < -5 || f.z > 4.6f || f.z < -6.6f;
        if (length(f - watcher) > GONE_R && (out || (a.tour.away() && storeyOf(f) < 0 && f.y < lo.y - 0.05f)) && !(a.e.dead && !out)) outOfSight(a.e.id), i--;
    }
    for (size_t i = 0; i < rovers.size(); i++) {
        Actor& a = *rovers[i];
        a.tour.wait = std::max(0.f, a.tour.wait - dt);
        drift(a, dt, fx);
        const bool in = a.tour.at.y > STREET;
        if (a.tour.wait <= 0 && length(a.tour.at - watcher) < (in ? 8.f : NEAR_R)) { if (inSight(i)) i--; else a.tour.wait = 1; }
        else if (a.tour.leg == Tour::Home && !a.e.dead) {           // back on the table while nobody was looking
            a.tour.at = poi::NODE[poi::TABLE_NODE];
            if (inSight(i)) i--; else a.tour.wait = 1;
        }
    }
    traffic(dt, fx), people(dt, fx), play(dt, fx), tend(dt, fx), mishaps(dt, fx), fauna(dt, fx);
}
// A night out there.
void Stage::roamNight(Fx& fx) {
    for (auto& up : rovers) {
        Actor& a = *up;
        Tour& t = a.tour;
        if (a.e.dead) { a.e.deadDays += 1; continue; }
        Mind& m = a.e.mind;
        t.days++, m.hunger += 5, m.eat(3 + 3 * m.trait[CLEVER]);
        a.e.night(AT_HOME, 0.4f, 0.1f, 0.1f, int(party(a).size()));
        // it sleeps somewhere, and goes on: a night is long enough for the rest of most ways
        if (t.leg == Tour::Out || t.leg == Tour::There) turnBack(a);
        for (int k = 0; k < 4000 && !a.e.dead && (t.leg == Tour::Back || t.leg == Tour::Lost || t.leg == Tour::Down || (t.leg == Tour::War && size_t(t.step) < t.path.size())) && k * 0.5f < 900; k++) drift(a, 0.5f, fx);
    }
    std::erase_if(rovers, [&](const std::unique_ptr<Actor>& a) { return a->e.dead && a->e.deadDays > 9; });
    faunaNight();
}
