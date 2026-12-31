// The town for a quarter of an hour: nobody drives over a red light or into somebody, nobody walks on red, nobody gets stuck, feet stand still where they stand.
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "assets.h"
#include "core/archive.h"
#include "game/place.h"
#include "game/road.h"
#define private public
#include "game/stage.h"
#undef private
#include <array>

// From the works to his own room on his own feet, the eye a metre and a half above whatever he stands on: metres walked, or less than nothing.
static float wayHome(vec3 from, vec3 to) {
    Earth e;
    e.build(), e.door(0, false), e.door(1, false);
    constexpr float G = 0.25f, R = 0.025f, UP = 1.5f;
    struct At { float g, y; int from; };
    std::map<std::pair<int, int>, At> seen;
    std::set<std::pair<float, std::pair<int, int>>> open;
    auto cell = [&](vec3 p) { return std::pair<int, int>{int(std::lround(p.x / G)), int(std::lround(p.z / G))}; };
    auto left = [&](std::pair<int, int> c) { return std::hypot(float(c.first) * G - to.x, float(c.second) * G - to.z); };
    const auto s = cell(from), t = cell(to);
    seen[s] = {0, e.below(from, 6), 0}, open.insert({left(s), s});
    float near = 1e9f;
    vec3 best;
    while (!open.empty()) {
        const auto c = open.begin()->second;
        open.erase(open.begin());
        const At a = seen[c];
        if (left(c) < near) near = left(c), best = {float(c.first) * G, a.y, float(c.second) * G};
        if (std::abs(c.first - t.first) < 2 && std::abs(c.second - t.second) < 2) return a.g;
        for (int k = 0; k < 8; k++) {
            const int dx = (k < 3) - (k > 4), dz = (k == 0 || k == 3 || k == 5) - (k == 2 || k == 4 || k == 7);
            if (!dx && !dz) continue;
            vec3 p{float(c.first) * G, a.y + UP, float(c.second) * G};
            const vec3 goal{float(c.first + dx) * G, a.y + UP, float(c.second + dz) * G};
            for (int i = 0; i < 10; i++) p = e.push(p + (goal - vec3{float(c.first) * G, a.y + UP, float(c.second) * G}) / 10.f, R);
            if (length(p - goal) > 0.06f) continue;
            const float y = e.below(goal, 6);
            if (y < -1e8f || std::fabs(y - a.y) > 0.6f) continue;
            const std::pair<int, int> n{c.first + dx, c.second + dz};
            const float g = a.g + G * std::hypot(float(dx), float(dz));
            if (auto it = seen.find(n); it != seen.end() && it->second.g <= g) continue;
            seen[n] = {g, y, 0}, open.insert({g + left(n), n});
        }
    }
    printf("  stuck %.1f m from home, at %.2f %.2f %.2f\n", near, best.x, best.y, best.z);
    return -1;
}

