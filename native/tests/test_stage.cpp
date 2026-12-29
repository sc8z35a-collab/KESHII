// The places where erasers live, without a screen: nothing explodes, and life goes on.
#include <algorithm>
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
struct Tally { int sounds[int(Snd::Count) + 1] = {}, voices = 0, acts[int(Act::Count) + 1] = {}, lying = 0, frames = 0, drops = 0, war = 0, rows = 0, engaged = 0, still = 9999; };
    int war = 0, rows = 0, engaged = 0, still = 9999;
static void run(Stage& s, float secs, Tally& t, Hand h = {}) {
    for (int i = 0; i < int(secs * 60); i++) {
        Fx fx;
        s.fluids.clearFrame();
        s.tick(1.f / 60, h, fx, nullptr);
        SceneView v;
        s.draw(v);
        for (auto& q : fx.sounds) t.sounds[int(q.id)]++;
        t.frames++;
        bool blows = false;
        for (auto& a : s.actors) if (!a->e.dead && a->will.busy && (a->will.now.deed == will::D_FIGHT || a->will.now.deed == will::D_GRAPPLE || a->will.now.deed == will::D_BULLY || a->will.now.deed == will::D_STAB)) blows = true, t.engaged += 1;
        if (blows) t.war++, t.rows += t.still > 60 * 6, t.still = 0;       // apart by more than six seconds of peace: another fight
        else t.still++;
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
    printf("%-10s voices %4d thud %3d slap %3d crunch %3d squish %3d drops %3d | ", n, t.sounds[int(Snd::Count)], t.sounds[int(Snd::Thud)], t.sounds[int(Snd::Slap)], t.sounds[int(Snd::Crunch)], t.sounds[int(Snd::Squish)], t.drops);
    for (int i = 0; i < int(Act::Count); i++) if (t.acts[i]) printf("a%d %d  ", i, t.acts[i]);
    printf("| lying %.1f\n  blows: %d fights in %.0f s, %.0f%% of the time, %.1f in them at once\n", double(t.lying) / t.frames, t.rows, double(t.frames) / 60, 100.0 * t.war / t.frames, t.war ? double(t.engaged) / t.war : 0);
    CHECK(t.war < 0.30f * float(t.frames), "%s: they do nothing but fight", n);
}
// How deep a point lies inside a box, in millimetres; 0 outside.
static float within(const phys::Box& b, vec3 p) {
    const vec3 w = p - b.c, q{dot(b.r.c[0], w), dot(b.r.c[1], w), dot(b.r.c[2], w)};
    return std::max(0.f, 1000 * std::min({b.h.x - std::fabs(q.x), b.h.y - std::fabs(q.y), b.h.z - std::fabs(q.z)}));
}
// Nobody's hand and nobody's body may be inside anybody else, the floor, or itself.
struct Sunk {
    int n[4] = {}, deep[4] = {};
    float most[4] = {};
    int where[4] = {}, self[4] = {}, ground[4] = {};      // upper arm, elbow, forearm, wrist
    void add(int k, float mm) { n[k]++, deep[k] += mm > 1.5f, most[k] = std::max(most[k], mm); }
    void look(Stage& s) {
        for (auto& a : s.actors) {
            if (a->hidden) continue;
            const phys::Box mine = s.boxOf(*a);
            for (int i = 0; i < 2; i++) {
                if (a->e.arm[size_t(i)].cut < 0.9f) continue;
                const vec3 at[4] = {lerp(a->arms[i].s, a->arms[i].e, 0.6f), a->arms[i].e, lerp(a->arms[i].e, a->arms[i].w, 0.6f), a->arms[i].w};
                for (int j = 0; j < 4; j++) {
                    const vec3 p = at[j];
                    for (auto& o : s.actors) if (o.get() != a.get() && !o->hidden && length(s.boxOf(*o).c - p) < 0.05f) { const float mm = within(s.boxOf(*o), p); add(0, mm), where[j] += mm > 1.5f; }
                    if (s.site == PIT) {             // the basin is dished toward the drain
                        const float y = std::min(0.f, -0.010f + 0.0238f * std::max(std::fabs(p.x - 0.02f), std::fabs(p.z + 0.24f)));
                        add(1, std::max(0.f, (y - p.y) * 1000)), ground[j] += p.y < y - 0.0015f;
                    }
                    add(2, within(mine, p)), self[j] += within(mine, p) > 1.5f;
                }
            }
            for (auto& o : s.actors) {
                if (o.get() == a.get() || o->hidden || length(s.boxOf(*o).c - mine.c) > 0.08f) continue;
                for (int c = 0; c < 8; c++) add(3, within(s.boxOf(*o), mine.c + mine.r * vec3{c & 1 ? mine.h.x : -mine.h.x, c & 2 ? mine.h.y : -mine.h.y, c & 4 ? mine.h.z : -mine.h.z}));
            }
        }
    }
};
static void deeds(const Stage& s) {
    printf("  deeds: ");
    for (int d = 0; d < will::DEED_COUNT; d++) if (s.counts[d]) printf("%s %d (%d/%d)  ", will::name(will::Deed(d)), s.counts[d], s.came[d][1], s.came[d][0]);
    printf("\n");
}
static float foot_(const Stage& s, const Actor& a) { return s.foot(a).y; }
int main(int argc, char** argv) {
    // without an argument everything, otherwise one part: 0 line and pit, 1 the small houses, 2 the big one, 3 the third
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    auto on = [&](int k) { return part < 0 || part == k; };
    TilePool pool;
    int next = 1;
    auto t0 = std::chrono::steady_clock::now();
    if (on(10)) {  // one touch is one blow: walking and fighting do not rattle
        auto noise = [&](const char* what, bool fight) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(77), s.eye = {0, 0.34f, 0.46f};
            s.build(PIT);
            std::vector<Actor*> who;
            for (int i = 0; i < 6; i++) { auto a = make(next++, 7300 + uint64_t(i) * 31, 24); a->place = mind::AT_PIT; who.push_back(&s.spawn(std::move(a), {-0.10f + 0.045f * float(i), 0.001f, i % 2 ? -0.03f : 0.03f}, 0.4f)); }
            Tally t;
            run(s, 2, t);
            int knocks = 0, crowd = 0, worst = 0, pain = 0;
            std::vector<int> recent;
            for (int f = 0; f < 60 * 25; f++) {
                if (f % 240 == 0) for (size_t i = 0; i + 1 < who.size(); i += 2) {
                    Actor &a = *who[i], &b = *who[i + 1];
                    if (a.e.dead || b.e.dead) continue;
                    will::Offer k;
                    k.deed = fight ? will::D_FIGHT : will::D_WANDER, k.who = fight ? b.e.id : -1, k.value = 1, k.at = fight ? s.foot(b) : s.foot(a) + vec3{f % 480 ? -0.12f : 0.12f, 0, 0}, k.reach = 0.03f;
                    if (fight) a.fought = -1e3, s.calm(), a.e.mind.relation(b.e.id).heat = 1;
                    a.will.begin(k);
                }
                Fx fx;
                s.fluids.clearFrame(), s.tick(1.f / 60, {}, fx, nullptr);
                int n = 0;
                for (auto& q : fx.sounds) n += q.id == Snd::Thud || q.id == Snd::Slap || q.id == Snd::Clank || q.id == Snd::Punch || q.id == Snd::Fall;
                recent.push_back(n), knocks += n, worst = std::max(worst, n);
                int sum = 0;
                for (size_t i = recent.size() > 15 ? recent.size() - 15 : 0; i < recent.size(); i++) sum += recent[i];
                crowd = std::max(crowd, sum);
            }
            printf("  %s: %d knocks in 25 s, at most %d in one frame, %d in a quarter of a second\n", what, knocks, worst, crowd);
            CHECK(worst <= 5 && crowd <= 12, "%s rattles: %d in a frame, %d in a quarter of a second", what, worst, crowd);
            (void)pain;
        };
        noise("walking", false), noise("fighting", true);
        // the gate: forty at once become a handful, and the loudest of them stays
        SoundGate g;
        std::vector<SoundReq> q;
        for (int i = 0; i < 40; i++) { SoundReq r; r.id = i % 2 ? Snd::Thud : Snd::Punch, r.gain = 0.01f * float(i); q.push_back(r); }
        SoundReq v;
        q.push_back(v), g.pass(q, 1.f / 60);
        CHECK(q.size() == 3 && q[0].gain > 0.37f, "the gate lets %zu through", q.size());
        // the carton: whoever goes aboard does it by the open side
        if (part == 10) { printf("stage: %s\n", bad ? "FAILED" : "ok"); return bad != 0; }
    }
    if (on(6)) {   // straw, fruit, a full bladder, the little room, three against one, the heater
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(61), s.eye = {0, 0.34f, 0.46f}, s.podThere = true;
        s.buildHome(1), s.crumbs.push_back({{0.10f, 0, 0}, 4, false, 0});
        std::vector<Actor*> who;
        auto add = [&](vec3 at) { auto a = make(next++, 5100 + uint64_t(who.size()) * 23, 24); a->place = mind::AT_HOME; Actor& k = s.spawn(std::move(a), at, 0.4f); who.push_back(&k); return &k; };
        for (int i = 0; i < 6; i++) add({-0.10f + 0.045f * float(i), 0.001f, i % 2 ? -0.03f : 0.03f});
        for (int i = 0; i < 2; i++) s.put(Thing::Bale, {-0.12f + 0.2f * float(i), 0.02f, 0});
        for (int i = 0; i < 12; i++) s.put(Thing::Mikan, {-0.10f + 0.018f * float(i), 0.01f, 0.01f});
        for (Actor* a : who) a->bladder = 0.8f;
        Tally t;
        float belly = 0, wet = 0;
        for (int k = 0; k < 75; k++) { run(s, 2, t); for (Actor* a : who) belly = std::max(belly, a->belly); }
        int fruit = 0, straw = 0;
        for (const Thing& k : s.things) fruit += k.kind == Thing::Mikan, straw += k.kind == Thing::Bale && k.owner >= 0;
        for (Actor* a : who) wet += a->bladder > 0.75f;
        printf("  sweets: %d of 12 left, fullest %.2f, %d of 2 bales taken, %.0f still have to go; bale %d nest %d feast %d pee %d\n", fruit, double(belly), straw, double(wet), s.came[will::D_BALE][1], s.came[will::D_NEST][1], s.came[will::D_FEAST][1], s.came[will::D_PEE][1]);
        CHECK(fruit < 8 && belly > 0.1f, "nobody wants fruit");
        CHECK(straw > 0 && s.came[will::D_NEST][1] > 0, "nobody wants straw");
        CHECK(s.came[will::D_PEE][1] > 0, "nobody goes");
        // ---- three against one
        const int before = s.came[will::D_HOLDARM][0] + s.came[will::D_HOLDARM][1];
        int held = 0, both = 0, hits = 0;
        for (int round = 0; round < 6; round++) {
            for (int i = 0; i < 3; i++) who[size_t(i)]->gang = 7, who[size_t(i)]->e.mind.trait[mind::CRUEL] = 0.95f, who[size_t(i)]->e.mind.trait[mind::EMPATHY] = 0.05f;
            will::Offer f;
            f.deed = will::D_FIGHT, f.who = who[4]->e.id, f.value = 1, f.at = s.foot(*who[4]), f.reach = 0.034f;
            who[0]->fought = -1e3, s.calm(), who[0]->e.mind.relation(who[4]->e.id).heat = 1, who[0]->e.mind.emo[mind::RAGE] = 0.96f;
            who[0]->will.begin(f);
            for (int k = 0; k < 150; k++) { run(s, 0.1f, t); const Actor& v = *who[4]; held += v.grabT[0] > 0 || v.grabT[1] > 0, both += v.grabT[0] > 0 && v.grabT[1] > 0; if (v.e.dead) break; }
        }
        printf("  three against one: %d holds, an arm held %d, both %d tenths of a second; hauled off %d\n", s.came[will::D_HOLDARM][0] + s.came[will::D_HOLDARM][1] - before, held, both, s.came[will::D_HAULOFF][1]);
        CHECK(held > 10 && both > 0, "nobody holds it");
        (void)hits;
        // ---- the little room: nobody gets out while it is shut, however it is shaken
        Actor* in = add(POD_AT + vec3{-0.02f, 0.002f, 0});
        for (int k = 0; k < 40; k++) { s.podTo = {0.10f * std::sin(float(k)), 0.05f + 0.04f * std::cos(float(k) * 1.7f), 0}; run(s, 0.1f, t); }
        s.podTo = {};
        run(s, 25, t);
        const vec3 at = s.foot(*in);
        printf("  little room: at %.3f %.3f %.3f\n", double(at.x - POD_AT.x), double(at.y - POD_AT.y), double(at.z - POD_AT.z));
        CHECK(s.inPod(at), "got out of the little room");
        // ---- the heater: five minutes of it, and it is neither dead nor unconscious
        Actor* hot = add({0.02f, 0.001f, 0.05f});
        hot->pinned = true, hot->bind = 2;
        int out = 0, faces = 0;
        std::vector<int> seen(200, 0);
        for (int k = 0; k < 3000; k++) {
            Fx fx;
            s.scorch(*hot, 1, 0.1f, fx), run(s, 0.1f, t);
            out += hot->e.mind.out() || hot->e.dead;
            if (int w = int(hot->wear); w >= 0 && w < 200 && !seen[size_t(w)]++) faces++;
        }
        printf("  heater: dead %d, out %d of 3000, burnt %.2f, faces %d\n", int(hot->e.dead), out, double(hot->burn), faces);
        CHECK(!hot->e.dead && out < 30, "it fainted or died");
        CHECK(faces > 15, "always the same face");
    }
    if (on(8)) {   // a row of others stands between it and where it wants to go: it goes round them
        int there = 0;
        float worst = 0;
        for (int round = 0; round < 6; round++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(300 + uint64_t(round)), s.eye = {0, 0.34f, 0.46f};
            s.buildHome(1);
            auto a = make(next++, 4000 + uint64_t(round) * 19, 24);
            a->place = mind::AT_HOME;
            Actor& w = s.spawn(std::move(a), {-0.11f, 0.001f, 0.0f}, 0.4f);
            for (int i = 0; i < 3; i++) { auto o = make(next++, 4500 + uint64_t(round * 7 + i), 24); o->place = mind::AT_HOME; Actor& k = s.spawn(std::move(o), {-0.02f + 0.004f * float(i), 0.001f, -0.045f + 0.040f * float(i)}, 0.2f); k.pinned = true; }
            const vec3 goal{0.10f, 0.001f, 0.0f};
            Tally t;
            float took = 40;
            for (int k = 0; k < 400; k++) {
                if (!w.will.busy || w.will.now.deed != will::D_STROLL) { will::Offer f; f.deed = will::D_STROLL, f.at = goal, f.reach = 0.03f, f.value = 1; w.will.begin(f), w.think = 5; }
                run(s, 0.1f, t);
                if (length(s.foot(w) - goal) < 0.045f) { took = 0.1f * float(k); break; }
            }
            there += took < 40, worst = std::max(worst, took);
        }
        printf("  round the others: %d of 6 got there, the slowest after %.1f s\n", there, double(worst));
        CHECK(there >= 5, "stuck behind the others");
    }
    if (on(9)) {   // what is cut off falls down, and stays down
        for (int round = 0; round < 6; round++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(400 + uint64_t(round)), s.eye = {0, 0.34f, 0.46f};
            s.buildHome(1);
            for (int i = 0; i < 5; i++) { auto o = make(next++, 4700 + uint64_t(round * 7 + i), 24); o->place = mind::AT_HOME; s.spawn(std::move(o), {-0.08f + 0.04f * float(i), 0.001f, 0.0f}, 0.2f); }
            Tally t;
            run(s, 2, t);
            Fx fx;
            Actor& v = *s.actors[size_t(round) % 5];
            s.sever(v, normalize(vec3{0.2f, 1, 0.1f}), 58, 1, fx);
            run(s, 4, t);
            for (auto& b : s.bits) CHECK(s.phys.bodies[size_t(b.body)].p.y < 0.05f, "a piece stays up at %.3f", double(s.phys.bodies[size_t(b.body)].p.y));
        }
    }
    if (on(7)) {   // lifted over the press for a minute: one sentence after the other, never two at once
        audio::Bank bank;
        const char* pack = std::getenv("PACK");
        std::vector<uint8_t> raw;
        if (FILE* f = pack ? fopen(pack, "rb") : nullptr) { fseek(f, 0, SEEK_END), raw.resize(size_t(ftell(f))), rewind(f); if (fread(raw.data(), 1, raw.size(), f) != raw.size()) raw.clear(); fclose(f); }
        if (!raw.empty() && bank.open(std::move(raw))) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.eye = {0, 0.34f, 0.46f}, s.bank = &bank;
            s.build(PIT);
            std::vector<Actor*> who;
            for (int i = 0; i < 7; i++) { auto a = make(next++, 900 + uint64_t(i) * 31, 24); a->place = mind::AT_PIT; who.push_back(&s.spawn(std::move(a), {-0.40f + 0.09f * float(i), 0.001f, -0.12f}, 0.4f)); }
            Actor& h = *who[0];
            h.held = true, s.focus = h.e.id, s.phys.bodies[size_t(h.body)].held = true, s.phys.bodies[size_t(h.body)].target = {-0.455f, 0.16f, -0.235f}, s.phys.bodies[size_t(h.body)].holdForce = 5;
            double until = -1, any = -1;
            int said = 0, own = 0, others = 0;
            Hand hand;
            hand.there = true, hand.p = {-0.455f, 0.18f, -0.2f}, hand.holding = h.e.id;
            for (int k = 0; k < 90 * 60; k++) {
                Fx fx;
                if (k % 20 == 0) s.feel(h, mind::S_PRESS_NEAR, 1, -1, {-0.455f, 0.2f, -0.235f});
                if (k % 90 == 0) s.feel(h, mind::S_SQUEEZE, 0.7f);
                s.tick(1 / 60.f, hand, fx, nullptr);
                const double now = k / 60.0;
                for (const SoundReq& r : fx.sounds) if (r.id == Snd::Count && r.clip >= 0) {
                    const double end = now + double(bank[r.clip].sec / r.pitch);
                    if (r.who == h.e.id) said++, own += now < until - 0.05, until = end;
                    else others += now < until - 0.12;
                    any = std::max(any, end);
                }
            }
            printf("  over the press for 90 s: %d utterances, %d into its own words, %d of others into them\n", said, own, others);
            CHECK(said > 5 && own <= 2 && others == 0, "they talk over each other");
        }
    }
    if (on(5)) {   // hands and bodies stay outside of each other, in the crowd of the pit and in a full house
        for (int where = 0; where < 2; where++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(77), s.eye = {0, 0.34f, 0.46f};
            if (where) s.buildHome(1), s.crumbs.push_back({{0, 0, 0}, 4, false, 0});
            else s.build(PIT), s.dark = 0.6f;
            for (int i = 0; i < 9; i++) {
                auto a = make(next++, 1200 + uint64_t(i * 17), 30);
                a->place = where ? mind::AT_HOME : mind::AT_PIT, a->e.mind.snapped = !where;
                s.spawn(std::move(a), where ? vec3{-0.14f + 0.035f * float(i), 0.001f, i % 2 ? -0.03f : 0.03f} : vec3{-0.30f + 0.06f * float(i), 0.001f, i % 2 ? -0.20f : -0.28f}, 0.7f * float(i));
            }
            Tally t;
            Sunk k;
            for (int i = 0; i < 400; i++) run(s, 0.1f, t), k.look(s);
            static const char* NAME[4] = {"hand in another", "hand in the floor", "hand in itself", "body in another"};
            for (int i = 0; i < 4; i++) if (k.n[i]) {
                printf("  %s: %-18s %6d looks, %.3f%% deeper than 1.5 mm, worst %.1f mm\n", where ? "house" : "pit  ", NAME[i], k.n[i], 100.0 * k.deep[i] / k.n[i], double(k.most[i]));
                CHECK(k.deep[i] * 250 <= k.n[i], "%s", NAME[i]);
            }
            printf("         upper arm, elbow, forearm, wrist: in others %d %d %d %d, in itself %d %d %d %d, in the floor %d %d %d %d\n", k.where[0], k.where[1], k.where[2], k.where[3], k.self[0], k.self[1], k.self[2], k.self[3], k.ground[0], k.ground[1], k.ground[2], k.ground[3]);
        }
    }
    if (on(4)) {   // the pit: some are hurt, one is dead, a hand comes and goes; how differently they take it
        int kinds[5] = {}, total[will::DEED_COUNT] = {}, fine[will::DEED_COUNT] = {}, fell = 0, dead = 0;
        for (int round = 0; round < 6; round++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(50 + uint64_t(round)), s.eye = {0, 0.34f, 0.46f}, s.dark = 0.6f;
            s.build(PIT);
            for (int i = 0; i < 10; i++) {
                auto a = make(next++, 900 + uint64_t(round * 31 + i * 7), 20.f + 4 * float(i));
                a->place = mind::AT_PIT, a->e.mind.snapped = true, a->e.mind.social = 0.05f * float(i);
                a->e.mind.belief[mind::B_HAND_CRUEL] = 0.35f + 0.06f * float(i);
                Actor& k = s.spawn(std::move(a), {-0.42f + 0.085f * float(i % 5), 0.001f, i < 5 ? -0.30f : -0.18f}, 0.4f * float(i));
                // neighbours are friends: nobody puts himself before a stranger
                mind::Relation& r = k.e.mind.relation(k.e.id + (i % 2 ? -1 : 1));
                if (round & 1) r.like = 0.7f, r.bond = 0.6f, r.known = 1;
                Fx fx;
                if (i == 2) s.kill(k, fx);
                if (i == 4) s.sever(k, normalize(vec3{1, 0.3f, 0}), 9, 1, fx);
                if (i == 6) s.severArm(k, 0, 0.5f, 1, fx);
            }
            Tally t;
            for (int k = 0; k < 6; k++) {
                Hand h;
                h.there = k % 2 == 1, h.p = {-0.25f + 0.1f * float(k), 0.10f, -0.20f}, h.v = {0, k == 5 ? -0.9f : -0.1f, 0};      // reaches in, holds scissors, snatches
                if (k == 3) h.tool = 1;
                run(s, 7, t, h);
                for (auto& a : s.actors) if (!a->e.dead && a->e.mind.emo[mind::FEAR] > 0.2f) kinds[int(a->e.mind.nerve())]++;
            }
            for (int d = 0; d < will::DEED_COUNT; d++) total[d] += s.counts[d], fine[d] += s.came[d][1];
            for (auto& a : s.actors) dead += a->e.dead, fell += foot_(s, *a) > 0.03f;
        }
        printf("fear: run %d freeze %d give up %d stand %d others first %d | on the press %d, dead %d of 60\n", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], fell, dead);
        printf("  deeds: ");
        for (int d = 0; d < will::DEED_COUNT; d++) if (total[d]) printf("%s %d/%d  ", will::name(will::Deed(d)), fine[d], total[d]);
        printf("\n");
        CHECK(kinds[0] && kinds[1] && kinds[2] && kinds[3] && kinds[4], "everybody fears alike");
        for (int d : {will::D_FLEE, will::D_NURSE, will::D_SHIELD, will::D_TRAP, will::D_OFFER}) CHECK(total[d], "nobody ever did: %s", will::name(will::Deed(d)));
    }
    if (on(0)) {   // factory: standing erasers on the belt, one is torn, one thrown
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
    if (on(0)) for (int young = 1; young >= 0; young--) {   // the pit, full of quarrelling residents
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
    if (on(1)) {   // the tank: calm, fed and clean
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
        deeds(s);
        for (auto& a : s.actors) CHECK(s.plan().inside(s.foot(*a), 0.006f), "%d left the tank: %.3f %.3f %.3f", a->e.id, s.foot(*a).x, s.foot(*a).y, s.foot(*a).z);
        for (int d = 0; d < 30; d++) s.night(1.6f, 0);
        CHECK(s.actors[0]->e.age > 29, "no ageing");
        s.settle(), s.restore();
        run(s, 3, t);
    }
    for (int lv = 0; lv < 4; lv++) if (on(lv == 3 ? 2 : lv == 2 ? 3 : 1)) {   // life in the four houses: ladders, private rooms, the feeder, toys, blades
        static const int CAP[4] = {7, 9, 15, 24};
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(30 + uint64_t(lv)), s.eye = {0, 0.2f, 0.6f};
        s.buildHome(lv);
        const TankPlan& tp = s.plan();
        float white = 400, black = 200;
        s.feeder = {true, {tp.w / 2 - 0.028f, 0.002f, -tp.d / 2 + 0.052f}, &white, &black, 0.7f, 0};
        std::vector<int> armless;
        for (int i = 0; i < CAP[lv]; i++) {
            auto a = make(next++, 1500 + 40 * uint64_t(lv) + uint64_t(i), i % 5 ? 30 : 6);
            a->place = mind::AT_HOME;
            if (i == 3) { Severed x; a->e.severArm(0, 0.1f, x), a->e.severArm(1, 0.1f, x), armless.push_back(a->e.id); }          // no hands, no ladders
            int cols = std::max(1, int((tp.w - 0.05f) / 0.045f));
            s.spawn(std::move(a), {-tp.w / 2 + 0.030f + 0.045f * float(i % cols), 0.002f, 0.010f + 0.030f * float(i / cols) - 0.02f}, 0);
        }
        s.put(Thing::Ball, {0, 0.05f, 0.03f}), s.put(Thing::Ball, {0.05f, tp.level(1) + 0.05f, 0.03f}), s.put(Thing::Block, {-0.05f, 0.05f, 0.04f});
        if (lv == 3) s.put(Thing::Needle, {0.02f, tp.level(3) + 0.03f, 0.03f}), s.put(Thing::Blade, {-0.03f, tp.level(2) + 0.03f, 0.03f});
        Tally t;
        int climbs = 0, moves = 0, owner[2] = {-1, -1}, seen[4] = {};
        auto a0 = std::chrono::steady_clock::now();
        for (int sec = 0; sec < (lv == 3 ? 90 : 120); sec++) {
            std::vector<int> was;
            for (auto& a : s.actors) was.push_back(s.storeyOf(s.foot(*a)));
            run(s, 1, t);
            for (size_t i = 0; i < s.actors.size() && i < was.size(); i++) if (int k = s.storeyOf(s.foot(*s.actors[i])); k >= 0) climbs += k > was[i], seen[k]++;
            for (int k = 0; k < 2; k++) if (s.cage.owner[k] != owner[k]) moves++, owner[k] = s.cage.owner[k];
        }
        double each = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count() / t.frames;
        int naked = 0, dead = 0, out = 0, armed = 0;
        for (auto& a : s.actors) naked += a->e.naked(), dead += a->e.dead, out += s.storeyOf(s.foot(*a)) < 0, armed += a->item >= 0;
        printf("house %d: %.2f ms a frame, went up %d, per storey %d/%d/%d/%d, rooms changed hands %d, dead %d, naked %d, armed %d, eaten %.1f ml\n", lv + 1, each, climbs, seen[0], seen[1], seen[2], seen[3], moves, dead, naked, armed, 600 - white - black);
        print("", t), deeds(s);
        CHECK(climbs > 0, "nobody went upstairs in house %d", lv + 1);
        CHECK(out == 0, "%d got out of the closed house %d", out, lv + 1);
        if (out) for (auto& a : s.actors) if (s.storeyOf(s.foot(*a)) < 0) { const vec3 f = s.foot(*a); printf("  %d stands at %.3f %.3f %.3f, up %.2f, held %d hidden %d, dead %d, deed %s\n", a->e.id, f.x, f.y, f.z, a->upAxis.y, a->held, a->hidden, a->e.dead, will::name(a->will.now.deed)); }
        for (auto& a : s.actors) if (std::find(armless.begin(), armless.end(), a->e.id) != armless.end()) CHECK(s.storeyOf(s.foot(*a)) == 0, "%d went upstairs without hands", a->e.id);
        // the door opens: some of them will want to know what is out there
        Fx fx;
        s.openDoor(true, fx);
        run(s, 25, t);
        out = 0;
        for (auto& a : s.actors) out += s.storeyOf(s.foot(*a)) < 0;
        printf("  door open for 25 s: %d outside\n", out);
        s.shakeTo = {0.02f, 0, 0}, run(s, 0.3f, t), s.shakeTo = {-0.02f, 0, 0}, run(s, 0.3f, t), s.shakeTo = {}, run(s, 1, t);
        CHECK(length(s.shakeP) < 0.002f, "the house does not come to rest: %.4f", length(s.shakeP));
        s.settle(), s.restore(), run(s, 1, t);
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("stage: %s, %.0f ms\n", bad ? "FAILED" : "ok", ms);
    return bad != 0;
}
