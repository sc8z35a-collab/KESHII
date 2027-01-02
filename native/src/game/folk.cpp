// People on their way through the town: along the pavements, over the crossings when their lamp is green, round whatever stands in the way.
#include <algorithm>
#include <cmath>
#include <cstring>

#include "game/folk.h"
#include "game/road.h"
#include "game/parked.gen.h"
#include "game/stage.h"
#include "render/living.h"
#include "render/world.h"

namespace {
float wrap(float a) { return std::remainder(a, 2 * PI); }
float flat2(vec3 a, vec3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
// ---- the ways: blender's x and y, as the town was built with
enum Way : uint8_t { WALK, OVER_A, OVER_C, OVER_FREE };      // pavement; across street A / C with the lamp; across without one
struct Node { float x, y; bool end; };
constexpr Node NODE[] = {
    {-63.1f, 10.3f, false}, {-53.0f, 10.3f, false}, {-53.0f, 17.8f, false}, {-63.1f, 17.8f, false},      // 0-3 the corners: south west, south east, north east, north west
    {-6.4f, 10.3f, false}, {-6.4f, 17.8f, false},                                                       // 4 5 the crossing in front of the shops
    {42, 10.3f, false}, {42, 17.8f, false}, {-108, 10.3f, false}, {-108, 17.8f, false},                  // 6-9 where the old town ends
    {-53.2f, -44, false}, {-62.8f, -44, false}, {-53.2f, 58, false}, {-62.8f, 58, false},                // 10-13
    {96.1f, 10.2f, false}, {96.1f, 17.9f, false}, {103.9f, 10.1f, false}, {103.9f, 17.9f, false},         // 14-17 the crossing by the river
    {183, 10.1f, true}, {183, 17.9f, true},                                                              // 18 19 over the bridge, out of sight
    {96.1f, 92.1f, false}, {-53.1f, 92.1f, false}, {-62.9f, 92.1f, false}, {-136.1f, 92.1f, false},       // 20-23 the north side of the road round the town
    {-136.1f, 17.9f, false}, {-136.1f, 10.1f, false}, {-136.1f, -64.1f, false}, {-62.9f, -64.1f, false}, {-53.1f, -64.1f, false}, {96.1f, -64.1f, false},      // 24-29 west and south
    {71, 17.8f, false}, {96.1f, 50.5f, false}, {71, 92.1f, false}, {71, 39.0f, false}, {76.5f, 50.5f, false}, {71, 54.0f, false}, {65.4f, 50.5f, false},      // 30-36 the gates of the park, and round its fountain
    {70, -10.6f, false},                                                                                // 37 before the gate of the school
};
constexpr int NODES = int(sizeof NODE / sizeof *NODE);
struct Edge { int a, b; Way way; float width; std::vector<vec3> line; float len = 0; };
vec3 point(int n) { return {NODE[n].x, road::LEVEL, -NODE[n].y}; }

struct Box2 { vec3 c, u, v; float hu, hv; };             // what stands on the ground, seen from above
std::vector<Box2> standing() {
    std::vector<Box2> v;
    for (world::Sector place_ : {world::TOWN, world::OUTER}) for (const world::Solid& q : world::place(place_).solids) {
        const float t = std::fabs(q.r.c[0].y) * q.h.x + std::fabs(q.r.c[1].y) * q.h.y + std::fabs(q.r.c[2].y) * q.h.z;
        if (q.c.y + t < road::LEVEL + 0.32f || q.c.y - t > road::LEVEL + 1.75f) continue;
        // the axis that stands most upright is left out
        int up = 0;
        for (int k = 1; k < 3; k++) if (std::fabs(q.r.c[k].y) > std::fabs(q.r.c[up].y)) up = k;
        const int a = (up + 1) % 3, b = (up + 2) % 3;
        vec3 u{q.r.c[a].x, 0, q.r.c[a].z}, w{q.r.c[b].x, 0, q.r.c[b].z};
        if (length(u) < 0.1f || length(w) < 0.1f) continue;
        v.push_back({q.c, normalize(u), normalize(w), q.h[a], q.h[b]});
    }
    return v;
}
float gap(const Box2& b, vec3 p) {
    const vec3 d{p.x - b.c.x, 0, p.z - b.c.z};
    return std::hypot(std::max(0.f, std::fabs(dot(d, b.u)) - b.hu), std::max(0.f, std::fabs(dot(d, b.v)) - b.hv));
}
// Every way as a line that keeps clear of posts, machines and fences.
const std::vector<Edge>& ways() {
    static const std::vector<Edge> all = [] {
        std::vector<Edge> v = {
            {1, 4, WALK, 0.55f, {}}, {4, 6, WALK, 0.55f, {}}, {2, 5, WALK, 0.55f, {}}, {5, 7, WALK, 0.55f, {}}, {0, 8, WALK, 0.55f, {}}, {3, 9, WALK, 0.55f, {}},
            {1, 10, WALK, 0.50f, {}}, {0, 11, WALK, 0.50f, {}}, {2, 12, WALK, 0.50f, {}}, {3, 13, WALK, 0.50f, {}},
            {6, 14, WALK, 0.55f, {}}, {7, 30, WALK, 0.55f, {}}, {30, 15, WALK, 0.55f, {}}, {16, 18, WALK, 0.45f, {}}, {17, 19, WALK, 0.45f, {}}, {15, 31, WALK, 0.50f, {}}, {31, 20, WALK, 0.50f, {}},
            {20, 32, WALK, 0.50f, {}}, {32, 21, WALK, 0.50f, {}}, {12, 21, WALK, 0.50f, {}}, {13, 22, WALK, 0.50f, {}}, {22, 23, WALK, 0.50f, {}}, {23, 24, WALK, 0.50f, {}}, {9, 24, WALK, 0.55f, {}}, {8, 25, WALK, 0.55f, {}},
            {25, 26, WALK, 0.50f, {}}, {26, 27, WALK, 0.50f, {}}, {11, 27, WALK, 0.50f, {}}, {10, 28, WALK, 0.50f, {}}, {28, 29, WALK, 0.50f, {}}, {29, 14, WALK, 0.50f, {}},
            {30, 33, WALK, 1.6f, {}}, {33, 34, WALK, 1.2f, {}}, {33, 36, WALK, 1.2f, {}}, {34, 35, WALK, 1.2f, {}}, {36, 35, WALK, 1.2f, {}}, {34, 31, WALK, 1.0f, {}}, {35, 32, WALK, 1.2f, {}},
            {14, 15, OVER_A, 1.0f, {}}, {16, 17, OVER_A, 1.0f, {}}, {14, 16, OVER_C, 1.0f, {}}, {15, 17, OVER_C, 1.0f, {}}, {21, 22, OVER_FREE, 1.0f, {}}, {24, 25, OVER_FREE, 1.0f, {}}, {27, 28, OVER_FREE, 1.0f, {}},
            {1, 2, OVER_A, 1.0f, {}}, {0, 3, OVER_A, 1.0f, {}}, {0, 1, OVER_C, 1.0f, {}}, {3, 2, OVER_C, 1.0f, {}}, {4, 5, OVER_FREE, 1.0f, {}},
        };
        const std::vector<Box2> things = standing();
        for (Edge& e : v) {
            const vec3 a = point(e.a), b = point(e.b), d = normalize(b - a), s{-d.z, 0, d.x};
            const float L = flat2(a, b);
            const int n = std::max(2, int(L / 0.5f)), M = 11;
            std::vector<Box2> near;
            for (const Box2& q : things) if (const float t = dot(q.c - a, d); t > -3 - q.hu - q.hv && t < L + 3 + q.hu + q.hv && std::fabs(dot(q.c - a, s)) < 2.5f + q.hu + q.hv) near.push_back(q);
            std::vector<std::vector<float>> cost(size_t(n) + 1, std::vector<float>(size_t(M), 0));
            std::vector<std::vector<int>> from(size_t(n) + 1, std::vector<int>(size_t(M), 0));
            auto off = [&](int j) { return e.width * (float(j) / float(M - 1) * 2 - 1); };
            for (int i = 0; i <= n; i++) for (int j = 0; j < M; j++) {
                const vec3 p = a + d * (L * float(i) / float(n)) + s * off(j);
                float room = 1;
                for (const Box2& q : near) room = std::min(room, gap(q, p));
                float c = 0.05f * sq(off(j)) + (room < 0.27f ? 60 * (0.27f - room) + 4 : room < 0.5f ? 0.5f - room : 0);
                if (i) {
                    float best = 1e9f;
                    for (int k = std::max(0, j - 2); k <= std::min(M - 1, j + 2); k++) if (const float q = cost[size_t(i) - 1][size_t(k)] + 0.35f * std::fabs(float(j - k)); q < best) best = q, from[size_t(i)][size_t(j)] = k;
                    c += best;
                }
                cost[size_t(i)][size_t(j)] = c;
            }
            int j = int(std::min_element(cost[size_t(n)].begin(), cost[size_t(n)].end()) - cost[size_t(n)].begin());
            e.line.resize(size_t(n) + 1);
            for (int i = n; i >= 0; i--) e.line[size_t(i)] = a + d * (L * float(i) / float(n)) + s * off(j), j = from[size_t(i)][size_t(j)];
            for (int r = 0; r < 3; r++) for (size_t i = 1; i < size_t(n); i++) e.line[i] = e.line[i] * 0.5f + (e.line[i - 1] + e.line[i + 1]) * 0.25f;
            for (size_t i = 1; i < e.line.size(); i++) e.len += flat2(e.line[i], e.line[i - 1]);
        }
        return v;
    }();
    return all;
}
int edgeOf(int a, int b) {
    const auto& w = ways();
    for (size_t i = 0; i < w.size(); i++) if ((w[i].a == a && w[i].b == b) || (w[i].a == b && w[i].b == a)) return int(i);
    return 0;
}
// The place so many metres along the way from one to the other.
vec3 on(int from, int to, float t) {
    const Edge& e = ways()[size_t(edgeOf(from, to))];
    if (e.a != from) t = e.len - t;
    const float u = std::clamp(t / e.len, 0.f, 1.f) * float(e.line.size() - 1);
    const size_t i = std::min(size_t(u), e.line.size() - 2);
    return lerp(e.line[i], e.line[i + 1], u - float(i));
}
// What carries a foot, by squares of two metres: nobody has to go through all the walls of the town for a step.
struct Floor {
    static constexpr float X = -190, Z = -105, CELL = 2;
    static constexpr int W = 196, H = 92;
    std::vector<std::vector<const world::Solid*>> at{size_t(W * H)};
    Floor() {
        for (world::Sector p : {world::TOWN, world::OUTER}) for (const world::Solid& q : world::place(p).solids) {
            const vec3 e{std::fabs(q.r.c[0].x) * q.h.x + std::fabs(q.r.c[1].x) * q.h.y + std::fabs(q.r.c[2].x) * q.h.z, std::fabs(q.r.c[0].y) * q.h.x + std::fabs(q.r.c[1].y) * q.h.y + std::fabs(q.r.c[2].y) * q.h.z,
                         std::fabs(q.r.c[0].z) * q.h.x + std::fabs(q.r.c[1].z) * q.h.y + std::fabs(q.r.c[2].z) * q.h.z};
            if (q.c.y + e.y > road::LEVEL + 4.0f || q.c.y + e.y < road::LEVEL + 0.01f) continue;
            const int x0 = std::max(0, int((q.c.x - e.x - X) / CELL)), x1 = std::min(W - 1, int((q.c.x + e.x - X) / CELL)), z0 = std::max(0, int((q.c.z - e.z - Z) / CELL)), z1 = std::min(H - 1, int((q.c.z + e.z - Z) / CELL));
            for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) at[size_t(z * W + x)].push_back(&q);
        }
    }
};
}  // namespace

