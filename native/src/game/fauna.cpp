// What else is out there. Cars go their rounds and see nothing that is seven centimetres tall. Forty kinds of animals live in the town with
// homes, mates and young; they eat one another, starve, breed and move in again. To most of them an eraser is something that moves and can
// be carried off.
#include "game/place.h"
#include "game/poi.h"
#include "game/road.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Beast;
using life::Spot;
using life::Tour;
using phys::Body;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float wrapPi(float a) { return std::remainder(a, 2 * PI); }
constexpr float STREET = -2.5f;

// ================================================================================================= cars
namespace {
struct Pose { float x, y, h; };                                    // Blender's plane: x east, y north; heading in degrees, 0 east
struct Bit_ { vec3 p; float h, v; bool back; float stop; };        // every quarter of a metre of a round
struct Round { std::vector<Bit_> at; };
// One stretch from pose to pose, forwards or backwards; `stop`: stands so long at its end.
void leg(Round& r, Pose a, Pose b, bool back = false, float stop = 0) {
    const float L = std::hypot(b.x - a.x, b.y - a.y), g = back ? -1.f : 1.f, ha = a.h * PI / 180, hb = b.h * PI / 180;
    const vec2 p0{a.x, a.y}, p3{b.x, b.y}, p1{a.x + g * std::cos(ha) * L * 0.38f, a.y + g * std::sin(ha) * L * 0.38f}, p2{b.x - g * std::cos(hb) * L * 0.38f, b.y - g * std::sin(hb) * L * 0.38f};
    const int n = std::max(2, int(L * 1.05f / 0.25f));
    for (int i = 1; i <= n; i++) {
        const float t = float(i) / float(n), u = 1 - t;
        const vec2 p{u * u * u * p0.x + 3 * u * u * t * p1.x + 3 * u * t * t * p2.x + t * t * t * p3.x, u * u * u * p0.y + 3 * u * u * t * p1.y + 3 * u * t * t * p2.y + t * t * t * p3.y};
        const vec2 d{3 * u * u * (p1.x - p0.x) + 6 * u * t * (p2.x - p1.x) + 3 * t * t * (p3.x - p2.x), 3 * u * u * (p1.y - p0.y) + 6 * u * t * (p2.y - p1.y) + 3 * t * t * (p3.y - p2.y)};
        r.at.push_back({{p.x, 0, -p.y}, std::atan2(g * d.y, g * d.x), back ? 1.3f : 8.3f, back, i == n ? stop : 0});
    }
}
// Turns round where the road ends, in three moves. a: where it arrives, in its own lane.
Pose about(Round& r, Pose a) {
    const float c = std::cos(a.h * PI / 180), s = std::sin(a.h * PI / 180);
    auto at = [&](float f, float right, float turn) { return Pose{a.x + c * f + s * right, a.y + s * f - c * right, a.h - turn}; };
    const Pose p = at(3.3f, 2.5f, 72), q = at(2.7f, 0.6f, 118), e = at(-2.4f, 3, 180);
    leg(r, a, p, false, 0.7f), leg(r, p, q, true, 0.7f), leg(r, q, e);
    return e;
}
const std::vector<Round>& rounds() {
    static const std::vector<Round> all = [] {
        std::vector<Round> v(6);
        {   // from the shop to the works and back
            Round& r = v[0];
            const Pose shop{-41.85f, 8.0f, 270}, yard{-79.1f, 27.4f, 90};
            leg(r, shop, {-38.2f, 12.5f, 180}, true, 0.8f), leg(r, {-38.2f, 12.5f, 180}, {-75.2f, 12.5f, 180}), leg(r, {-75.2f, 12.5f, 180}, {-79.1f, 16.8f, 90}), leg(r, {-79.1f, 16.8f, 90}, yard, false, 45);
            leg(r, yard, {-83.0f, 22.4f, 0}, true, 0.8f), leg(r, {-83.0f, 22.4f, 0}, {-79.3f, 18.6f, 270}), leg(r, {-79.3f, 18.6f, 270}, {-76.0f, 15.5f, 0}), leg(r, {-76.0f, 15.5f, 0}, {-45.9f, 15.5f, 0});
            leg(r, {-45.9f, 15.5f, 0}, {-41.85f, 11.4f, 270}), leg(r, {-41.85f, 11.4f, 270}, shop, false, 60);
        }
        // The road round the town is driven on the outside one way and on the inside the other way; the streets of the town run into it.
        {   // main street, along the river, the north side, the crossing street: always to the left
            Round& r = v[1];
            leg(r, {-46, 15.5f, 0}, {93.3f, 15.5f, 0}), leg(r, {93.3f, 15.5f, 0}, {98.5f, 20.7f, 90}), leg(r, {98.5f, 20.7f, 90}, {98.5f, 89.3f, 90}), leg(r, {98.5f, 89.3f, 90}, {93.3f, 94.5f, 180});
            leg(r, {93.3f, 94.5f, 180}, {-51.3f, 94.5f, 180}), leg(r, {-51.3f, 94.5f, 180}, {-56.5f, 89.3f, 270}), leg(r, {-56.5f, 89.3f, 270}, {-56.5f, 18.8f, 270}), leg(r, {-56.5f, 18.8f, 270}, {-53.2f, 15.5f, 0}), leg(r, {-53.2f, 15.5f, 0}, {-46, 15.5f, 0});
        }
        {   // and the same in the south west
            Round& r = v[2];
            leg(r, {-70, 12.5f, 180}, {-133.3f, 12.5f, 180}), leg(r, {-133.3f, 12.5f, 180}, {-138.5f, 7.3f, 270}), leg(r, {-138.5f, 7.3f, 270}, {-138.5f, -61.3f, 270}), leg(r, {-138.5f, -61.3f, 270}, {-133.3f, -66.5f, 0});
            leg(r, {-133.3f, -66.5f, 0}, {-64.7f, -66.5f, 0}), leg(r, {-64.7f, -66.5f, 0}, {-59.5f, -61.3f, 90}), leg(r, {-59.5f, -61.3f, 90}, {-59.5f, 9, 90}), leg(r, {-59.5f, 9, 90}, {-63, 12.5f, 180}), leg(r, {-63, 12.5f, 180}, {-70, 12.5f, 180});
        }
        {   // the lane behind the houses, north, round by the river and back along main street
            Round& r = v[3];
            const Pose e = about(r, {33, -9, 0});
            leg(r, e, {-56, -11, 180}), leg(r, {-56, -11, 180}, {-59.5f, -7.4f, 90}), leg(r, {-59.5f, -7.4f, 90}, {-59.5f, 89.9f, 90}), leg(r, {-59.5f, 89.9f, 90}, {-51.9f, 97.5f, 0}), leg(r, {-51.9f, 97.5f, 0}, {95.5f, 97.5f, 0}), leg(r, {95.5f, 97.5f, 0}, {101.5f, 91.5f, 270});
            leg(r, {101.5f, 91.5f, 270}, {101.5f, 20.6f, 270}), leg(r, {101.5f, 20.6f, 270}, {93.4f, 12.5f, 180}), leg(r, {93.4f, 12.5f, 180}, {-51.3f, 12.5f, 180}), leg(r, {-51.3f, 12.5f, 180}, {-56.5f, 7.3f, 270});
            leg(r, {-56.5f, 7.3f, 270}, {-56.5f, -5.6f, 270}), leg(r, {-56.5f, -5.6f, 270}, {-53, -9, 0}), leg(r, {-53, -9, 0}, {33, -9, 0});
        }
        {   // all the way round, on the outside
            Round& r = v[4];
            leg(r, {-136, 97.5f, 0}, {95.5f, 97.5f, 0}), leg(r, {95.5f, 97.5f, 0}, {101.5f, 91.5f, 270}), leg(r, {101.5f, 91.5f, 270}, {101.5f, -63.5f, 270}), leg(r, {101.5f, -63.5f, 270}, {95.5f, -69.5f, 180});
            leg(r, {95.5f, -69.5f, 180}, {-135.5f, -69.5f, 180}), leg(r, {-135.5f, -69.5f, 180}, {-141.5f, -63.5f, 90}), leg(r, {-141.5f, -63.5f, 90}, {-141.5f, 91.5f, 90}), leg(r, {-141.5f, 91.5f, 90}, {-136, 97.5f, 0});
        }
        {   // over the bridge, south about the town, and out again
            Round& r = v[5];
            const Pose e = about(r, {188, 15.5f, 0});
            leg(r, e, {106.7f, 12.5f, 180}), leg(r, {106.7f, 12.5f, 180}, {101.5f, 7.3f, 270}), leg(r, {101.5f, 7.3f, 270}, {101.5f, -63.5f, 270}), leg(r, {101.5f, -63.5f, 270}, {95.5f, -69.5f, 180}), leg(r, {95.5f, -69.5f, 180}, {-135.5f, -69.5f, 180});
            leg(r, {-135.5f, -69.5f, 180}, {-141.5f, -63.5f, 90}), leg(r, {-141.5f, -63.5f, 90}, {-141.5f, 91.5f, 90}), leg(r, {-141.5f, 91.5f, 90}, {-136, 97.5f, 0}), leg(r, {-136, 97.5f, 0}, {95.5f, 97.5f, 0}), leg(r, {95.5f, 97.5f, 0}, {101.5f, 91.5f, 270});
            leg(r, {101.5f, 91.5f, 270}, {101.5f, 20.7f, 270}), leg(r, {101.5f, 20.7f, 270}, {106.7f, 15.5f, 0}), leg(r, {106.7f, 15.5f, 0}, {188, 15.5f, 0});
        }
        for (Round& r : v) {                                       // as fast as the bends allow, and braking in time
            const int n = int(r.at.size());
            for (int i = 0; i < n; i++) {
                const Bit_ &a = r.at[size_t(i)], &b = r.at[size_t((i + 1) % n)];
                const float bend = std::fabs(wrapPi(b.h - a.h)) / std::max(flat(b.p - a.p), 0.05f);
                r.at[size_t(i)].v = std::min(a.v, std::sqrt(2.2f / std::max(bend, 0.004f)));
                if (a.back != b.back || a.stop > 0) r.at[size_t(i)].v = 0.25f;
            }
            for (int i = 2 * n; i-- > 0;) { Bit_& a = r.at[size_t(i % n)]; const Bit_& b = r.at[size_t((i + 1) % n)]; a.v = std::min(a.v, std::sqrt(b.v * b.v + 2 * 1.8f * flat(b.p - a.p))); }
        }
        return v;
    }();
    return all;
}
}  // namespace