int main(int argc, char** argv) {
    openAssets();
    int bad = 0;
    auto check = [&](bool ok, const char* what, double got) { if (!ok) bad++; printf("%s %s (%.3f)\n", ok ? "ok  " : "BAD ", what, got); };
    auto s = std::make_unique<Stage>();
    s->site = HOME, s->rng = Rng(argc > 1 ? uint64_t(atoi(argv[1])) : 5), s->watcher = {-40, -2.3f, -9.8f};
    const float dt = 1.f / 60;
    double drove = 0, walked = 0, slip = 0, late = 0, stands = 0, skid = 0;
    int red = 0, hit = 0, jay = 0, crossed = 0, bump = 0, wait = 0;
    std::vector<float> stuck;
    std::vector<vec3> carWas, folkWas;
    std::vector<std::array<vec3, 2>> foot;
    std::vector<int> mood, turn;
    for (int i = 0; i < 60 * 900; i++) {
        Fx fx;
        s->lights += dt;
        s->traffic(dt, fx), s->people(dt, fx);
        carWas.resize(s->cars.size()), stuck.resize(s->cars.size());
        for (size_t k = 0; k < s->cars.size(); k++) {
            const Car& c = s->cars[k];
            const float d = std::hypot(c.p.x - carWas[k].x, c.p.z - carWas[k].z);
            if (i && d < 1) {
                drove += d;
                for (const road::Line& l : road::LINES) if (l.street >= 0) {
                    const vec3 fwd{std::cos(c.h), 0, -std::sin(c.h)};
                    const vec3 a = carWas[k] + fwd * 1.75f - l.at, b = c.p + fwd * 1.75f - l.at;
                    if (dot(fwd, l.way) > 0.6f && dot(a, l.way) < 0 && dot(b, l.way) >= 0 && std::fabs(dot(b, vec3{-l.way.z, 0, l.way.x})) < l.half) { crossed++; if (road::lamp(s->lights, l.street) == road::STOP) red++; }
                }
            }
            stuck[k] = c.v < 0.1f && c.wait <= 0 ? stuck[k] + dt : 0, stands = std::max(stands, double(stuck[k]));
            if (stuck[k] > 75 && stuck[k] < 75 + 1.5f * dt) { printf("  t %.0f: car %zu stands, round %d, lamps %d %d", i * dt, k, c.round, road::lamp(s->lights, 0), road::lamp(s->lights, 1)); for (const Car& o : s->cars) printf("; %d%s %.1f %.1f to %.0f held %.0f", int(&o - s->cars.data()), o.in ? "in" : "", o.p.x, -o.p.z, std::fmod(o.h * 57.3f, 360.f), o.held); for (const Folk& f : s->folk) if (length(f.w.p - c.p) < 8) printf("; folk %.1f %.1f mood %d", f.w.p.x, -f.w.p.z, f.mood); printf("\n"); }
            carWas[k] = c.p;
            for (const Folk& f : s->folk) {
                const vec3 q = f.w.p - c.p, fwd{std::cos(c.h), 0, -std::sin(c.h)};
                if (std::fabs(dot(q, fwd)) < 1.75f && std::fabs(dot(q, vec3{-fwd.z, 0, fwd.x})) < 0.85f) { hit++; if (hit % 60 == 1 && hit < 400) printf("  [to %d along %.1f v %.2f still %.1f yaw %.0f car %.0f dir round %d held %.0f]", f.to, f.along, f.w.v, f.still, f.w.yaw * 57.3f, c.h * 57.3f, c.round, c.held), printf("  t %.1f car %zu (%.1f %.1f, %.1f m/s) and folk %d (%.1f %.1f mood %d)\n", i * dt, k, c.p.x, -c.p.z, c.v, f.id, f.w.p.x, -f.w.p.z, f.mood); }
            }
        }
        folkWas.resize(s->folk.size()), foot.resize(s->folk.size()), mood.resize(s->folk.size()), turn.resize(s->folk.size());
        for (size_t k = 0; k < s->folk.size(); k++) {
            const Folk& f = s->folk[k];
            const float d = std::hypot(f.w.p.x - folkWas[k].x, f.w.p.z - folkWas[k].z);
            if (i && turn[k] == f.turn) {
                walked += d;
                for (int q = 0; q < 2; q++) if (!f.w.foot[q].air && f.w.landed != q) skid = std::max(skid, double(length(f.w.foot[q].at - foot[k][size_t(q)])));
                if (mood[k] == 1 && f.mood == 2) wait++;
                const vec3 p = f.w.p;
                if (-p.z > 11.4f && -p.z < 16.6f && (std::fabs(p.x + 52.2f) < 2 || std::fabs(p.x + 63.8f) < 2) && road::lamp(s->lights, 1) == road::STOP) { float left; road::lamp(s->lights, 1, &left); late = std::max(late, 25.0 - left); }
                if (mood[k] == 1 && f.mood == 2 && ((f.from <= 5 && f.to <= 5 && std::fabs(p.x + 58) < 9 && road::lamp(s->lights, std::fabs(s->folk[k].w.p.x + 58) > 4 && (f.from + f.to == 3) ? 1 : 0) == road::STOP))) jay++;
            }
            if (f.w.v < 0.1f && f.mood == 0) slip = std::max(slip, double(f.still));
            for (size_t j = 0; j < k; j++) if (std::hypot(f.w.p.x - s->folk[j].w.p.x, f.w.p.z - s->folk[j].w.p.z) < 0.30f) bump++;
            folkWas[k] = f.w.p, foot[k] = {f.w.foot[0].at, f.w.foot[1].at}, mood[k] = f.mood, turn[k] = f.turn;
        }
    }
    printf("cars %.0f m, over the lines %d times; people %.0f m, over the road %d times\n", drove, crossed, walked, wait);
    check(crossed > 40, "cars go through the crossing", crossed), check(red == 0, "over the line on red", red), check(hit == 0, "a car in somebody", hit), check(jay == 0, "steps on the road at red", jay), check(late < 7, "still on it after red, s", late);
    check(stands < 75, "the longest a car stands, s", stands), check(slip < 45, "the longest somebody stands for no reason, s", slip), check(wait > 10, "crossings on foot", wait);
    check(skid < 1e-4, "a standing foot moves, m", skid), check(bump < 60, "two in one place, frames", bump), check(walked > 4500, "metres walked", walked);
    if (argc < 2 || atoi(argv[1]) < 2) { const float w = wayHome({-90, HALL_Y + 1.5f, -38}, {0.6f, 0.7f, 2.0f}); check(w > 0, "metres on foot from the bench to the room", w); }
    printf("%s\n", bad ? "FAILED" : "passed");
    return bad != 0;
}