// The highest thing that carries, up to a step above.
float folk::groundAt(vec3 p) {
    static const Floor floor;
    float h = road::LEVEL;
    const int x = int((p.x - Floor::X) / Floor::CELL), z = int((p.z - Floor::Z) / Floor::CELL);
    if (x < 0 || z < 0 || x >= Floor::W || z >= Floor::H) return h;
    for (const world::Solid* q_ : floor.at[size_t(z * Floor::W + x)]) {
        const world::Solid& q = *q_;
        const vec3 d = q.r.tmul(p - q.c), up = q.r.tmul({0, 1, 0});
        int k = 0;
        for (int i = 1; i < 3; i++) if (std::fabs(up[i]) > std::fabs(up[k])) k = i;
        if (std::fabs(up[k]) < 0.86f) continue;                              // (a roof of thirty degrees carries nobody)
        const float t = ((up[k] > 0 ? q.h[k] : -q.h[k]) - d[k]) / up[k];        // so far above the point its upper side is
        const vec3 on_ = d + up * t;
        bool in = true;
        for (int i = 0; i < 3; i++) if (i != k) in &= std::fabs(on_[i]) <= q.h[i];
        if (in && t < 0.30f && p.y + t > h) h = p.y + t;
    }
    return h;
}
const folk::Type folk::TYPE[12] = {{"salary", 1.71f, 1.42f}, {"office", 1.59f, 1.30f}, {"granny", 1.48f, 0.78f}, {"grandpa", 1.61f, 0.90f}, {"pupil", 1.70f, 1.35f}, {"student", 1.58f, 1.22f},
                                   {"runner", 1.62f, 1.60f}, {"worker", 1.72f, 1.38f}, {"neighbour", 1.74f, 1.30f}, {"mother", 1.57f, 1.20f}, {"boy", 1.36f, 1.25f}, {"girl", 1.40f, 1.20f}};