void Stage::traffic(float dt, Fx& fx) {
    if (cars.empty()) {
        static constexpr int ROUND[12] = {0, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5};
        static constexpr float WHERE[12] = {0.02f, 0.06f, 0.42f, 0.78f, 0.1f, 0.6f, 0.3f, 0.8f, 0.2f, 0.7f, 0.02f, 0.5f};
        for (int i = 0; i < 12; i++) cars.push_back({ROUND[i], WHERE[i] * float(rounds()[size_t(ROUND[i])].at.size()), 5, 0, uint8_t(i % 3), uint8_t(i)});
    }
    // where each of them will be, metre by metre, further on along its round
    constexpr int AHEAD = 15, FAR_ = 40;
    std::vector<std::array<vec3, FAR_>> path(cars.size());
    // the middle of the crossing with its four walks: nobody goes in who could not get out again on the other side
    const auto middle = [](vec3 p, float more) { if (p.x > 50) p.x -= 158; return p.x > -66.0f - more && p.x < -50.0f + more && p.z < -8.0f + more && p.z > -20.0f - more; };
    for (size_t q = 0; q < cars.size(); q++) {
        const std::vector<Bit_>& r = rounds()[size_t(cars[q].round)].at;
        size_t i = size_t(cars[q].s) % r.size();
        float u = cars[q].s - std::floor(cars[q].s), left = 0;
        for (int k = 0; k < FAR_; k++) {
            for (;;) {
                const size_t j = (i + 1) % r.size();
                const float L = std::max(flat(r[j].p - r[i].p), 0.02f);
                if (left <= L * (1 - u)) { u += left / L, path[q][size_t(k)] = lerp(r[i].p, r[j].p, u); break; }
                left -= L * (1 - u), u = 0, i = j;
            }
            left = 1;
        }
    }
    for (Car& c : cars) {
        const std::vector<Bit_>& r = rounds()[size_t(c.round)].at;
        const size_t n = r.size(), i = size_t(c.s) % n, j = (i + 1) % n;
        const float u = c.s - std::floor(c.s);
        c.p = lerp(r[i].p, r[j].p, u), c.p.y = road::LEVEL + road::rise(c.p.x, c.p.z), c.h = r[i].h + wrapPi(r[j].h - r[i].h) * u;
        const vec3 fwd{std::cos(c.h), 0, -std::sin(c.h)}, side{-fwd.z, 0, fwd.x}, way_ = r[i].back ? fwd * -1.f : fwd;
        if (c.wait > 0) {
            c.wait -= dt, c.v = 0;
            // out into the road backwards: only when nobody comes, a look over the shoulder first
            if (c.wait <= 0 && r[(i + 2) % n].back && c.held < 45) {
                const size_t self = size_t(&c - cars.data());
                bool free = true;
                for (size_t q = 0; q < cars.size(); q++) if (q != self && flat(cars[q].p - c.p) < 40)
                    for (int d = 2; d < 10; d++) {
                        free &= flat(path[self][size_t(d)] - vec3{cars[q].p.x, 0, cars[q].p.z}) > 3;
                        for (int e = 0; e < 26 && cars[q].wait <= 0; e++) free &= flat(path[self][size_t(d)] - path[q][size_t(e)]) > 2.5f;
                    }
                if (!free) c.wait = 0.3f, c.held += 0.3f;
                else c.held = 0;
            }
            continue;
        }
        float want = r[i].v;
        // whoever stands or drives on the metres that come next: it stops behind him. And where two rounds cross or run into one, the
        // lower number goes first and the other waits outside; whoever is in there already goes on, and the first one waits for him.
        const auto brake = [](float room) { return std::sqrt(std::max(0.f, 4 * room)); };
        const size_t me = size_t(&c - cars.data());
        // whoever turns off lets those who go straight on pass first
        const auto rank = [&](size_t q) { const auto& a = path[q]; const vec3 u = normalize(a[1] - a[0]); float most = 1; for (size_t k = 3; k < 11; k += 2) most = std::min(most, dot(u, normalize(a[k + 1] - a[k]))); return q + (most < 0.75f ? cars.size() : 0); };
        const size_t mine = rank(me);
        // nose against flank and neither can go on: the one with the higher number backs away a few metres and lets the other one by
        if (c.away <= 0 && c.held > 9) for (size_t q = 0; q < (c.held > 24 ? cars.size() : me); q++) {
            const Car& o = cars[q];
            if (q == me || o.held < 6 || o.wait > 0 || std::cos(o.h - c.h) > 0.8f || flat(o.p - c.p) > 7) continue;
            bool his = false;
            for (int d = 1; d < 8; d++) his |= flat(path[q][size_t(d)] - vec3{c.p.x, 0, c.p.z}) < 2.4f;
            if (his) { c.away = 4; break; }
        }
        if (c.away > 0) {
            bool room = true;
            for (const Car& o : cars) if (&o != &c) room &= dot(o.p - c.p, way_) > 0 || flat(o.p - c.p) > 4.3f || std::fabs(dot(o.p - c.p, vec3{-way_.z, 0, way_.x})) > 1.7f;
            for (const Folk& f : folk) room &= dot(f.w.p - c.p, way_) > 0 || flat(f.w.p - c.p) > 3.2f;
            if (std::fabs(watcher.y - 1.5f - road::LEVEL) < 1) room &= dot(watcher - c.p, way_) > 0 || flat(watcher - c.p) > 3.2f;
            c.v = room ? std::min(0.9f, c.v + 0.7f * dt) : 0;
            const float step = c.v * dt;
            c.away -= room ? step : dt * 0.5f, c.s -= step / std::max(flat(r[j].p - r[i].p), 0.02f), c.roll -= step * (r[i].back ? -1.f : 1.f) / 0.275f;
            if (c.s < 0) c.s += float(n);
            if (c.away <= 0) c.held = 0, c.v = 0, c.wait = 3.5f;
            continue;
        }
        if (c.hurt > 0) c.hurt -= dt;
        // he looks at his telephone; when he looks up again it is too late, but not quite
        if (c.blind > 0) {
            c.blind -= dt;
            for (const Car& o : cars) if (&o != &c && dot(o.p - c.p, way_) > 0 && flat(o.p - c.p) < 4.15f + std::max(0.f, c.v * c.v - 7.5f) / 14) c.blind = 0;
        }
        for (size_t q = 0; q < cars.size(); q++) {
            const Car& o = cars[q];
            if (q == me || flat(o.p - c.p) > 30) continue;
            if (c.blind > 0 && dot(o.p - c.p, way_) > 0 && std::cos(o.h - c.h) > 0.8f) continue;
            // two that meet in a narrow lane pass each other with a hand's breadth; behind one another they keep more
            const float broad = std::cos(o.h - c.h) < -0.8f ? 1.60f : 2.4f;
            for (int d = 1; d < AHEAD; d++) if (flat(path[me][size_t(d)] - vec3{o.p.x, 0, o.p.z}) < broad) { if (dot(o.p - c.p, way_) > 0 || d > 2) want = std::min(want, brake(float(d) - 2.9f)); break; }
            if (c.held > 25 || o.wait > 3) continue;
            for (int d = 0; d < AHEAD - 1; d++) {
                // (one that is there already goes first, whatever its number)
                bool cross_ = false;
                for (int e = 0; e < (rank(q) > mine ? 5 : AHEAD) && !cross_; e++) cross_ = flat(path[q][size_t(e)] - path[me][size_t(d)]) < (broad < 2 ? broad : 2.5f);
                if (cross_ && middle(path[me][size_t(d)], 1)) break;     // there the ones who have been let in go, see below
                if (cross_) { if (d > 3) want = std::min(want, brake(float(d) - 3.6f)); break; }
            }
        }
        if (c.in && !middle(c.p, 2.4f) && middle(path[me][0], 3.2f) == false && !middle(path[me][8], 0)) c.in = false;
        // Is there a way through for it now? Not across the way of one who is in already; whoever turns to the right lets those who come towards
        // him go first; and behind the crossing there must be room for a whole car.
        const auto clear = [&](size_t m, const road::Line& l) {
            const auto& w = path[m];
            int out_ = 0, in_ = 0;
            while (in_ < FAR_ - 1 && !middle(w[size_t(in_)], 0)) in_++;
            for (out_ = in_; out_ < FAR_ - 1 && middle(w[size_t(out_)], 0);) out_++;
            const auto head = [&](const std::array<vec3, FAR_>& a, int k) { const size_t e = size_t(std::clamp(k, 1, FAR_ - 2)); return normalize(a[e + 1] - a[e - 1]); };
            const bool right = head(w, out_).x * -l.way.z + head(w, out_).z * l.way.x > 0.5f;
            for (size_t q = 0; q < cars.size(); q++) {
                const Car& o = cars[q];
                if (q == m) continue;
                // one after the other: whoever has another one in front of him in the lane waits until that one has gone in
                for (int k = 1; k <= in_ && !o.in; k++) if (dot(o.p - w[0], l.way) > 0.5f && flat(w[size_t(k)] - vec3{o.p.x, 0, o.p.z}) < 1.6f) return false;
                const bool within = o.in || middle(o.p, 1.8f);
                for (int k = out_ - 2; k < std::min(out_ + 6, FAR_); k++) if (o.v < 2 && flat(w[size_t(k)] - vec3{o.p.x, 0, o.p.z}) < 2.4f) return false;
                const bool comes = right && !within && o.held < 8 && o.v > 0.8f && dot(head(path[q], 0), l.way) < -0.8f && dot(head(path[q], 24), l.way) < -0.8f && flat(o.p - l.at) < 38;
                if (!within && !comes) continue;
                for (int d = in_; d <= out_; d++) {
                    int near_ = 0;
                    float r_ = 1e9f;
                    for (int e = 0; e < FAR_; e++) if (const float x = flat(path[q][size_t(e)] - w[size_t(d)]); x < r_ && (e == 0 || middle(path[q][size_t(e)], 1))) r_ = x, near_ = e;
                    if (r_ < 2.35f && dot(head(path[q], near_), head(w, d)) < 0.88f) return false;
                }
            }
            return true;
        };
        // the lines: the lamp's, unless it could no longer stop in front of one that has just turned; the crossing without a lamp when somebody is on it or about to be
        for (const road::Line& l : road::LINES) {
            if (dot(way_, l.way) < 0.6f || flat(c.p - l.at) > 17) continue;
            const float room = dot(l.at - c.p, l.way) - 2.15f, off = std::fabs(dot(l.at - c.p, vec3{-l.way.z, 0, l.way.x}));
            if (room < -0.6f || off > l.half + 0.4f) continue;
            if (c.blind > 0) continue;
            bool halt = false;
            if (l.street >= 0) {
                const road::Lamp a = road::lamp(lights, l.street);
                const bool late = a == road::STOP || (a == road::CLEAR && room > c.v * c.v / 7);
                if (late) c.in = false;
                else if (!c.in && room < 11) c.in = clear(me, l);
                halt = !c.in;
            }
            else for (const Folk& f : folk) if (const vec3 q = f.w.p - l.at - l.way * 2.0f; std::fabs(dot(q, l.way)) < 2.6f) halt |= ((f.mood == 2 && std::fabs(q.x * l.way.z - q.z * l.way.x) < 5.0f) || (f.mood == 1 && f.wait > 0.4f && std::fabs(q.x * l.way.z - q.z * l.way.x) < 7)) && c.v * c.v < 9 * std::max(room, 0.f) + 1;
            if (halt) want = std::min(want, room < 0.12f ? 0.f : std::sqrt(5 * room));
        }
        // and people wherever they are, the inspector as well
        const auto person = [&](vec3 p) { if (dot(p - c.p, way_) < 1.0f) return; for (int d = 1; d < AHEAD; d++) if (flat(path[me][size_t(d)] - vec3{p.x, 0, p.z}) < 1.15f) { want = std::min(want, brake(float(d) - 3.0f)); break; } };
        for (const Folk& f : folk) if (flat(f.w.p - c.p) < 16) {
            person(f.w.p);
            // somebody who walks across its way, over the road or along the pavement in front of a yard, will be further on by the time it gets there: it lets him pass and does not cut in in front of him
            if (f.w.v > 0.2f) for (float t = 0.5f; t < 4.1f; t += 0.5f) {
                const vec3 q = f.w.p + vec3{std::sin(f.w.yaw), 0, std::cos(f.w.yaw)} * (f.w.v * t);
                for (int d = 3; d < AHEAD; d++) if (flat(path[me][size_t(d)] - vec3{q.x, 0, q.z}) < 1.2f) { want = std::min(want, brake(float(d) - 3.4f)); break; }
            }
        }
        if (std::fabs(watcher.y - 1.5f - road::LEVEL) < 1 && flat(watcher - c.p) < 16) person(watcher);
        c.held = want < 0.1f ? c.held + dt : std::max(0.f, c.held - 0.3f * dt);
        const float had = c.v;
        // what the engine and the brakes of a small car can do: at most 2 m/s more in a second, less the faster it is; 7 m/s less
        c.v = want < c.v ? std::max(want, c.v - 7 * dt) : std::min(want, c.v + 2.0f * (1 - 0.55f * sat(c.v / 11)) * dt);
        // on its springs: it dips with the braking and swings back; the front wheels point along the bend
        c.nod += (std::clamp((had - c.v) / std::max(dt, 1e-3f), -2.f, 4.f) * 0.0062f - c.nod) * (1 - std::exp(-dt * 6));
        c.steer += (std::clamp(std::atan(wrapPi(r[(i + 3) % n].h - r[i].h) * 2.5f / std::max(flat(r[(i + 3) % n].p - r[i].p), 0.3f)), -0.6f, 0.6f) * (r[i].back ? -1.f : 1.f) - c.steer) * (1 - std::exp(-dt * 7));
        const float was = c.s;
        c.s += std::max(c.v, want < 0.1f ? 0.f : 0.05f) * dt / std::max(flat(r[j].p - r[i].p), 0.02f);
        if (size_t(c.s) != size_t(was) && r[i].stop > 0) c.wait = r[i].stop;
        if (c.s >= float(n)) c.s -= float(n);
        c.roll += c.v * dt * (r[i].back ? -1.f : 1.f) / 0.275f;
        const float seen_ = length(c.p - watcher);
        // nose to nose with another one and nobody there to see how they get out of it: it goes on further along its round, where there is room
        if (c.held > 10 && seen_ > 25) for (size_t k = 12; k < n; k += 4) {
            const vec3 q = r[(i + k) % n].p;
            bool room = flat(q - watcher) > 25;
            for (const Car& o : cars) room &= &o == &c || flat(o.p - q) > 9;
            if (room) { c.s = float((i + k) % n), c.held = 0, c.v = 0, c.p = vec3{q.x, -3.845f, q.z}; break; }
        }
        if ((c.noise -= dt) <= 0 && seen_ < 22 && c.v > 2) c.noise = 0.9f, fx.play(Snd::Whoosh, c.p + vec3{0, 0.6f, 0}, 0.9f * sat(c.v / 8), 0.55f, 4.5f);
        // whatever is on the road: the wheels, the wind under it, and the fright
        auto meets = [&](Actor& a, vec3 f) {
            const vec3 d = f - c.p;
            const float ahead = dot(d, fwd), off = dot(d, side);
            if (std::fabs(d.y) > 0.6f || std::fabs(ahead) > 9 || std::fabs(off) > 3.2f || a.e.dead) return;
            Mind& m = a.e.mind;
            if (c.v > 0.4f) for (float w : {-1.12f, 1.09f}) for (float s : {-0.66f, 0.66f}) if (std::fabs(-ahead - w) < 0.08f + 0.5f * c.v * dt && std::fabs(off - s) < 0.095f && std::fabs(f.y - c.p.y) < 0.05f) {
                run_++;
                if (a.body >= 0) a.squash = 0.86f, fluids.spray(boxOf(a).c, {0, 0.8f, 0}, 0.7f, 1.1f, 90, 0.0012f, 0, a.e.id), fx.play(Snd::Crush, f, 0.8f, 1), fx.haptic(0.8f, 2);
                befalls(a, says::Tide::CarHit, 1, 4), a.e.inner = 1, a.e.blood = std::min(a.e.blood, 0.2f), perish(a, -1, fx);
                return;
            }
            if (c.v < 1.5f) return;
            const float near = sat(1 - length(d) / 6);
            m.add(FEAR, dt * 1.2f * near * (0.6f + m.trait[COWARD])), m.stress += dt * 0.25f * near;
            if (a.body >= 0) {
                if (std::fabs(ahead) < 2.2f && std::fabs(off) < 1.6f) { Body& b = phys.bodies[size_t(a.body)]; b.wake(), b.v += (fwd * 0.9f + side * (0.5f * sgn(off))) * (dt * c.v * 0.35f); }
                if (near > 0.35f && a.speaking <= 0) befalls(a, says::Tide::CarNear, 0.6f, 1.5f), talk(a, Topic::CarScare, 0.6f, fx), act(a, Act::ClaspOverhead, c.p, 1.4f, 1);
            }
        };
        for (auto& a : actors) if (foot(*a).y < STREET && !a->held && !a->hidden) meets(*a, foot(*a));
        for (auto& a : rovers) if (a->tour.at.y < STREET && a->tour.leg != Tour::Down && a->tour.leg != Tour::Prey) meets(*a, a->tour.at);
    }
}
// ================================================================================================= animals
namespace {
enum Form : uint8_t { BIRD, FOUR, BUG, EIGHT, SNAKE, FROG, SLUG, LIZARD, WORM_ };
enum Way_ : uint8_t { PECK, GRAB, SWALLOW, STING, SUCK, SWARM, PINCH };
struct Kind {
    const char* name; Form form; float len; vec3 a, b; float pace, sky; Way_ way; float bite; bool lifts; float nerve, night; int most, pack; Spot home; uint8_t food;      // food: 1 greens and crumbs 2 insects 4 small animals
};
constexpr float M = 0.001f;
// name, build, length m, colours, m/s on the ground, height it flies at, how it goes for one, mm it takes out, carries off, courage, active by night, how many, in groups of, lives at, eats
const Kind KIND[] = {
    {"pigeon", BIRD, .30f, {.33f, .35f, .40f}, {.12f, .28f, .22f}, .30f, 7, PECK, 3.2f, false, .35f, 0, 8, 4, Spot::Park, 1},
    {"sparrow", BIRD, .13f, {.40f, .27f, .16f}, {.72f, .68f, .60f}, .35f, 5, PECK, 2.2f, false, .25f, 0, 14, 5, Spot::Buildings, 3},
    {"crow", BIRD, .46f, {.03f, .03f, .04f}, {.05f, .05f, .08f}, .45f, 11, GRAB, 5.0f, true, .80f, 0, 5, 2, Spot::Endless, 7},
    {"bulbul", BIRD, .24f, {.36f, .37f, .38f}, {.45f, .30f, .24f}, .35f, 6, PECK, 2.6f, false, .40f, 0, 4, 2, Spot::Park, 3},
    {"starling", BIRD, .21f, {.24f, .20f, .18f}, {.85f, .55f, .12f}, .40f, 7, PECK, 2.8f, false, .40f, 0, 8, 4, Spot::Grounds, 3},
    {"wagtail", BIRD, .18f, {.12f, .12f, .13f}, {.88f, .88f, .86f}, .60f, 4, PECK, 2.0f, false, .30f, 0, 3, 1, Spot::Asphalt, 2},
    {"swallow", BIRD, .16f, {.07f, .09f, .20f}, {.80f, .74f, .68f}, .20f, 9, PECK, 1.6f, false, .15f, 0, 5, 3, Spot::Buildings, 2},
    {"shrike", BIRD, .19f, {.50f, .38f, .26f}, {.15f, .13f, .12f}, .30f, 5, GRAB, 3.4f, true, .75f, 0, 2, 1, Spot::Park, 6},
    {"kite", BIRD, .60f, {.30f, .20f, .12f}, {.62f, .50f, .36f}, .30f, 24, GRAB, 5.5f, true, .85f, 0, 2, 1, Spot::Endless, 4},
    {"owl", BIRD, .29f, {.36f, .27f, .19f}, {.70f, .60f, .46f}, .25f, 8, GRAB, 4.6f, true, .70f, 1, 1, 1, Spot::Park, 4},
    {"tabby cat", FOUR, .48f, {.42f, .31f, .20f}, {.16f, .11f, .08f}, 1.1f, 0, GRAB, 5.5f, true, .80f, .5f, 2, 1, Spot::Shop, 6},
    {"black cat", FOUR, .46f, {.03f, .03f, .03f}, {.10f, .09f, .08f}, 1.1f, 0, GRAB, 5.5f, true, .85f, .8f, 2, 1, Spot::Grounds, 6},
    {"white cat", FOUR, .46f, {.80f, .78f, .74f}, {.70f, .42f, .20f}, 1.0f, 0, GRAB, 5.0f, true, .70f, .4f, 1, 1, Spot::People, 6},
    {"rat", FOUR, .20f, {.22f, .19f, .17f}, {.45f, .33f, .30f}, .9f, 0, PINCH, 4.0f, true, .60f, 1, 6, 3, Spot::Shop, 7},
    {"mouse", FOUR, .08f, {.38f, .29f, .21f}, {.72f, .66f, .60f}, .6f, 0, PINCH, 2.4f, false, .25f, 1, 8, 3, Spot::Buildings, 3},
    {"weasel", FOUR, .30f, {.62f, .36f, .14f}, {.86f, .74f, .56f}, 1.2f, 0, GRAB, 5.0f, true, .90f, .7f, 2, 1, Spot::Park, 4},
    {"raccoon dog", FOUR, .55f, {.32f, .26f, .20f}, {.08f, .07f, .06f}, .8f, 0, GRAB, 6.0f, true, .55f, 1, 2, 2, Spot::Endless, 7},
    {"civet", FOUR, .58f, {.36f, .31f, .25f}, {.88f, .86f, .82f}, .9f, 0, GRAB, 5.5f, true, .55f, 1, 1, 1, Spot::Buildings, 7},
    {"mole", FOUR, .14f, {.10f, .09f, .09f}, {.62f, .42f, .38f}, .25f, 0, PINCH, 3.0f, false, .40f, .5f, 2, 1, Spot::Park, 2},
    {"rat snake", SNAKE, 1.20f, {.30f, .34f, .20f}, {.62f, .60f, .42f}, .35f, 0, SWALLOW, 3.0f, true, .75f, .3f, 2, 1, Spot::Park, 4},
    {"pit viper", SNAKE, .55f, {.36f, .26f, .17f}, {.16f, .11f, .08f}, .25f, 0, SWALLOW, 3.5f, true, .90f, .6f, 1, 1, Spot::Endless, 4},
    {"tree frog", FROG, .04f, {.35f, .62f, .16f}, {.88f, .88f, .78f}, .30f, 0, PINCH, 1.2f, false, .35f, .6f, 6, 2, Spot::Park, 2},
    {"toad", FROG, .12f, {.36f, .27f, .17f}, {.68f, .60f, .46f}, .18f, 0, SWALLOW, 2.0f, true, .70f, .9f, 4, 1, Spot::Park, 6},
    {"grass lizard", LIZARD, .18f, {.42f, .31f, .18f}, {.76f, .68f, .46f}, .7f, 0, PINCH, 2.2f, false, .35f, 0, 5, 2, Spot::Grounds, 2},
    {"gecko", LIZARD, .11f, {.46f, .43f, .38f}, {.62f, .56f, .48f}, .5f, 0, PINCH, 2.0f, false, .35f, 1, 4, 2, Spot::Buildings, 2},
    {"black ant", BUG, .010f, {.03f, .025f, .02f}, {.08f, .06f, .05f}, .035f, 0, SWARM, 1.0f, false, .95f, .1f, 24, 12, Spot::Roadside, 7},
    {"big ant", BUG, .013f, {.02f, .02f, .02f}, {.22f, .12f, .06f}, .045f, 0, SWARM, 1.3f, false, .95f, .1f, 12, 6, Spot::Park, 7},
    {"honey bee", BUG, .014f, {.62f, .38f, .06f}, {.10f, .06f, .03f}, .05f, 1.2f, STING, 1.2f, false, .45f, 0, 8, 4, Spot::Park, 1},
    {"hornet", BUG, .038f, {.80f, .40f, .04f}, {.07f, .04f, .02f}, .06f, 2.0f, STING, 2.4f, false, .95f, 0, 4, 2, Spot::Park, 6},
    {"tick", EIGHT, .005f, {.20f, .08f, .05f}, {.10f, .04f, .03f}, .008f, 0, SUCK, 0.7f, false, 1.0f, .4f, 10, 5, Spot::Grounds, 4},
    {"mantis", BUG, .080f, {.34f, .56f, .18f}, {.52f, .64f, .30f}, .10f, .6f, PINCH, 3.0f, true, .90f, 0, 3, 1, Spot::Park, 6},
    {"centipede", SNAKE, .11f, {.10f, .06f, .05f}, {.72f, .24f, .06f}, .25f, 0, STING, 2.4f, false, .85f, 1, 3, 1, Spot::Drain, 6},
    {"huntsman", EIGHT, .028f, {.40f, .31f, .22f}, {.24f, .17f, .12f}, .5f, 0, PINCH, 2.0f, false, .55f, 1, 3, 1, Spot::Buildings, 2},
    {"joro spider", EIGHT, .026f, {.86f, .74f, .10f}, {.16f, .20f, .34f}, .04f, 0, PINCH, 1.6f, false, .60f, .3f, 5, 2, Spot::Park, 2},
    {"jumping spider", EIGHT, .009f, {.14f, .13f, .13f}, {.72f, .70f, .66f}, .10f, 0, PINCH, 1.0f, false, .40f, 0, 5, 2, Spot::Signs, 2},
    {"stag beetle", BUG, .055f, {.05f, .035f, .03f}, {.20f, .08f, .05f}, .05f, 1.0f, PINCH, 3.2f, false, .60f, .9f, 2, 1, Spot::Park, 1},
    {"cockroach", BUG, .032f, {.16f, .07f, .03f}, {.28f, .13f, .06f}, .8f, .4f, PINCH, 1.4f, false, .20f, 1, 8, 4, Spot::Drain, 1},
    {"earwig", BUG, .020f, {.12f, .06f, .04f}, {.34f, .17f, .08f}, .12f, 0, PINCH, 1.4f, false, .50f, .9f, 5, 2, Spot::Grounds, 3},
    {"grasshopper", BUG, .045f, {.44f, .58f, .22f}, {.62f, .52f, .30f}, .20f, .8f, PINCH, 1.6f, false, .15f, 0, 8, 3, Spot::Park, 1},
    {"slug", SLUG, .050f, {.46f, .39f, .31f}, {.60f, .54f, .46f}, .002f, 0, PINCH, .8f, false, .10f, .8f, 6, 3, Spot::Drain, 1},
    {"giant spider", EIGHT, .210f, {.13f, .09f, .07f}, {.24f, .17f, .12f}, .45f, 0, GRAB, 3.4f, true, .92f, .8f, 2, 1, Spot::Endless, 6},
    {"venomous ant", BUG, .017f, {.42f, .08f, .03f}, {.07f, .03f, .02f}, .055f, 0, STING, 1.2f, false, .90f, .3f, 10, 5, Spot::Grounds, 7},
    {"earthworm", WORM_, .130f, {.50f, .24f, .21f}, {.66f, .38f, .33f}, .012f, 0, PINCH, 1.6f, false, .50f, .7f, 6, 2, Spot::Park, 1},
    {"house spider", EIGHT, .095f, {.36f, .28f, .20f}, {.22f, .16f, .11f}, .22f, 0, GRAB, 2.2f, true, .70f, 1, 0, 1, Spot::Buildings, 2},
};
constexpr int KINDS = int(sizeof KIND / sizeof KIND[0]);
static_assert(KINDS == 44);
}  // namespace
char Stage::beastSort(int kind) {
    const Kind& k = KIND[kind];
    const std::string n = k.name;
    if (n.ends_with(" cat")) return 'c';
    if (n.ends_with(" ant")) return 'a';
    if (n == "earthworm") return 'w';
    if (k.way == SUCK) return 't';
    if (n == "rat" || n == "mouse" || n == "mole") return 'r';
    if (n == "centipede" || k.way == STING) return 'h';
    return k.form == BIRD ? 'b' : k.form == EIGHT ? 's' : k.form == SNAKE ? 'n' : k.form == FROG ? 'f' : '?';
}
namespace {
float heft(const Beast& b) { return KIND[b.kind].len * b.size * (KIND[b.kind].form == SNAKE ? 0.25f : 1.f); }
bool eats(const Beast& a, const Beast& b) {
    if (a.kind == b.kind) return false;
    const float x = heft(b) / heft(a);
    const bool bug = KIND[b.kind].form == BUG || KIND[b.kind].form == EIGHT || KIND[b.kind].form == SLUG;
    return (bug && (KIND[a.kind].food & 2) && x < 1.1f) || (!bug && (KIND[a.kind].food & 4) && x < 0.62f);
}
}  // namespace
float Stage::beastLen(const Beast& b) { return KIND[b.kind].len * b.size; }
const char* Stage::beastName(int kind) { return KIND[kind].name; }
int Stage::beastKinds() { return KINDS; }

