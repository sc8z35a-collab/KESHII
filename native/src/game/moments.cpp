// Moments that stay with an eraser for as long as it lives.
#include <algorithm>

#include "game/stage.h"

using namespace mind;
constexpr size_t KEEP = 7;                                 // so many last a lifetime
constexpr int FRAMES = 4;                                  // each is a second long
constexpr float STEP = Moment::STEP;

static BoxGpu boxGpu(const phys::Box& b) {
    BoxGpu g;
    g.c = b.c, g.ax = b.r.c[0], g.ay = b.r.c[1], g.az = b.r.c[2], g.hx = b.h.x, g.hy = b.h.y, g.hz = b.h.z;
    return g;
}
Moment::Pose Stage::likeness(Actor& a) const {
    Moment::Pose p;
    p.id = a.e.id, p.naked = a.e.naked(), p.g = a.g, p.face = a.a.face, p.box = boxGpu(boxOf(a));
    for (int s = 0; s < 2; s++) p.arm[s] = a.arms[s], p.has[s] = a.e.arm[size_t(s)].cut > 0.02f;
    return p;
}
// What it will not forget: the first thing it ever saw, and the strongest of everything after that.
void Stage::remember(Actor& a, float dt) {
    a.memT -= dt;
    if (a.hidden || a.air || a.e.dead || a.dying > 0) return;
    auto shoot = [&](Moment& m) {
        m.frames.emplace_back();
        Moment::Frame& f = m.frames.back();
        f.push_back(likeness(a));
        std::vector<std::pair<float, Actor*>> near;
        for (auto& o : actors) if (o.get() != &a && !o->hidden) if (const float d = length(foot(*o) - foot(a)); d < 0.16f) near.push_back({d, o.get()});
        std::sort(near.begin(), near.end(), [](auto& x, auto& y) { return x.first < y.first; });
        for (size_t i = 0; i < std::min<size_t>(near.size(), 3); i++) f.push_back(likeness(*near[i].second));
    };
    if (a.shoot >= 0 && a.shoot < int(a.past.size())) {    // the rest of the moment
        Moment& m = a.past[size_t(a.shoot)];
        if (a.memT > 0) return;
        if (site != m.site || int(m.frames.size()) >= FRAMES) { a.shoot = -1, a.memT = 5; return; }
        shoot(m), a.memT = STEP;
        if (a.speaking > 0.3f && m.clip < 0) m.clip = a.clip, m.pitch = 0.99f + 0.42f * (a.e.look.voice - 1) + 0.03f * float(a.e.look.throat >> 1);
        return;
    }
    if (a.memT > 0) return;
    a.memT = 0.5f, a.since += 0.5f;
    const auto& e = a.e.mind.emo;
    const float feel[Moment::KINDS] = {0, std::max(e[JOY], std::max(e[RELIEF], 0.9f * e[HOPE])) + 0.15f, std::max(e[FEAR], e[PANIC]), std::max(e[GRIEF], 0.9f * e[SADNESS]) + 0.05f, e[RAGE], e[SHAME], sat(a.e.mind.painTotal() * 0.5f)};
    Moment m;
    if (a.past.empty()) m.kind = Moment::First, m.weight = 9;
    else for (int k = 1; k < Moment::KINDS; k++) if (feel[k] > m.weight) m.kind = uint8_t(k), m.weight = feel[k];
    if (m.weight < std::max(0.45f - 0.006f * a.since, 0.24f)) return;      // in a quiet life small things are remembered
    // of each sort only a few, and no weaker one takes the place of a stronger one
    int same = 0, weak = -1;
    for (size_t i = 0; i < a.past.size(); i++) same += a.past[i].kind == m.kind;
    for (size_t i = 1; i < a.past.size(); i++)
        if ((same >= 2 ? a.past[i].kind == m.kind : true) && (weak < 0 || a.past[i].weight < a.past[size_t(weak)].weight)) weak = int(i);
    if (same >= 2 || a.past.size() >= KEEP) {
        if (weak < 0 || a.past[size_t(weak)].weight + 0.05f > m.weight) return;
        a.past.erase(a.past.begin() + weak);
    }
    m.site = uint8_t(site);
    if (a.speaking > 0.3f) m.clip = a.clip, m.pitch = 0.99f + 0.42f * (a.e.look.voice - 1) + 0.03f * float(a.e.look.throat >> 1);
    shoot(m), a.past.push_back(std::move(m)), a.shoot = int(a.past.size()) - 1, a.memT = STEP, a.since = 0;
}