const std::vector<vec3>& folk::rest(int model) {
    static std::vector<std::vector<vec3>> all;
    if (all.empty()) for (const living::Model& m : living::models()) { all.emplace_back(); for (const living::Bone& b : m.bones) all.back().push_back(b.head); }
    static const std::vector<vec3> none;
    return size_t(model) < all.size() ? all[size_t(model)] : none;
}
// The same twelve sets of clothes in other colours; uniforms stay uniforms.
vec3 folk::clothes(int id, int turn) {
    static constexpr vec3 C[] = {{1, 1, 1}, {.62f, .74f, 1}, {1, .72f, .62f}, {.72f, .95f, .72f}, {1, .90f, .58f}, {.86f, .70f, .98f}, {.55f, .55f, .58f}, {1, .62f, .74f}, {.60f, .90f, .92f}};
    if (id == PUPIL || id == STUDENT) return C[0];
    const vec3 c = C[size_t(turn * 5 + id * 3) % 9];
    return id == SALARY || id == WORKER ? lerp(vec3{1, 1, 1}, c, 0.45f) : c;
}
folk::Leg folk::leg(int from, int to) { const Edge& e = ways()[size_t(edgeOf(from, to))]; return {e.len, e.way == WALK}; }
vec3 folk::on(int from, int to, float t) { return ::on(from, to, t); }
int folk::after(int from, int to, Rng& rng, bool pavement) {
    int next[8], n = 0;
    for (const Edge& q : ways()) if ((q.a == to || q.b == to) && (!pavement || q.way == WALK)) if (const int o = q.a == to ? q.b : q.a; o != from && n < 8) next[n++] = o;
    return n ? next[rng.below(n)] : from;
}
void folk::nearest(vec3 p, int& from, int& to, float& along) {
    float best = 1e9f;
    for (const Edge& e : ways()) if (e.way == WALK) for (float t = 0.5f; t < e.len; t += 1) if (const float d = flat2(::on(e.a, e.b, t), p); d < best) best = d, from = e.a, to = e.b, along = t;
}
static constexpr int CROWD = 16;
using folk::groundAt, folk::rest, folk::TYPE, folk::TYPES;

