// The places where erasers live, without a screen: nothing explodes, and life goes on.
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "game/stage.h"
static int bad = 0;
#define CHECK(c, ...) \
    do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static std::unique_ptr<Actor> make(int id, uint64_t seed, float months = 0) {
    auto a = std::make_unique<Actor>();
    a->e.birth(id, seed, int(seed % 20), 0.5f);
    a->e.months = months;
    a->e.mind.social = months > 30 ? 0.4f : 0;
    return a;
}
struct Tally { int sounds[int(Snd::Count) + 1] = {}, voices = 0, acts[int(Act::Count) + 1] = {}, lying = 0, frames = 0, drops = 0; };
static void run(Stage& s, float secs, Tally& t, Hand h = {}) {
    for (int i = 0; i < int(secs * 60); i++) {
        Fx fx;
        s.fluids.clearFrame();
        s.tick(1.f / 60, h, fx, nullptr);
        SceneView v;
        s.draw(v);
        for (auto& q : fx.sounds) t.sounds[int(q.id)]++;
        t.frames++;
        t.drops = std::max(t.drops, int(s.fluids.drops.size()));
        for (auto& a : s.actors) {
            t.lying += a->lying;
            if (a->order.left > 0) t.acts[int(a->order.act)]++;
            const phys::Body& b = s.phys.bodies[size_t(a->body)];
            if (!(std::isfinite(b.p.x + b.p.y + b.p.z) && a->e.mind.sane() && std::isfinite(a->g.pose0.x + a->g.pose1.x + a->a.face.gaze[0].x))) { CHECK(false, "not finite: actor %d", a->e.id); return; }
            if (b.p.y < -0.5f && s.site != FACTORY) { CHECK(false, "actor %d fell through the floor of %d at %.2f %.2f %.2f", a->e.id, s.site, b.p.x, b.p.y, b.p.z); return; }
        }
    }
}
static void print(const char* n, const Tally& t) {
    static const char* AN[] = {"Hang", "Shield", "CoverMouth", "CoverEyes", "Beg", "PushAway", "Cling", "Punch", "Fists", "RubHands", "HideBody", "HoldSleeve", "HoldWound", "WipeTears", "Point", "Cheer", "Reach", "Crawl", "Brace", "Flail", "Limp", "Scratch", "Eat", "Swat", "Hug", "HeadInHands", "Crossed"};
    printf("%-10s voices %4d thud %3d slap %3d crunch %3d squish %3d drops %3d | ", n, t.sounds[int(Snd::Count)], t.sounds[int(Snd::Thud)], t.sounds[int(Snd::Slap)], t.sounds[int(Snd::Crunch)], t.sounds[int(Snd::Squish)], t.drops);
    for (int i = 0; i < int(Act::Count); i++) if (t.acts[i]) printf("%s %d  ", AN[i], t.acts[i]);
    printf("| lying %.1f\n", double(t.lying) / t.frames);
}
int main() {
    TilePool pool;
    int next = 1;
    auto t0 = std::chrono::steady_clock::now();
    {   // factory: standing erasers on the belt, one is torn, one thrown
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.eye = {0, 0.2f, 0.47f};
        s.build(FACTORY);
        for (int i = 0; i < 6; i++) s.spawn(make(next++, 100 + i), vec3{-0.098f, 0.0402f, -0.074f} - vec3{0.8f, 0, 0.6f} * (0.03f + 0.05f * i), 0.4f);
        s.beltSpeed = 0;
        Tally t;
        run(s, 6, t);
        for (auto& a : s.actors) CHECK(!a->lying, "belt: %d fell over by itself (up %.2f)", a->e.id, a->upAxis.y);
        s.beltSpeed = 0.06f;
        run(s, 0.6f, t);
        s.beltSpeed = 0;
        run(s, 2, t);
        int down = 0;
        for (auto& a : s.actors) down += a->lying;
        CHECK(down <= 1, "belt start/stop toppled %d", down);
        Actor& a = *s.actors[2];
        Fx fx;
        float before = a.e.volume;
        CHECK(s.sever(a, normalize(vec3{0.5f, -0.8f, 0}), dot(normalize(vec3{0.5f, -0.8f, 0}), a.e.centre()) + 14, 0, fx), "tear removed nothing");
        printf("  torn: lost %.1f%%, bleeding %.2f, bits %zu\n", 100 * (before - a.e.volume), a.e.bleeding(), s.bits.size());
        phys::Body& b = s.phys.bodies[size_t(s.actors[4]->body)];
        b.v = {1.5f, 1.2f, -5}, b.w = {5, 2, 9}, b.wake();
        run(s, 5, t);
        print("factory", t);
        CHECK(t.drops > 10, "no blood flew");
    }
    for (int young = 1; young >= 0; young--) {   // the pit, full of quarrelling residents
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(9), s.eye = {0, 0.34f, 0.46f}, s.age = 0.7f, s.dark = 0.6f;
        s.build(PIT);
        Tally t;
        for (int i = 0; i < 16; i++) {              // they come down the chute one after another
            auto a = make(next++, 400 + i, young ? 0.5f : 40);
            a->place = mind::AT_PIT;
            a->e.mind.feel(mind::S_CHUTE_DROP, 1);
            a->e.mind.feel(mind::S_PIT_ARRIVE, 1);
            s.spawn(std::move(a), {-0.03f + 0.012f * (i % 6), 0.21f, -0.56f}, 0.3f * i, {0.15f * std::sin(i * 2.1f), -0.4f, 0.55f + 0.2f * std::sin(i * 1.3f)});
            run(s, 0.7f, t);
        }
        run(s, 45, t);
        print(young ? "pit new" : "pit old", t);
        float blood = 0;
        for (auto& p : s.fluids.patches) blood += p.bloody();
        int fl = 0, naked = 0, dead = 0;
        for (auto& f : s.flies) fl += f.state == Fly::Dead || f.state == Fly::Feign;
        for (auto& a : s.actors) naked += a->e.naked(), dead += a->e.dead;
        printf("  flies %zu (%d down), blood on scenery %.3f, naked %d, dead %d, loose sleeves %zu\n", s.flies.size(), fl, blood, naked, dead, s.loose.size());
        CHECK(!s.flies.empty(), "no flies in a filthy pit");
        // food attracts them
        s.crumbs.push_back({{0, 0, -0.3f}, 6, false, 0});
        Tally u;
        run(s, 15, u);
        print("  crumbs", u);
        CHECK(!s.eatenWhite.empty(), "nobody ate");
    }
    {   // the tank: calm, fed and clean
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(3), s.eye = {0, 0.2f, 0.5f};
        s.buildHome(0);
        for (int i = 0; i < 7; i++) {
            auto a = make(next++, 900 + i, 40);
            a->place = mind::AT_HOME;
            s.spawn(std::move(a), {-0.075f + 0.05f * (i % 4), 0.002f, -0.03f + 0.06f * (i / 4)}, 0);
        }
        Tally t;
        run(s, 60, t);
        print("home", t);
        for (auto& a : s.actors) CHECK(std::fabs(s.foot(*a).x) < 0.14f && std::fabs(s.foot(*a).z) < 0.1f, "%d left the tank", a->e.id);
        for (int d = 0; d < 30; d++) s.night(1.6f, 0);
        CHECK(s.actors[0]->e.age > 29, "no ageing");
        s.settle(), s.restore();
        run(s, 3, t);
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("stage: %s, %.0f ms\n", bad ? "FAILED" : "ok", ms);
    return bad != 0;
}