vec3 Stage::lairOf(int kind, int family) const {
    const Spot s = KIND[kind].home;
    int n = 0;
    for (int i = 0; i < poi::OUTSIDE; i++) n += Spot(poi::ALL[i].spot) == s;
    int k = int(uint32_t(kind * 911 + family * 5501 + 37) % uint32_t(std::max(n, 1)));
    for (int i = 0; i < poi::OUTSIDE; i++) if (Spot(poi::ALL[i].spot) == s && k-- == 0) return poi::ALL[i].p;
    return poi::ALL[0].p;
}
void Stage::beastBorn(int kind, int family, vec3 at, float age) {
    Beast b;
    b.kind = uint8_t(kind), b.id = ++beastId_, b.family = family, b.home = b.node = b.next = int16_t(crossing(lairOf(kind, family)));
    b.p = b.to = at + vec3{why.range(-0.4f, 0.4f), 0, why.range(-0.4f, 0.4f)} * std::min(1.f, 8 * KIND[kind].len), b.age = age, b.size = lerp(0.45f, 1.f, sat(age / 6)) * why.range(0.92f, 1.08f);
    b.fed = why.range(0.4f, 0.8f), b.yaw = why.range(-PI, PI), b.t = why.range(0, 6);
    beasts.push_back(b);
}
void Stage::populate() {
    for (int k = 0; k < KINDS; k++) for (int i = 0; i < KIND[k].most; i++) { const int fam = i / KIND[k].pack; beastBorn(k, fam, lairOf(k, fam), 3 + 20 * why.lean(uint32_t(k * 71 + i))); }
}
// One day of it, for all of them: who has found nothing starves, who is well fed has young, and what has died out moves in again from outside.
void Stage::faunaNight() {
    std::array<int, KINDS> n{};
    for (Beast& b : beasts) b.age += 1, b.size = std::max(b.size, lerp(0.45f, 1.f, sat(b.age / 6))), b.fed -= 0.35f;
    // what each of them has found in the course of the day, away from all eyes: seeds and scraps, or one of the others
    for (size_t i = 0; i < beasts.size(); i++) {
        Beast& b = beasts[i];
        const float luck = why.lean(uint32_t(b.id) * 2654435761u + uint32_t(day));
        if (KIND[b.kind].food & 1) b.fed = std::min(1.f, b.fed + 0.18f + 0.34f * luck);
        if (KIND[b.kind].food & 6 && b.fed < 0.75f) {
            std::vector<int> prey;
            for (const Beast& o : beasts) if (eats(b, o) && len2(o.p - b.p) < sq(60)) prey.push_back(o.id);
            if (luck > 1.1f * std::exp(-float(prey.size()) / 7)) {
                b.fed = std::min(1.f, b.fed + 0.55f);
                if (const int gone = prey[size_t(why.turn(int(prey.size())))]; why.due(0.30f)) { hunted_++; const int me = b.id; std::erase_if(beasts, [&](const Beast& q) { return q.id == gone; }); while (i > 0 && (i >= beasts.size() || beasts[i].id != me)) i--; }
            } else if (KIND[b.kind].food == 4) b.fed += 0.16f;     // and there is always something lying about
        }
    }
    std::erase_if(beasts, [&](const Beast& b) { const bool gone = b.fed < -0.35f || b.age > 34 + 30 * why.lean(uint32_t(b.id)); starved_ += gone; return gone; });
    for (const Beast& b : beasts) n[b.kind]++;
    const size_t had = beasts.size();
    for (size_t i = 0; i < had; i++) {
        const Beast b = beasts[i];
        if (b.fed < 0.35f || b.age < 6 || n[b.kind] >= 2 * KIND[b.kind].most) continue;
        const bool mate = std::any_of(beasts.begin(), beasts.end(), [&](const Beast& o) { return o.kind == b.kind && o.id != b.id && o.age > 6 && len2(o.p - b.p) < 900; });
        if (mate && why.due(0.30f * (1.2f - float(n[b.kind]) / float(2 * KIND[b.kind].most)))) beasts[i].fed -= 0.3f, beastBorn(b.kind, b.family, poi::NODE[b.home], 0), n[b.kind]++, born_++;
    }
    for (int k = 0; k < KINDS; k++) if (KIND[k].most && n[size_t(k)] < std::max(1, KIND[k].most / 3)) beastBorn(k, day % 5, lairOf(k, day % 5), 7);
}
// For pictures: so many kinds, from this one on, stand before the eye side by side, each as near as it is long.
void Stage::zoo(int first, int n, vec3 eye_, float yaw, bool aloft) {
    beasts.clear();
    for (int i = 0; i < n && first + i < KINDS; i++) {
        const float y = yaw + 0.30f * (float(i) - 0.5f * float(n - 1)), d = 3.2f * KIND[first + i].len;
        beastBorn(first + i, 0, eye_ + vec3{std::sin(y) * d, -0.30f * d, -std::cos(y) * d}, 20);
        Beast& b = beasts.back();
        b.p = b.to = eye_ + vec3{std::sin(y) * d, -0.10f * d, -std::cos(y) * d}, b.size = 1, b.t = 1e6f, b.wait = 1e6f, b.yaw = PI - y + 0.75f, b.high = aloft ? 0.06f : 0;
    }
}
static constexpr float SEES = 3.5f;
void Stage::fauna(float dt, Fx& fx) {
    if (beasts.empty()) populate();
    const bool night_ = dark > 0.5f;
    beastTurn_ = (beastTurn_ + 1) % 8;
    for (size_t i = 0; i < beasts.size(); i++) {
        Beast& b = beasts[i];
        const Kind& k = KIND[b.kind];
        const bool close = length(b.p - watcher) < 26 || b.prey >= 0 || b.state == Beast::Carry;
        if (!close && int(i % 8) != beastTurn_) continue;
        const float h = close ? dt : 8 * dt;
        b.t -= h, b.scare = std::max(0.f, b.scare - h), b.wait = std::max(0.f, b.wait - h), b.fed -= h * 0.00035f;
        const float awake = night_ ? k.night : 1 - 0.85f * k.night;
        // where it is going, and there it goes
        const vec3 d = b.to - b.p;
        const float L = flat(d), fast = k.pace * b.size * (b.state == Beast::Stalk ? 1.6f : b.state == Beast::Flee ? 2.4f : b.state == Beast::Carry ? 1.1f : 0.7f);
        const bool flies = k.sky > 0 && (L > 2 || b.high > 0.05f);
        const float up = flies ? k.sky * sat(std::min(L, 6.f) / 4 - 0.2f) : 0;
        const float v = flies ? std::max(fast, k.form == BIRD ? 7.f : 1.8f) * (0.35f + 0.65f * sat(L / 3)) : fast;
        const bool moves = b.state != Beast::Rest && b.state != Beast::Feed && b.state != Beast::Brood && L > 0.02f;
        b.high = approach(b.high, up, 1.6f, h);
        if (moves) {
            const vec3 go = vec3{d.x, 0, d.z} * (1 / std::max(L, 1e-4f));
            b.yaw += wrapPi(std::atan2(go.x, go.z) - b.yaw) * std::min(1.f, h * 6);
            const float s = std::min(v * h, L);
            b.p.x += go.x * s, b.p.z += go.z * s, b.p.y += (b.to.y - b.p.y) * std::min(1.f, s / std::max(L, 0.01f));
            b.gait += s / std::max(0.35f * k.len * b.size, 0.002f);
        }
        if (close && b.high < 0.02f && moves && b.p.y < STREET) {  // on the ground as it is
            const float g = phys.cast(b.p + vec3{0, 0.3f, 0}, {0, -1, 0}, 0.8f, [](int) { return true; });
            if (g >= 0) b.p.y = approach(b.p.y, b.p.y + 0.3f - g, 14, h);
        }
        if (b.state == Beast::Carry) { carries(b, h, fx); continue; }
        if (b.state == Beast::Stalk) { stalks(b, fx); continue; }
        if (L > 0.05f && b.state != Beast::Rest && b.state != Beast::Feed && b.state != Beast::Brood && b.t > -30) continue;
        if (b.t > 0) continue;
        // ---- what next
        const float idle = why.lean(uint32_t(b.id) * 40503u + uint32_t(int(lived_)));
        if (awake < 0.35f) { b.state = Beast::Brood, b.to = poi::NODE[b.home], b.t = 20 + 20 * idle; if (flat(b.to - b.p) > 1) b.state = Beast::Roam; continue; }
        if (b.fed < 0.75f) {
            // something to eat of its own size: one of the others, or an eraser out here
            int best = -1;
            float top = SEES * SEES;
            for (size_t j = 0; j < beasts.size(); j++) if (j != i && eats(b, beasts[j])) if (const float q = len2(beasts[j].p - b.p); q < top * 4) top = q / 4, best = int(j);
            if (best >= 0) {
                Beast& p = beasts[size_t(best)];
                if (why.due(0.35f)) { b.fed = std::min(1.f, b.fed + 0.5f * sat(3 * heft(p) / heft(b)) + 0.1f), hunted_++, b.to = p.p, b.state = Beast::Feed, b.t = 6; const int gone = p.id; std::erase_if(beasts, [&](const Beast& x) { return x.id == gone; }); break; }
                p.state = Beast::Flee, p.t = 3, p.to = p.p + normalize(vec3{p.p.x - b.p.x, 0, p.p.z - b.p.z} + vec3{1e-3f, 0, 0}) * (3 + 8 * KIND[p.kind].len);
            }
            if (k.food & 1) b.fed = std::min(1.f, b.fed + 0.10f);
        }
        if (b.wait <= 0 && spies(b)) continue;
        if (idle < 0.35f) { b.state = Beast::Rest, b.t = 2 + 8 * idle; continue; }
        // on along the ways, never too far from home
        b.state = Beast::Roam, b.t = 14;
        const float far = std::clamp(120 * k.len, 2.f, 46.f);
        const vec3 lair = poi::NODE[b.home];
        int at = -1;
        float best = -1e9f;
        for (int q = 0; q < 14; q++) {
            const int c = int(uint32_t(b.id * 7919 + q * 104729 + int(lived_ * 3)) % uint32_t(poi::OUTSIDE));
            const float off = length(poi::ALL[c].p - lair);
            const float s = why.lean(uint32_t(c * 31 + b.id)) - (off > far ? (off - far) * 0.2f : 0.f) - 0.01f * length(poi::ALL[c].p - b.p) + (Spot(poi::ALL[c].spot) == k.home ? 0.3f : 0.f);
            if (s > best) best = s, at = c;
        }
        b.to = far < 6 ? lair + vec3{std::cos(idle * 40), 0, std::sin(idle * 40)} * (far * idle) : poi::ALL[at].p;
        if (k.sky <= 0 && far >= 6 && flat(b.to - b.p) > 9) {      // on foot along the net, from crossing to crossing
            std::vector<uint16_t> path;
            if (route(crossing(b.p), crossing(b.to), path) && path.size() > 1) b.to = poi::NODE[path[std::min<size_t>(path.size() - 1, 2)]];
        }
    }
}
// An eraser within sight, and does it look like one that can be had?
bool Stage::spies(Beast& b) {
    const Kind& k = KIND[b.kind];
    Actor* best = nullptr;
    float top = 0;
    auto weigh = [&](Actor& a, vec3 p) {
        if (a.e.dead && !(k.food & 4)) return;
        const float r = k.way == SUCK || k.way == SWARM ? 1.2f : SEES, d = length(p - b.p);
        if (d > r || a.held || a.hidden || a.tour.beast >= 0 || length(p - watcher) < 0.7f * (k.len > 0.05f ? 1.f : 0.2f)) return;
        // the more of them stand together, the fewer dare
        int with = 0;
        for (Actor* o : party(someoneOr(a.tour.party, a))) with += o != &a && length((o->body >= 0 ? foot(*o) : o->tour.at) - p) < 1.2f;
        const float s = (1 - d / r) + 0.7f * k.nerve + 0.5f * (1 - b.fed) - 0.16f * float(with) + 0.3f * float(a.lying) + 0.3f * a.e.bleeding() - (Spot(k.home) == Spot::Drain ? 0.2f : 0.f);
        if (s > 0.85f && s > top) top = s, best = &a;
    };
    for (auto& a : actors) if (foot(*a).y < STREET) weigh(*a, foot(*a));
    for (auto& a : rovers) if (a->tour.at.y < STREET && a->tour.leg != Tour::Down && a->tour.leg != Tour::Prey) weigh(*a, a->tour.at);
    if (!best) return false;
    b.state = Beast::Stalk, b.prey = best->e.id, b.t = 9;
    return true;
}
void Stage::stalks(Beast& b, Fx& fx) {
    const Kind& k = KIND[b.kind];
    Actor* a = someone(b.prey);
    const bool fierce = b.kind == CAT || b.kind == CAT + 1 || b.kind == CAT + 2 || b.kind == RAT || b.kind == GIANT;      // these do not give up before it is out of their sight
    if (fierce && a && b.t <= 0.5f && length((a->body >= 0 ? foot(*a) : a->tour.at) - b.p) < 1.6f * SEES) b.t = 3;
    if (!a || a->held || a->hidden || b.t <= 0 || a->tour.leg == Tour::Down || a->tour.leg == Tour::Prey) { b.prey = -1, b.state = Beast::Rest, b.t = 3, b.wait = 25; return; }
    const vec3 p = a->body >= 0 ? foot(*a) : a->tour.at;
    b.to = p;
    Mind& m = a->e.mind;
    const float d = length(p - b.p), reach = std::max(0.035f, 0.32f * k.len * b.size);
    if (a->body >= 0 && d < 1.6f && !a->e.dead && b.scare <= 0) {  // it is seen coming
        b.scare = 2.5f, a->regard = b.p, a->regardT = 2, m.add(FEAR, 0.35f), m.phys[ADRENALINE] = sat(m.phys[ADRENALINE] + 0.5f);
        talk(*a, Topic::BeastNear, 0.8f, fx), befalls(*a, beastEvent(b.kind, k.food & 4 || k.nerve > 0.5f ? 0 : 2), 0.5f, 0.9f);
        for (auto& o : actors) if (o.get() != a && !o->e.dead && length(foot(*o) - p) < 0.9f) {      // those who are with it: beside it, or away
            const float brave = 0.5f * bond(*o, a->e.id) + 0.4f * o->e.mind.trait[LOYAL] + 0.3f * o->e.mind.trait[BRAVADO] - 0.5f * o->e.mind.trait[COWARD];
            queue(*o, brave > 0.15f ? D_SHIELD : D_FLEE, brave > 0.15f ? a->e.id : -1, -1, true, brave > 0.15f ? p : refuge(*o, b.p), 0.05f);
        }
        if (!a->will.busy || a->will.now.deed != D_FLEE) queue(*a, D_FLEE, -1, -1, true, refuge(*a, b.p), 0.04f);
    }
    if (d > reach + 0.02f || b.high > 0.10f) return;
    // ---- it has got it. Friends who stand by it count, and so do hands that hit back
    int with = 0;
    float guard = 0;
    for (Actor* o : party(someoneOr(a->tour.party, *a))) if (o != a && length((o->body >= 0 ? foot(*o) : o->tour.at) - p) < 0.5f) with++, guard += 0.35f + 0.4f * o->e.mind.trait[LOYAL] + 0.2f * o->drill;
    const float fights = a->e.dead ? 0 : (0.25f * float(a->e.hands()) + 0.4f * m.trait[VIGOUR] + 0.3f * m.trait[TEMPER] + guard) / (0.4f + 6 * std::min(k.len, 0.5f));
    attacks_[b.kind]++;
    if (!a->e.dead) befalls(*a, beastEvent(b.kind, 0), 0.75f, 1.2f);
    if (!a->e.dead && m.why.due(sat(0.35f * fights * (1.3f - k.nerve)))) {      // driven off
        if (b.kind == VENOM || b.kind == WORM) {                   // killed, and eaten on the spot
            slain_++, befalls(*a, b.kind == WORM ? says::Tide::WormWon : says::Tide::AntWon, 0.9f, 1.2f), devours(*a, b, 0, fx);
            b.age = 1e6f, b.prey = -1, b.state = Beast::Rest, b.wait = 1e6f, b.fed = -9;
            return;
        }
        repelled_++, befalls(*a, with ? says::Tide::DroveOff : says::Tide::Repelled, 0.9f, 1.2f), b.prey = -1, b.state = Beast::Flee, b.t = 4, b.wait = 60, b.to = b.p + normalize(b.p - p + vec3{1e-3f, 0, 0}) * (2 + 10 * k.len), b.to.y = b.p.y;
        m.add(SWAGGER, 0.4f), m.add(RELIEF, 0.5f), m.social = std::min(0.97f, m.social + 0.02f);
        for (Actor* o : party(someoneOr(a->tour.party, *a))) if (o != a) o->e.mind.feel(S_RALLIED, 0.8f, a->e.id), closer(*a, *o, 0.05f);
        if (a->body >= 0) cry(*a, Voice::Angry, 0.7f, fx), act(*a, Act::ShakeFist, b.p, 1.4f, 1.6f);
        return;
    }
    const vec3 rest{m.why.range(-12, 12), m.why.range(16, 62), m.why.turn(2) ? 8.f : -8.f};
    auto hurt = [&](float r, float force) {
        a->e.gouge(rest, r, true), bitten_++;
        if (a->body >= 0) { refit(*a), fluids.spray(restToWorld(*a, rest), body::dirWorld(a->g, {0, 0.2f, sgn(rest.z)}), 0.6f, 0.8f, int(12 + 40 * force), 0.0009f, 0, a->e.id), fx.play(Snd::Slice, p, 0.4f, 1.2f), knock(*a, normalize(p - b.p + vec3{0, 0.002f, 0}) * 0.003f * force, shoulder(*a), 0.5f), cry(*a, Voice::Scream, 0.8f, fx); }
        else a->e.blood -= 0.012f * r * force, a->e.measure();
        if (!a->e.dead) feel(*a, S_PUNCHED, 0.9f * force), m.add(FEAR, 0.4f), m.stress += 2 * force;
    };
    switch (k.way) {
        case STING: hurt(k.bite, 0.5f), m.phys[INFLAMED] = sat(m.phys[INFLAMED] + 0.4f), a->e.germs = std::min(a->e.germs + 0.15f, 1.4f); break;
        case SUCK: if (a->tour.bug <= 0) a->tour.bug = 0.01f, ticks_++; b.fed = 1, b.t = 0, b.p = poi::NODE[b.home]; break;
        case SWARM: hurt(k.bite, 0.25f); b.fed = std::min(1.f, b.fed + 0.2f), b.t = 3; if (!a->e.dead && m.why.due(0.7f)) { b.t = std::min(b.t, 1.5f); return; } break;
        default: hurt(k.bite * std::sqrt(b.size), sat(0.3f + 1.5f * k.len)), b.fed = std::min(1.f, b.fed + 0.05f);
    }
    if (a->e.blood < rules::BLOOD_FATAL && !a->e.dead) perish(*a, b.kind, fx);
    const bool takes = k.lifts && (fierce || why.due(k.way == SWALLOW ? 0.8f : 0.45f + 0.3f * (1 - b.fed))) && length(p - watcher) > 0.9f;
    if (takes) {                                                   // off with it
        befalls(*a, beastEvent(b.kind, 1), 1, 2.5f);
        if (a->body >= 0) { cry(*a, Voice::Scream, 1, fx), say(*a, Topic::BeastGrab, 0.9f, fx); a->tour.at = p; const int id = a->e.id; if (!a->tour.away()) a->tour.leg = Tour::Lost; auto up = take(id); rovers.push_back(std::move(up)); a = rovers.back().get(); }
        a->tour.leg = Tour::Prey, a->tour.beast = b.id, a->tour.path.clear(), a->tour.step = 0;
        b.state = Beast::Carry, b.t = 25 + 20 * k.nerve, b.to = poi::NODE[b.home], grabbed_++;
        for (auto& o : actors) if (!o->e.dead && length(foot(*o) - p) < 2) feel(*o, bond(*o, a->e.id) > 0.3f ? S_FRIEND_DYING : S_SEE_THROWN, 1, a->e.id, p), learnt(*o, Ken::Deed, a->e.id, says::News::Gone, p, true, -1);
        return;
    }
    b.prey = -1, b.state = Beast::Feed, b.t = 3, b.wait = 40 + 60 * (1 - k.nerve);
}
// Off home with it, through the air or in its jaws. It struggles; rubber is no food; it drops it, or shakes it to pieces.
void Stage::carries(Beast& b, float dt, Fx& fx) {
    const Kind& k = KIND[b.kind];
    Actor* a = someone(b.prey);
    if (!a || a->body >= 0 || a->tour.leg != Tour::Prey || a->tour.beast != b.id) { b.prey = -1, b.state = Beast::Rest, b.t = 3; return; }
    Mind& m = a->e.mind;
    a->tour.at = b.p + vec3{0, b.high, 0};
    if (!a->e.dead) m.add(PANIC, 0.3f * dt), m.stress += 0.4f * dt, a->e.blood -= 0.0012f * dt * k.bite;
    const float struggle = a->e.dead ? 0 : 0.02f + 0.05f * m.trait[VIGOUR] + 0.03f * float(a->e.hands()) + 0.03f * m.trait[RESILIENT];
    const bool there = flat(b.to - b.p) < 0.3f;
    const bool fierce = b.kind == CAT || b.kind == CAT + 1 || b.kind == CAT + 2 || b.kind == RAT || b.kind == GIANT;
    const bool slips = !fierce && m.why.builds(dt * struggle * (k.way == SWALLOW ? 0.5f : 1.f));
    if (!slips && !(there && b.t < 0) && b.t > -40) return;
    if (fierce) {                                                 // at the nest: there it is torn to pieces, slowly, by all of them
        a->e.gouge({m.why.range(-10, 10), m.why.range(10, 60), 8}, 3.f, true), a->e.blood -= 0.07f, a->e.measure(), b.t = 3.5f, b.fed = std::min(1.f, b.fed + 0.06f), m.stress += 3, m.add(PANIC, 0.4f);
        if (a->e.blood >= rules::BLOOD_FATAL && a->e.volume > 0.35f) return;
        if (!a->e.dead) perish(*a, b.kind, fx), eaten_++;
        a->tour.beast = -1, b.prey = -1, b.state = Beast::Feed, b.t = 20, b.fed = 1, b.wait = 300;
        return;
    }
    // dropped, spat out or left lying: somewhere it has never been
    const float fall = b.high;
    a->tour.at = b.p, a->tour.beast = -1, a->tour.leg = Tour::Lost, a->tour.path.clear(), a->tour.step = a->tour.hops = 0;
    b.prey = -1, b.state = Beast::Rest, b.t = 5, b.wait = 120, b.fed = std::min(1.f, b.fed + 0.1f);
    if (a->e.dead) return;
    if (fall > 1.5f) a->e.inner = sat(a->e.inner + 0.05f * fall), a->e.blood -= 0.008f * fall;
    if (there && !slips && m.why.due(0.35f + 0.3f * k.nerve)) a->e.gouge({m.why.range(-10, 10), m.why.range(10, 60), 6}, 1.8f * k.bite, true), a->e.blood -= 0.25f, a->e.measure();      // it has tried whether that is food
    if (a->e.blood < rules::BLOOD_FATAL) { perish(*a, b.kind, fx); return; }
    survived_++, m.social = std::min(0.97f, m.social + 0.04f), m.add(RELIEF, 0.6f), visit(*a, Spot::Memorable, -1, a->tour.at, 4);
    a->tale = {S_FALL, a->e.id, -0.8f, 0}, tide(*a, says::Tide::Escaped, a->e.id, a->tour.at, 0.9f);
}
// ------------------------------------------------------------------------------------------------- what they look like (tools/world/beasts.py makes the pieces)
std::array<int, Stage::SKINS> Stage::skins;
std::string Stage::skinName(int i) {               // two for every piece: near and far
    static constexpr const char* PART[8] = {"body", "head", "fold", "wing", "foot", "fore", "hind", "none"};
    const int k = i / 16;
    if (k >= KINDS) return {};
    std::string s = "b_";
    for (const char* c = KIND[k].name; *c && s.size() < 16; c++) if (*c != ' ') s += *c;
    return s + "_" + PART[(i / 2) % 8] + (i & 1 ? "2" : "");
}
void Stage::drawWild(vec3 cam, float now, const std::function<void(int, const mat4&, vec4, float)>& put) const {
    for (const std::vector<Beast>* all : {&beasts, &hunters}) for (const Beast& b : *all) {
        const Kind& k = KIND[b.kind];
        const float s = k.len * b.size;
        if (length(b.p - cam) > std::clamp(60 * s, 1.2f, 90.f)) continue;
        const quat q = axisAngle({0, 1, 0}, b.yaw);
        const vec4 A{k.a.x, k.a.y, k.a.z, 1}, B{k.b.x, k.b.y, k.b.z, 1}, dark_{0.02f, 0.02f, 0.02f, 1};
        const bool still = b.state == Beast::Rest || b.state == Beast::Feed || b.state == Beast::Brood;
        const float ph = b.gait * 2.4f, breath_ = 0.01f * std::sin(now * 2 + float(b.id));
        auto part = [&](vec3 at, vec3 r, vec4 col, quat turn = {}) { put(3, trs(b.p + vec3{0, b.high, 0} + rotate(q, at * s), q * turn, r * s), col, float(b.id)); };
        auto limb = [&](vec3 from, vec3 to, float r, vec4 col) { const vec3 d = to - from; const float L = length(d); part((from + to) * 0.5f, {r, 0.5f * L + r, r}, col, L > 1e-5f ? fromTo({0, 1, 0}, d) : quat{}); };
        // a modelled piece: where its joint is, how it is turned there, on the other side of the body or not
        const int far = length(b.p - cam) > 9 * s ? 1 : 0;
        const bool modelled = skins[size_t(b.kind) * 16] > 0;
        auto piece = [&](int what, vec3 at, quat turn = {}, float side = 1) {
            const int id = skins[size_t(b.kind) * 16 + size_t(what) * 2 + size_t(far)];
            if (id > 0) put(1000 + id, trs(b.p + vec3{0, b.high, 0} + rotate(q, at * s), q * turn, vec3{side * s, s, s}), {1, 1, 1, 0}, float(b.id));
        };
        enum { P_BODY, P_HEAD, P_FOLD, P_WING, P_FOOT, P_FORE, P_HIND };
        const float nod = still ? 0.06f * std::sin(now * 1.3f + float(b.id)) : 0.05f * std::sin(ph * 2);
        switch (k.form) {
            case BIRD: {
                const bool fly = b.high > 0.05f;
                if (modelled) {
                    const quat lean = axisAngle({1, 0, 0}, fly ? 0.06f : b.state == Beast::Feed ? 0.25f + 0.25f * std::sin(now * 5 + float(b.id)) : -0.35f);
                    const vec3 c{0, fly ? 0.30f : 0.262f, 0};
                    piece(P_BODY, c, lean);
                    piece(P_HEAD, c + rotate(lean, {0, 0.165f, 0.235f}) + vec3{0, 0.25f * nod, fly || still ? 0.f : 0.35f * nod}, axisAngle({0, 1, 0}, still ? 0.7f * std::sin(std::floor(now * 0.9f + float(b.id)) * 2.4f) : 0) * axisAngle({1, 0, 0}, b.state == Beast::Feed ? 0.5f : 0.4f * nod));
                    const float flap = fly ? .85f * std::sin(now * (k.len > .5f ? 3.f : k.len > .3f ? 14.f : 28.f) + float(b.id)) * (k.len > .5f ? .25f : 1.f) + .12f : 0;
                    for (float x : {-1.f, 1.f}) {
                        if (fly) piece(P_WING, c + rotate(lean, {x * .070f, .050f, .02f}), lean * axisAngle({0, 0, 1}, x * flap), x); else piece(P_FOLD, c, lean, x);
                        const float g = still ? 0 : .09f * std::sin(ph + (x > 0 ? 0.f : PI));
                        if (!fly) piece(P_FOOT, {x * .062f, std::max(0.f, .5f * g), .035f + g}, axisAngle({1, 0, 0}, 1.5f * std::max(0.f, g)), x); else piece(P_FOOT, c + vec3{x * .05f, -.10f, -.06f}, axisAngle({1, 0, 0}, 1.9f), x);
                    }
                    break;
                }
                part({0, .30f, -.02f}, {.15f, .15f + breath_, .27f}, A, axisAngle({1, 0, 0}, fly ? 0 : -.35f)), part({0, .47f + nod, .24f}, {.085f, .085f, .10f}, A), part({0, .40f, .14f}, {.10f, .11f, .12f}, B);
                part({0, .455f + nod, .36f}, {.022f, .022f, .06f}, {.10f, .09f, .08f, 1}), part({0, .26f, -.36f}, {.07f, .018f, .17f}, A);
                for (float x : {-1.f, 1.f}) {
                    part({x * .072f, .485f + nod, .27f}, {.014f, .014f, .014f}, dark_);
                    const float flap = fly ? .9f * std::sin(now * (k.len > .3f ? 14.f : 28.f) + float(b.id)) : 0;
                    if (fly) part(vec3{x * .40f, .34f + .24f * flap, -.02f}, {.34f, .018f, .13f}, A, axisAngle({0, 0, 1}, x * .65f * flap)); else part({x * .135f, .31f, -.06f}, {.035f, .10f, .25f}, A, axisAngle({1, 0, 0}, -.30f));
                    if (!fly) { const float g = still ? 0 : .09f * std::sin(ph + (x > 0 ? 0.f : PI)); limb({x * .06f, .20f, .02f}, {x * .065f, .01f, .03f + g}, .012f, {.55f, .28f, .20f, 1}), part({x * .065f, .008f, .06f + g}, {.03f, .008f, .055f}, {.55f, .28f, .20f, 1}); }
                }
                break;
            }
            case FOUR: {
                const bool cat = k.len > .4f;
                if (modelled) {
                    struct Build { float y, g; };
                    static constexpr Build B_[9] = {{.34f, .105f}, {.34f, .100f}, {.34f, .108f}, {.17f, .110f}, {.19f, .130f}, {.16f, .072f}, {.30f, .140f}, {.24f, .092f}, {.115f, .135f}};
                    const Build w = B_[std::min(int(b.kind) - 10, 8)];
                    const float bob = still ? 0 : .010f * std::sin(ph * 2), hy = w.y + (w.y > .22f ? .100f : .040f);
                    piece(P_BODY, {0, bob + .4f * breath_, 0});
                    const quat look = axisAngle({0, 1, 0}, still ? .5f * std::sin(std::floor(now * .4f + float(b.id)) * 2.1f) : 0) * axisAngle({1, 0, 0}, b.state == Beast::Stalk ? .12f : b.state == Beast::Feed ? .45f : -.05f + .5f * nod);
                    piece(P_HEAD, {0, hy + bob + .4f * nod - (b.state == Beast::Feed ? .08f : 0.f), .355f}, look);
                    for (float x : {-1.f, 1.f}) for (int e = 0; e < 2; e++) {
                        const float a = ph + (x > 0 ? 0.f : PI) + float(e) * PI, swing = still ? 0 : (cat ? .48f : .62f) * std::sin(a), lift = still ? 0 : std::max(0.f, std::cos(a)) * .10f * w.y;
                        piece(e ? P_HIND : P_FORE, {x * w.g * (e ? .62f : .60f), w.y - .035f + lift, e ? -.19f : .185f}, axisAngle({1, 0, 0}, -swing), x);
                    }
                    // the tail: thick with fur or bare, never quite at rest
                    const bool bare = b.kind == RAT || k.len < .1f;
                    const int parts = 9;
                    const float len = b.kind == 18 ? .10f : bare ? .80f : b.kind == 16 ? .28f : b.kind == 15 ? .40f : .56f, thick = bare ? .016f : b.kind == 16 ? .050f : b.kind == 15 ? .026f : .024f;
                    vec3 t0{0, w.y + .040f, -.335f};
                    const float up = b.state == Beast::Stalk ? -.1f : cat && b.kind < 13 ? .55f : -.35f;
                    for (int j = 0; j < parts; j++) {
                        const float u = float(j) / float(parts), a = .35f * std::sin(now * 1.7f + u * 4 + float(b.id)) * u * 2, rise = up * (1 - u) + (cat ? .25f * u : 0.f);
                        vec3 t1 = t0 + vec3{std::sin(a), rise, -std::cos(a)} * (len / float(parts) / std::sqrt(1 + rise * rise));
                        t1.y = std::max(t1.y, thick);
                        const float r = thick * (bare ? 1 - .75f * u : b.kind == 16 ? .75f + .6f * std::sin(PI * std::min(1.f, u + .12f)) : 1 - .25f * u);
                        const bool ring = b.kind == 10 && j % 2;
                        limb(t0, t1, r, bare ? vec4{.62f, .42f, .38f, 0} : ring || (b.kind == 10 && j == parts - 1) ? vec4{.10f, .07f, .05f, 0} : b.kind == 12 ? vec4{j > 5 ? .60f : .82f, j > 5 ? .30f : .80f, j > 5 ? .10f : .76f, 0} : vec4{A.x, A.y, A.z, 0}), t0 = t1;
                    }
                    break;
                }
                const float hgt = cat ? .34f : .20f;
                part({0, hgt, 0}, {.12f, .12f + breath_, .33f}, A), part({0, hgt + .10f + nod, .37f}, {.095f, .09f, .11f}, A), part({0, hgt + .065f + nod, .46f}, {.045f, .038f, .06f}, B), part({0, hgt - .03f, .10f}, {.09f, .10f, .18f}, B);
                for (float x : {-1.f, 1.f}) {
                    part({x * .06f, hgt + .20f + nod, .35f}, {.028f, .055f, .018f}, A, axisAngle({0, 0, 1}, -x * .25f)), part({x * .045f, hgt + .125f + nod, .455f}, {.013f, .015f, .010f}, cat ? vec4{.55f, .60f, .12f, 1} : dark_);
                    for (int e = 0; e < 2; e++) { const float z = e ? -.24f : .22f, g = still ? 0 : .11f * std::sin(ph + (x > 0 ? 0.f : PI) + float(e) * PI); limb({x * .075f, hgt - .04f, z}, {x * .075f, .02f, z + g}, .030f, A), part({x * .075f, .015f, z + g + .02f}, {.032f, .018f, .045f}, B); }
                }
                vec3 t0{0, hgt + .03f, -.32f};
                for (int j = 0; j < 5; j++) { const float a = .35f * float(j) + .3f * std::sin(now * 1.7f + float(j) * .6f + float(b.id)); const vec3 t1 = t0 + vec3{.05f * std::sin(a), cat ? .05f : -.02f, -.09f}; limb(t0, t1, cat ? .024f : .012f, cat ? A : B), t0 = t1; }
                break;
            }
            case SNAKE: {
                const int n = 22;
                vec3 was;
                for (int j = 0; j <= n; j++) {
                    const float u = float(j) / float(n), w = k.len > .2f ? .07f : .03f;
                    const vec3 at{w * std::sin(u * 13 - ph * .8f), .014f + (j == 0 ? .02f : 0.f), .45f - u * .92f};
                    if (j) limb(was, at, (k.len > .2f ? .016f : .035f) * (1 - .75f * std::max(0.f, u - .55f) / .45f), j % 3 ? A : B);
                    if (k.len < .2f && j && j < n) for (float x : {-1.f, 1.f}) limb(at, at + vec3{x * .085f, -.012f, .02f * std::sin(ph * 3 + float(j))}, .006f, B);
                    was = at;
                }
                if (modelled) { piece(P_BODY, {0, 0, 0}); break; }
                part({0, .036f, .47f}, {k.len > .2f ? .020f : .038f, k.len > .2f ? .014f : .024f, k.len > .2f ? .034f : .045f}, k.len > .2f ? A : B);
                for (float x : {-1.f, 1.f}) part({x * .015f, .045f, .485f}, {.004f, .004f, .004f}, dark_);
                break;
            }
            case FROG: {
                const float hop = still ? 0 : .35f * std::fabs(std::sin(ph * .5f));
                if (modelled) { piece(P_BODY, {0, hop, 0}, axisAngle({1, 0, 0}, still ? 0 : -.35f * std::cos(ph * .5f))); break; }
                part({0, .24f + hop, 0}, {.27f, .20f + 3 * breath_, .36f}, A), part({0, .18f + hop, .10f}, {.24f, .15f, .30f}, B), part({0, .30f + hop, .30f}, {.23f, .14f, .20f}, A);
                for (float x : {-1.f, 1.f}) part({x * .15f, .43f + hop, .30f}, {.07f, .07f, .07f}, {.72f, .56f, .16f, 1}), part({x * .19f, .44f + hop, .32f}, {.035f, .04f, .045f}, dark_), limb({x * .22f, .18f + hop, -.14f}, {x * .42f, .10f, .06f}, .07f, A), limb({x * .42f, .10f, .06f}, {x * .36f, .02f, -.22f}, .05f, A), limb({x * .20f, .16f + hop, .24f}, {x * .28f, .02f, .32f}, .04f, A);
                break;
            }
            case LIZARD: {
                if (modelled) piece(P_BODY, {0, 0, 0}, axisAngle({0, 1, 0}, still ? 0 : .10f * std::sin(ph)));
                else part({0, .055f, .10f}, {.045f, .035f, .16f}, A), part({0, .065f, .32f}, {.036f, .028f, .065f}, A);
                vec3 t0{0, .05f, -.04f};
                for (int j = 0; j < 7; j++) { const vec3 t1{.045f * std::sin(ph - float(j) * .7f), .045f - .005f * float(j), -.04f - .07f * float(j + 1)}; limb(t0, t1, .026f * (1 - .12f * float(j)), j % 2 ? A : B), t0 = t1; }
                for (float x : {-1.f, 1.f}) { if (!modelled) part({x * .024f, .082f, .335f}, {.008f, .008f, .008f}, dark_); for (int e = 0; e < 2; e++) { const float z = e ? 0.f : .20f, g = still ? 0 : .05f * std::sin(ph + (x > 0 ? 0.f : PI) + float(e) * PI); limb({x * .03f, .05f, z}, {x * .11f, .008f, z + g}, .012f, A); } }
                break;
            }
            case WORM_: {
                vec3 was;
                for (int j = 0; j <= 16; j++) {
                    const float u = float(j) / 16, pulse = still ? 0 : 0.012f * std::sin(ph * 2 - u * 9);
                    const vec3 at{0.10f * std::sin(u * 7 - ph * .6f), .030f + (b.life <= 0 ? 0 : .02f * std::max(0.f, 1 - 3 * u) * (1 + std::sin(now * 2))), .48f - u * .96f + pulse};
                    if (j) limb(was, at, (.030f + .5f * pulse) * (1 - .55f * std::fabs(2 * u - 1)), j == 5 || j == 6 ? B : A);
                    was = at;
                }
                break;
            }
            case SLUG:
                if (modelled) { piece(P_BODY, {0, 0, 0}); break; }
                part({0, .10f, 0}, {.11f, .10f, .46f}, A), part({0, .15f, .10f}, {.10f, .08f, .20f}, B);
                for (float x : {-1.f, 1.f}) limb({x * .05f, .15f, .42f}, {x * .09f, .30f, .52f + .02f * std::sin(now + x)}, .012f, A);
                break;
            case BUG: case EIGHT: {
                const int legs = k.form == EIGHT ? 4 : 3;
                const float y = .22f;
                if (modelled) piece(P_BODY, {0, still ? 0 : .012f * std::sin(ph * 4), 0});
                else part({0, y, -.24f}, {.17f, .15f, .27f}, k.form == EIGHT ? B : A), part({0, y, .10f}, {.11f, .11f, .14f}, k.form == EIGHT ? A : B);
                if (k.form == BUG && !modelled) { part({0, y + .02f, .33f}, {.11f, .09f, .10f}, A); for (int j = 0; j < 3; j++) part({0, y + .005f, -.12f - .13f * float(j)}, {.172f - .025f * float(j), .152f - .02f * float(j), .035f}, B); }
                for (float x : {-1.f, 1.f}) {
                    if (!modelled) part({x * .06f, y + .06f, k.form == BUG ? .37f : .22f}, {.028f, .028f, .028f}, dark_);
                    for (int l = 0; l < legs; l++) {
                        const float z = .17f - .12f * float(l), swing = still ? 0 : .10f * std::sin(ph * 2 + float(l) * PI + (x > 0 ? 0.f : PI)), out = k.form == EIGHT ? .62f : .40f, slant = (float(l) - .5f * float(legs - 1)) * -.22f;
                        const vec3 knee{x * out * .55f, y + .16f, z + slant * .5f + swing * .5f};
                        limb({x * .08f, y, z}, knee, modelled ? .012f : .018f, k.form == EIGHT ? A : B), limb(knee, {x * out, .01f, z + slant + swing}, modelled ? .007f : .013f, k.form == EIGHT ? A : B);
                    }
                    if (k.form == BUG) limb({x * .04f, y + .08f, .42f}, {x * .16f, y + .20f, .66f + .03f * std::sin(now * 5 + x)}, .008f, dark_);
                    if (k.sky > 0 && b.high > 0.03f) part({x * .30f, y + .20f + .10f * std::sin(now * 160 + x), -.06f}, {.27f, .010f, .10f}, {.75f, .78f, .80f, 1}, axisAngle({0, 1, 0}, x * .35f));
                }
                break;
            }
        }
    }
}