void Stage::people(float dt, Fx& fx) {
    static const stride::Ground ground = groundAt;
    Rng& why = rng;
    // The town is large and they are few: they walk where he can see them, and whoever has been left far behind comes along somewhere else.
    const auto enter = [&](Folk& f, bool anywhere) {
        for (int guard = 0; guard < 30; guard++) {
            f.id = why.below(TYPES);
            int twice = 0;
            for (const Folk& o : folk) twice += &o != &f && o.id == f.id && flat2(o.w.p, watcher) < 90;
            if (twice == 0 || (twice == 1 && guard > 15)) break;
        }
        const folk::Type& t = TYPE[f.id];
        f.model = living::model(t.name), f.tall = t.tall, f.pace = t.pace * why.range(0.9f, 1.1f), f.turn += 1 + why.below(4), f.job = folk::PASSER;
        float best = 1e9f;
        int from = 0, to = 1;
        float along = 2;
        for (int guard = 0; guard < 70; guard++) {
            const Edge& e = ways()[size_t(why.below(int(ways().size())))];
            if (e.way != WALK || e.len < 5) continue;
            const float s_ = why.range(1.5f, e.len - 1.5f);
            const vec3 p = on(e.a, e.b, s_);
            const float d = flat2(p, watcher), ahead_ = dot(normalize(vec3{p.x - watcher.x, 0, p.z - watcher.z}), gaze);
            // in the first moment anywhere near; later only where he does not look, or so far off that it does not catch the eye
            float bad = d > 70 ? d - 70 : 0;
            if (!anywhere) bad += d < (ahead_ > 0.25f ? 52 : 18) ? 60 : 0;
            for (const Folk& o : folk) if (&o != &f && o.turn) bad += flat2(o.w.p, p) < 1.6f ? 80 : flat2(o.w.p, p) < 9 ? 6 : 0;
            if (bad < best) best = bad, from = e.a, to = e.b, along = s_;
            if (bad <= 0) break;
        }
        f.from = from, f.to = to, f.along = along;
        if (why.chance(0.5f)) std::swap(f.from, f.to), f.along = ways()[size_t(edgeOf(f.from, f.to))].len - f.along;
        f.aside = why.range(0.05f, 0.25f), f.mood = 0, f.wait = f.still = 0, f.look = why.range(2, 9);
        f.w = {}, f.w.busy = f.id == 2 || f.id == 9 ? 2 : f.id == 3 ? 3 : (f.id == 0 || f.id == 5 || f.id == 8) && why.chance(0.4f) ? 1 : 0;
        const vec3 p = on(f.from, f.to, f.along), q = on(f.from, f.to, f.along + 0.6f);
        stride::put(f.w, {p.x, groundAt(p + vec3{0, 0.35f, 0}), p.z}, std::atan2(q.x - p.x, q.z - p.z), f.tall, ground);
    };
    if (folk.empty()) { if (living::models().empty()) return; folk.resize(size_t(CROWD)); for (Folk& f : folk) enter(f, true); }
    if (folk.size() != size_t(CROWD)) { const size_t n = folk.size(); folk.resize(size_t(CROWD)); for (size_t i = n; i < folk.size(); i++) enter(folk[i], false); }
    for (Folk& f : folk) {
        if (flat2(f.w.p, watcher) > 95) { enter(f, flat2(watcher, {0, 0, 0}) > 400); continue; }
        if (f.job != folk::PASSER) { trouble(f, dt, fx); continue; }
        const Edge* e = &ways()[size_t(edgeOf(f.from, f.to))];
        const float far = flat2(f.w.p, watcher);
        float want = f.pace;
        // ---- the end of this way: which one next
        if (f.along > e->len - 0.35f) {
            if (NODE[f.to].end) { if (far > 34 || f.still > 40) { enter(f, false); continue; } want = 0, f.still += dt; }
            else {
                int next[8], n = 0;
                for (const Edge& q : ways()) if (q.a == f.to || q.b == f.to) if (const int o = q.a == f.to ? q.b : q.a; o != f.from) next[n++] = o;
                if (f.mood != 1) f.seen = uint8_t(next[why.below(n)]);
                const Edge& q = ways()[size_t(edgeOf(f.to, f.seen))];
                float left = 0;
                bool go = q.way == WALK;
                const float need = q.len / std::max(f.pace, 1.15f) + 5;
                if (q.way == OVER_A) go = road::lamp(lights, 1, &left) == road::GO && left > need;
                if (q.way == OVER_C) go = road::lamp(lights, 0, &left) == road::GO && left > need;
                if (q.way == OVER_FREE) {                       // first a look, then over, once nobody comes who could not stop
                    go = f.wait > 1.2f;
                    for (const Car& c : cars) go &= flat2(c.p, on(f.to, f.seen, q.len * 0.5f)) > 5 + c.v * 2.2f || c.v < 0.3f;
                }
                if (go) { f.mood = q.way == WALK ? 0 : 2, f.from = f.to, f.to = f.seen, f.along = 0, f.wait = 0, e = &q; }
                else f.mood = 1, f.wait += dt, want = 0;
            }
        }
        if (f.mood == 2) {
            // over the road one does not dawdle, and hurries when the lamp is about to change
            want = std::max(want, 1.15f);
            float left = 99;
            if (e->way == OVER_A) road::lamp(lights, 1, &left);
            if (e->way == OVER_C) road::lamp(lights, 0, &left);
            want = std::max(want, std::min((e->len - f.along) / std::max(left - 0.8f, 0.5f), 2.1f));
        }
        // ---- where to: a little ahead on the line, on the left of it, round others
        const float reach_ = 0.55f + 0.45f * f.w.v;
        vec3 goal = on(f.from, f.to, f.along + reach_);
        const vec3 next = on(f.from, f.to, f.along + reach_ + 0.3f);
        vec3 d{next.x - goal.x, 0, next.z - goal.z};
        if (length(d) < 1e-3f) d = {std::sin(f.w.yaw), 0, std::cos(f.w.yaw)};
        d = normalize(d);
        const vec3 lft{d.z, 0, -d.x};
        float aside = e->way == WALK ? f.aside * 0.8f : f.aside * 2.4f;
        auto round = [&](vec3 p, float r, bool comes) {
            const vec3 q{p.x - f.w.p.x, 0, p.z - f.w.p.z};
            const float a = dot(q, d), s = dot(q, lft);
            if (a < 0.1f || a > (comes ? 3.4f : 2.0f) || std::fabs(s) > r + 0.32f) return;
            aside += (s > 0.02f ? -1 : 1) * (r + 0.36f - std::fabs(s)) * smooth(comes ? 3.4f : 2.0f, 0.8f, a);
            if (a < 0.75f + r && std::fabs(s) < r + 0.1f) want = std::min(want, comes ? 0.35f : 0.f);
        };
        for (const Folk& o : folk) if (&o != &f) round(o.w.p, 0.24f, std::cos(o.w.yaw - f.w.yaw) < 0);
        if (std::fabs(watcher.y - 1.5f - f.w.p.y) < 1.2f) round(watcher, 0.30f, true);
        for (const Car& c : cars) {
            if (flat2(c.p, f.w.p) > 5) continue;
            // no step into the way of one that moves: where will it be in the next second and a half, and where he?
            const vec3 cf{std::cos(c.h), 0, -std::sin(c.h)};
            for (float t = 0; t < 1.6f && c.v > 0.3f; t += 0.25f) {
                const vec3 q = f.w.p + d * (std::max(want, 0.6f) * t) - (c.p + cf * (c.v * t));
                if (std::fabs(dot(q, cf)) < 2.1f && std::fabs(q.x * cf.z - q.z * cf.x) < 1.1f) { want = 0; break; }
            }
        }
        const bool stuck = f.mood != 1 && f.still > 1.5f && want < 0.05f && !(f.along > e->len - 0.35f);
        aside = std::clamp(aside, -0.62f, 0.62f);
        goal += lft * aside;
        // round a car that stands in his way: by the corner that is nearer, and out from where it has come too near
        bool detour = false;
        for (const Car& c : cars) {
            if (c.v > 0.3f || flat2(c.p, f.w.p) > 6 || want < 0.05f) continue;
            const vec3 cf{std::cos(c.h), 0, -std::sin(c.h)}, cs{-cf.z, 0, cf.x};
            const float hx = 2.12f, hz = 1.10f;
            const vec3 a{dot(f.w.p - c.p, cf), 0, dot(f.w.p - c.p, cs)}, b3 = f.w.p + d * 4 - c.p, b{dot(b3, cf), 0, dot(b3, cs)};
            const auto q_near = [](vec3 q, float x, float z) { return vec3{std::max(std::fabs(q.x) - x, 0.f), 0, std::max(std::fabs(q.z) - z, 0.f)}; };
            const auto inside = [&](vec3 q, float in) { return std::fabs(q.x) < hx - in && std::fabs(q.z) < hz - in; };
            const auto cut = [&](vec3 u, vec3 v) { for (int k = 1; k < 16; k++) if (inside(lerp(u, v, float(k) / 16), 0.06f)) return true; return false; };
            if (inside(a, 0.05f)) {
                const vec3 out_ = hx - std::fabs(a.x) < hz - std::fabs(a.z) ? cf * sgn(a.x) : cs * sgn(a.z);
                goal = f.w.p + out_ * 0.6f + d * 0.2f, detour = true;
            } else if (cut(a, b)) {
                float best = 1e9f;
                for (int k = 0; k < 4; k++) {
                    const vec3 q{(k & 1 ? 1.f : -1.f) * (hx + 0.10f), 0, (k & 2 ? 1.f : -1.f) * (hz + 0.10f)};
                    if (cut(a, q) || length(q - a) < 0.25f) continue;
                    // not out into the middle of the road for it: then he rather waits until it has gone
                    if (e->way != WALK && f.still < 12 && std::fabs(dot(c.p + cf * q.x + cs * q.z - on(f.from, f.to, f.along), lft)) > 1.7f) continue;
                    const float way = length(q - a) + length(b - q) + (cut(q, b) ? 2.5f : 0) + 1.2f * std::fabs(dot(c.p + cf * q.x + cs * q.z - f.w.p, lft));
                    if (way < best) best = way, goal = f.w.p + (c.p + cf * q.x + cs * q.z - f.w.p) * std::min(1.f, 1.2f / length(q - a)), detour = true;
                }
                if (best > 1e8f && f.still < 12 && length(q_near(a, hx, hz)) < 0.7f) want = 0;
            }
        }
        if (detour) want = std::max(want, 0.8f);
        // each waits for the other: a step to his own side, the odd ones first
        if (stuck && !detour && (f.still > 1.5f + 0.7f * float(f.id % 4))) {
            bool safe = true;
            for (const Car& c : cars) safe &= c.v < 0.3f || flat2(c.p, f.w.p) > 4.5f;
            if (safe) goal = f.w.p + lft * (f.id % 2 ? 0.8f : -0.8f) * (std::fmod(f.still, 6.f) < 4 ? 1.f : -1.f) + d * 0.5f, want = 0.55f;
        }
        // ---- what it does with its eyes: the lamp, the cars, whoever looks at it, the way
        f.look -= dt;
        const vec3 eye = f.w.p + vec3{0, 0.93f * f.tall, 0};
        vec3 at = eye + d * 6 + vec3{0, -0.35f, 0};
        float seen_ = 0.25f;
        if (f.mood == 1) {
            const vec3 over = on(f.to, f.seen, ways()[size_t(edgeOf(f.to, f.seen))].len);
            at = over + vec3{0, 2.7f, 0}, seen_ = 1;
            if (ways()[size_t(edgeOf(f.to, f.seen))].way == OVER_FREE) at = eye + vec3{std::fmod(f.wait, 1.6f) < 0.8f ? 8.f : -8.f, -0.3f, 0};
        } else if (far < 6 && f.look < 2.2f && f.look > 0) at = watcher, seen_ = 0.9f;
        if (f.look < 0) f.look = why.range(4, 12);
        const float ease_ = 1 - std::exp(-dt * 4);
        f.w.look = normalize(f.w.look + (normalize(at - eye) - f.w.look) * ease_), f.w.seen += (seen_ - f.w.seen) * ease_;
        // ---- one step
        float to = std::atan2(goal.x - f.w.p.x, goal.z - f.w.p.z);
        if (want < 0.05f && f.w.v < 0.2f) {
            to = f.w.yaw;
            if (f.mood == 1) { const vec3 o = on(f.to, f.seen, 3); to = std::atan2(o.x - f.w.p.x, o.z - f.w.p.z); }
        } else if (std::fabs(wrap(to - f.w.yaw)) > 1.1f) want = std::min(want, 0.45f);
        const vec3 was = f.w.p;
        stride::step(f.w, want, to, f.tall, dt, ground);
        // two bodies are never in one place, nor one in a car: whoever is pushed shuffles aside
        for (const Folk& o : folk) if (const float r = flat2(o.w.p, f.w.p); &o != &f && r < 0.46f) {
            const vec3 q = r > 0.02f ? vec3{f.w.p.x - o.w.p.x, 0, f.w.p.z - o.w.p.z} * (1 / r) : lft;
            f.w.p += q * std::min(0.46f - r, 0.7f * dt);
        }
        for (const Car& c : cars) if (flat2(c.p, f.w.p) < 2.6f) {
            const vec3 cf{std::cos(c.h), 0, -std::sin(c.h)}, cs{-cf.z, 0, cf.x};
            const float a = dot(f.w.p - c.p, cf), b = dot(f.w.p - c.p, cs), ia = 2.0f - std::fabs(a), ib = 1.02f - std::fabs(b);
            if (ia > 0 && ib > 0) f.w.p += (ia < ib ? cf * sgn(a) * std::min(ia, 2.4f * dt) : cs * sgn(b) * std::min(ib, 2.4f * dt));
        }
        f.along += std::max(0.f, dot(f.w.p - was, d));
        f.still = f.w.v < 0.1f ? f.still + dt : 0;
        if (f.w.landed >= 0 && far < 14 && f.w.v > 0.3f) fx.play(Snd::Step, f.w.foot[f.w.landed].at, 0.40f * (f.id == 0 || f.id == 1 ? 1.4f : 0.8f), why.range(0.85f, 1.1f), 2.5f);
    }
}

// Cars: the ones that drive and the ones that stand about; a plainer one from some way off, and somebody at the wheel where it moves.
static void drawCar(std::vector<living::Figure>& out, vec3 eye, const char* kind, vec3 p, float yaw, vec3 paint, float roll, float steer, float nod, bool driven, float climb = 0) {
    const float d = length(p - eye);
    if (d > 130) return;
    char name[24];
    snprintf(name, sizeof name, d > 18 ? "%s_far" : "%s", kind);
    living::Figure g;
    if ((g.model = living::model(name)) < 0) return;
    const std::vector<living::Bone>& b = living::models()[size_t(g.model)].bones;
    const quat q = axisAngle({0, 1, 0}, yaw) * axisAngle({1, 0, 0}, -climb);
    // the body dips when it brakes, the wheels stay on the road
    const quat body = q * axisAngle({1, 0, 0}, nod);
    g.at = p + vec3{0, 0.85f, 0}, g.sector = world::under(g.at), g.r = 2.2f, g.probe = world::probeAt(world::Sector(g.sector), g.at), g.paint = paint;
    g.bones.push_back(trs(p, body));
    for (size_t k = 1; k < b.size(); k++) {
        const vec3 h = b[k].head;
        const quat w = q * axisAngle({0, 1, 0}, k < 3 ? steer : 0) * axisAngle({1, 0, 0}, roll);
        g.bones.push_back(trs(p + rotate(q, h) - rotate(w, h), w));
    }
    if (driven && d < 30) {
        living::Figure m;
        snprintf(name, sizeof name, "driver_%s", kind);
        if ((m.model = living::model(name)) >= 0) m.sector = g.sector, m.at = g.at, m.r = 1.2f, m.probe = g.probe, m.shade = false, m.bones.push_back(g.bones[0]), out.push_back(std::move(m));
    }
    out.push_back(std::move(g));
}
// What darkens the ground under them and keeps the light off: a few boxes, in the coordinates of the world.
void Stage::shadeFolk(std::vector<BoxGpu>& out, vec3 eye) const {
    auto put = [&](vec3 c, const mat3& r, vec3 h, float pad) { BoxGpu b{}; b.c = c, b.hx = h.x, b.ax = r.c[0], b.hy = h.y, b.ay = r.c[1], b.hz = h.z, b.az = r.c[2], b.pad = pad; out.push_back(b); };
    for (const std::vector<Folk>* all : {&folk, &players, &keepers}) for (const Folk& f : *all) {
        if (length(f.w.p - eye) > 13) continue;
        if (stride::Shape s; posture(f, s)) { put(s.at + vec3{0, 0.12f * f.tall, 0}, toMat(axisAngle({0, 1, 0}, s.yaw)), vec3{0.12f, 0.16f, 0.10f} * f.tall, 0.2f); continue; }
        const mat3 r = toMat(axisAngle({0, 1, 0}, f.w.yaw));
        for (const stride::Foot& q : f.w.foot) put(q.at + r * vec3{0, 0.045f, 0.045f * f.tall}, r, {0.027f * f.tall, 0.042f, 0.076f * f.tall}, 0);
        put(f.w.p + vec3{0, 0.66f * f.tall, 0}, r, {0.12f * f.tall, 0.17f * f.tall, 0.07f * f.tall}, 0.3f);
    }
    for (const Car& c : cars) {
        if (length(c.p - eye) > 13) continue;
        const mat3 r = toMat(axisAngle({0, 1, 0}, c.h + PI / 2));
        put(c.p + vec3{0, 0.50f, 0}, r, {0.72f, 0.30f, 1.66f}, 0.1f);
        for (float x : {-0.66f, 0.66f}) for (float z : {-1.23f, 1.23f}) put(c.p + r * vec3{x, 0.27f, z}, r, {0.08f, 0.25f, 0.20f}, 0);
    }
}
void Stage::drawFolk(std::vector<living::Figure>& out, vec3 eye) const {
    static const std::vector<std::array<int, 3>> plain = [] {               // everybody near by, farther off and far off
        std::vector<std::array<int, 3>> v;
        for (const folk::Type& t : TYPE) { const std::string n = t.name; const int a = living::model(n.c_str()), b = living::model((n + "_far").c_str()), c = living::model((n + "_dot").c_str()); v.push_back({a, b < 0 ? a : b, c < 0 ? a : c}); }
        return v;
    }();
    for (const std::vector<Folk>* all : {&folk, &players, &keepers}) for (const Folk& f : *all) {
        const float d = length(f.w.p - eye);
        if (f.model < 0 || d > 120) continue;
        living::Figure g;
        g.model = plain[size_t(f.id)][d < 7 ? 0 : d < 24 ? 1 : 2], g.at = f.w.p + vec3{0, 0.5f * f.tall, 0}, g.sector = world::under(g.at), g.r = 0.75f * f.tall, g.probe = world::probeAt(world::Sector(g.sector), g.at);
        g.paint = folk::clothes(f.id, f.turn), g.shade = d < 40;
        const float small = f.tall / TYPE[f.id].tall;
        const std::vector<vec3>* bones = &rest(plain[size_t(f.id)][0]);
        std::vector<vec3> less;
        if (std::fabs(small - 1) > 0.01f) { less = *bones; for (vec3& b : less) b = b * small; bones = &less; }
        if (stride::Shape s; posture(f, s)) stride::shape(s, *bones, g.bones), g.at = s.at;
        else { stride::Grasp h; stride::pose(f.w, *bones, f.tall, g.bones, gesture(f, h) ? &h : nullptr); }
        if (bones == &less) stride::shrink(g.bones, small);
        out.push_back(std::move(g));
    }
    drawPlay(out, eye);
    static constexpr vec3 PAINT[12] = {{.80f, .80f, .78f}, {.030f, .070f, .190f}, {.42f, .022f, .020f}, {.52f, .55f, .58f}, {.56f, .46f, .30f}, {.030f, .130f, .085f}, {.22f, .23f, .25f}, {.026f, .026f, .030f}, {.20f, .42f, .58f}, {.68f, .46f, .06f}, {.50f, .24f, .13f}, {.86f, .84f, .78f}};
    static constexpr const char* KINDS[3] = {"van", "hatch", "wagon"};
    for (const Car& c : cars) {
        const vec3 f{std::cos(c.h), 0, -std::sin(c.h)};
        const float up = std::atan((road::rise(c.p.x + 1.2f * f.x, c.p.z) - road::rise(c.p.x - 1.2f * f.x, c.p.z)) / 2.4f);
        drawCar(out, eye, KINDS[c.kind % 3], c.p, c.h + PI / 2, PAINT[c.paint % 12], c.roll, c.steer, c.nod, c.wait < 20 || c.hurt <= 0, up);
    }
    for (const Parked& c : PARKED) drawCar(out, eye, c.kind, c.at, c.yaw, PAINT[(c.id * 7 + 1) % 12], 0.7f * float(c.id), c.id % 3 ? 0.f : 0.18f, 0, false);
}
