// The places where erasers live, without a screen: nothing explodes, and life goes on.
#include <algorithm>
#include "why.h"
#include "core/archive.h"
#include <map>
#include <set>
#include <string>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#define private public
#include "game/stage.h"
#undef private
#include "voices.h"
constexpr float DESK_Y = -0.125f;
static int bad = 0;
#define CHECK(c, ...) \
    do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static std::unique_ptr<Actor> make(int id, uint64_t seed, float months = 0) {
    auto a = std::make_unique<Actor>();
    static const uint64_t other = getenv("SHIFT") ? strtoull(getenv("SHIFT"), nullptr, 10) * 7919 : 0;      // the same again with other people: is it a rule or luck?
    seed += other;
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
        for (const Thing& q : s.things) if (q.body >= 0) {
            const phys::Body& b = s.phys.bodies[size_t(q.body)];
            if (!std::isfinite(b.p.x + b.p.y + b.p.z + b.v.x + b.w.x + b.q.w) || b.p.y < -2) { CHECK(false, "a thing of kind %d is nowhere after %.2f s: %.2f %.2f %.2f v %.2f w %.2f", int(q.kind), double(t.frames) / 60, b.p.x, b.p.y, b.p.z, b.v.x, b.w.x); return; }
        }
        for (auto& a : s.actors) {
            t.lying += a->lying;
            if (a->order.left > 0) t.acts[int(a->order.act)]++;
            const phys::Body& b = s.phys.bodies[size_t(a->body)];
            if (!(std::isfinite(b.p.x + b.p.y + b.p.z) && a->e.mind.sane() && std::isfinite(a->g.pose0.x + a->g.pose1.x + a->a.face.gaze[0].x))) { CHECK(false, "not finite: actor %d", a->e.id); return; }
            if (getenv("OUTLOG") && b.p.y < -0.02f && b.p.y > -0.12f && s.site == PIT) printf("  out: actor %d %s step %d at %.3f %.3f %.3f v %.2f %.2f %.2f gait %d place %d held %d escapee %d t %.2f\n", a->e.id, a->will.busy ? will::name(a->will.now.deed) : "-", a->will.step, b.p.x, b.p.y, b.p.z, b.v.x, b.v.y, b.v.z, int(a->gait.kind), int(a->place), int(a->held), int(a->escapee), double(t.frames) / 60);
            if (b.p.y < (s.site == HOME ? -4.2f : -0.85f) && s.site != FACTORY) { CHECK(false, "actor %d fell through the floor of %d at %.2f %.2f %.2f", a->e.id, s.site, b.p.x, b.p.y, b.p.z); return; }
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
    openAssets();
    // without an argument everything, otherwise one part: 0 line and pit, 1 the small houses, 2 the big one, 3 the third
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    auto on = [&](int k) { return part < 0 || part == k; };
    TilePool pool;
    int next = 1;
    auto t0 = std::chrono::steady_clock::now();
    if (on(11)) {  // what has been agreed on in words holds in the world
        namespace G = says::AskItem;
        std::unique_ptr<Stage> now = std::make_unique<Stage>();
        Fx fx;
        std::vector<Actor*> k;
        auto scene = [&](int n) {
            now = std::make_unique<Stage>();
            Stage& s = *now;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.eye = {0, 0.34f, 0.46f};
            s.build(PIT), k.clear();
            for (int i = 0; i < n; i++) { auto a = make(next++, 9100 + uint64_t(i) * 17, 24); a->place = mind::AT_PIT; Actor& x = s.spawn(std::move(a), {-0.10f + 0.06f * float(i), 0.001f, 0.02f}, 0); x.e.mind.trait.fill(0.5f), x.e.mind.trait[mind::DECEIT] = 0.1f, x.e.mind.trait[mind::LOYAL] = 0.9f, x.e.mind.trait[mind::COWARD] = 0.1f, k.push_back(&x); }
            Tally t;
            run(s, 1, t);
        };
        auto secs = [&](float t) { Tally q; run(*now, t, q); };
        // ground
        scene(3);
        Actor *a = k[0], *b = k[1], *c = k[2];
        const vec3 ground = now->foot(*a);
        a->turf = {true, ground, 1, false, {}, now->site}, b->purse = {1, 0};
        now->crumbs.push_back({ground + vec3{0.01f, 0, 0}, 0.5f, true, 0, a->e.id});
        now->said(*b, *a, {{Move::AskItem, G::Place}, {Move::Trade, G::White}, {Move::Deal}, {Move::Deal}}, fx);
        CHECK(!a->turf.on && b->turf.on && length(b->turf.at - ground) < 1e-4f, "the ground was sold but has not changed hands");
        CHECK(now->crumbs.back().owner == b->e.id, "what lies buried there still belongs to the seller");
        CHECK(a->purse.x > 0.2f, "the seller has not been paid");
        CHECK(now->landlord(*c, ground) == b, "nobody respects the new owner");
        CHECK(now->bound(*a, *b) && now->bound(*b, *a), "after the bargain they are still at each other's throats");
        const float black = b->purse.x;
        b->purse = {}, a->turf = {true, ground + vec3{0.2f, 0, 0}, 0, false, {}, now->site};
        now->said(*b, *a, {{Move::AskItem, G::Place}, {Move::Trade, G::White}, {Move::Deal}}, fx);
        CHECK(b->turf.two && now->owns(*b, ground) && now->owns(*b, ground + vec3{0.2f, 0, 0}), "a second piece of ground is lost (%.2f)", black);
        CHECK(now->sworn(*b, a->e.id, Pact::Pay) && a->e.mind.relation(b->e.id).owes > 0.5f, "bought on credit, and nobody knows of it");
        // a loan, paid back; and one that is not
        scene(2), a = k[0], b = k[1];
        now->lend(*a, *b, 0.6f), b->purse = {0, 2};
        now->said(*b, *a, {{Move::PaidBack}}, fx);
        CHECK(std::fabs(a->purse.y - 0.6f) < 0.01f && a->e.mind.relation(b->e.id).owes == 0 && b->pacts.empty(), "the debt is not settled: %.2f paid, %.2f open", a->purse.y, a->e.mind.relation(b->e.id).owes);
        now->lend(*a, *b, 0.5f), b->purse = {0, 2}, a->purse = {};
        for (int i = 0; i < 60 && a->purse.y < 0.4f; i++) secs(2);
        CHECK(a->purse.y >= 0.4f, "whoever has the money and is honest pays by itself: %.2f", a->purse.y);
        now->lend(*a, *b, 0.5f), b->purse = {}, b->turf = {true, now->foot(*b), 0, false, {}, now->site}, a->turf = {};
        if (Pact* p = now->pact(*b, a->e.id, Pact::Pay)) p->left = -200;
        secs(0.5f);
        CHECK(a->turf.on && !b->turf.on && now->broken[Pact::Pay] > 0, "a debt that is not paid costs nothing");
        // names
        scene(3), a = k[0], b = k[1], c = k[2];
        CHECK(!a->e.mind.named(b->e.id), "knows a name nobody has told it");
        now->said(*a, *b, {{Move::AskName}, {Move::MyName, 0, b->e.id}}, fx);
        CHECK(a->e.mind.named(b->e.id) && !c->e.mind.named(b->e.id), "the name has not been learnt");
        now->said(*a, *c, {{Move::News, says::News::Thief, b->e.id}}, fx);
        CHECK(c->e.mind.named(b->e.id), "the name does not pass on");
        // peace and gang
        now->said(*a, *b, {{Move::Forgive}}, fx);
        CHECK(now->sworn(*a, b->e.id, Pact::Peace) && now->sworn(*b, a->e.id, Pact::Peace) && now->bound(*a, *b), "forgiven, and yet no peace");
        now->said(*a, *c, {{Move::Propose, says::Propose::Gang}, {Move::Agree, says::Propose::Gang}}, fx);
        CHECK(a->gang >= 0 && a->gang == c->gang && now->protects(*a, c->e.id) && now->protects(*c, a->e.id), "allies in name only");
        // guard: whoever has promised to help does so when it matters
        scene(3), a = k[0], b = k[1], c = k[2];
        now->said(*a, *b, {{Move::Promise, says::Promise::Help}}, fx);
        for (int i = 0; i < 3; i++) {
            will::Offer f;
            f.deed = will::D_FIGHT, f.who = b->e.id, f.at = now->foot(*b), f.reach = 0.034f, f.value = 1;
            c->will.begin(f), now->calm(), c->e.mind.emo[mind::RAGE] = 0.9f, c->e.mind.relation(b->e.id).heat = 1;
            secs(3);
        }
        CHECK(now->kept[Pact::Help] + now->broken[Pact::Help] > 0 || (now->pact(*a, b->e.id, Pact::Help) && now->pact(*a, b->e.id, Pact::Help)->strikes < 0), "help was promised and nobody came");
        // a secret
        scene(4), a = k[0], b = k[1], c = k[2];
        now->said(*a, *b, {{Move::News, says::News::Rich, c->e.id}, {Move::Promise, says::Promise::Secret}}, fx);
        CHECK(now->sworn(*b, a->e.id, Pact::Secret), "nobody has promised to keep it");
        const float before = a->e.mind.relation(b->e.id).respect + a->e.mind.relation(b->e.id).like;
        now->said(*b, *k[3], {{Move::News, says::News::Rich, c->e.id}}, fx), secs(0.3f);
        CHECK(now->broken[Pact::Secret] == 1 && a->e.mind.relation(b->e.id).respect + a->e.mind.relation(b->e.id).like < before, "it talked, and it had no price");
        // every plan they agree on is really begun, by both
        for (int plan : {int(says::Propose::Stroll), int(says::Propose::Nap), int(says::Propose::Hide), int(says::Propose::Escape), int(says::Propose::Guard), int(says::Propose::Explore)}) {
            scene(2), a = k[0], b = k[1];
            now->said(*a, *b, {{Move::Propose, plan}, {Move::Agree, plan}}, fx);
            CHECK(now->agreed[Pact::Join] > 0, "plan %d: nobody feels bound", plan);
            const int want = now->agreed[Pact::Join];
            for (int i = 0; i < 25 && now->kept[Pact::Join] < want; i++) secs(1);
            for (Actor* x : k) for (const Pact& p : x->pacts) if (p.kind == Pact::Join) printf("  %d has not begun to %s, does %s, chained %d\n", x->e.id, will::name(will::Deed(p.what)), x->will.busy ? will::name(x->will.now.deed) : "nothing", x->will.chained);
            CHECK(now->kept[Pact::Join] >= want, "plan %d: agreed by %d, begun by %d", plan, want, now->kept[Pact::Join]);
        }
        // it all survives being saved
        printf("  agreements:");
        for (int i = 0; i < Pact::KINDS; i++) printf(" %d/%d/%d", now->agreed[i], now->kept[i], now->broken[i]);
        printf("\n");
    }
    if (on(12)) {  // the seven steps of trust
        using mind::Tie; using mind::Trust;
        Trust t;
        for (int i = 0; i < 3000; i++) t.gain(1.2f);                 // nothing but talk, for a very long time
        t.settle(0.01f, true);
        printf("  trust: talk alone brings %.0f points, step %d\n", t.pts, int(t.tie));
        CHECK(t.tie == Tie::Friend, "talk makes a best friend");
        Trust g;
        int deeds = 0;
        std::array<int, 7> at{};
        for (; deeds < 400 && g.tie < Tie::Best; deeds++) {
            if (deeds % 9 == 4) g.prove(Trust::Nursed, 15);
            if (deeds % 20 == 19) g.prove(Trust::Word, 15);
            g.gain(14), g.settle(0.02f, true);
            if (!at[size_t(g.tie)]) at[size_t(g.tie)] = deeds + 1;
        }
        printf("  deeds needed: acquaintance %d mate %d friend %d best friend %d\n", at[1], at[2], at[3], at[4]);
        CHECK(at[3] > 0 && at[4] > 3 * at[3], "best friend comes too easily: %d after friend at %d", at[4], at[3]);
        g.prove(Trust::Saved, 25);
        while (g.pts < 900) g.gain(14);
        float days = 0;
        for (; days < 60 && g.tie < Tie::Family; days += 0.5f) g.settle(0.5f, true);
        CHECK(days > 9 && days < 12, "family after %.1f days", days);
        Trust h = g;
        h.tie = Tie::Best, h.held = 9, h.settle(1, false);
        CHECK(h.tie == Tie::Best && h.held < 7, "something stands between them, and still it goes on counting");
        while (g.pts < 1700) g.gain(14);
        float more = 0;
        for (; more < 90 && g.tie < Tie::Lifelong; more += 0.5f) g.settle(0.5f, true);
        CHECK(more > 29 && more < 32, "for life after %.1f days", more);
        for (int i = 0; i < 3; i++) g.lose(260);
        g.settle(0.1f, true);
        CHECK(g.tie < Tie::Family, "stabbed three times and still family (%.0f)", g.pts);
        // on the stage: a family is founded by both at once, and survives being saved; quarrel parts it
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(7), s.eye = {0, 0.34f, 0.46f};
        s.buildHome(1);
        Actor* k[2];
        for (int i = 0; i < 2; i++) { auto a = make(next++, 900 + uint64_t(i), 20); a->place = mind::AT_HOME; k[i] = &s.spawn(std::move(a), {-0.03f + 0.06f * float(i), s.cage.level ? 0.001f : 0.001f, 0.02f}, 0); }
        for (int i = 0; i < 2; i++) {
            mind::Relation& r = k[i]->e.mind.relation(k[1 - i]->e.id);
            r.like = 0.9f, r.known = 1, r.named = true, r.bond = 0.9f, r.trust.pts = 900, r.trust.proofs = 7, r.trust.tie = Tie::Best, r.trust.held = 9.99f;
        }
        Tally u;
        run(s, 12, u);
        CHECK(k[0]->e.mind.tie(k[1]->e.id) == Tie::Family && k[1]->e.mind.tie(k[0]->e.id) == Tie::Family, "no family: %d %d", int(k[0]->e.mind.tie(k[1]->e.id)), int(k[1]->e.mind.tie(k[0]->e.id)));
        CHECK(k[0]->e.mind.relation(k[1]->e.id).kin && k[0]->mate == k[1]->e.id, "a family that does not stay together");
        // the inspector climbs the same steps
        mind::Mind& m = k[0]->e.mind;
        const mind::Tie before = m.hand.tie;
        m.trust = 0, m.handWas = 0, m.belief[mind::B_HAND_CRUEL] = 0;
        for (int i = 0; i < 60; i++) m.trust = std::min(1.f, m.trust + 0.015f), run(s, 0.1f, u);
        run(s, 3, u);
        CHECK(m.hand.pts > 60 && m.hand.tie >= Tie::Mate && m.hand.tie >= before, "kindness counts for nothing: %.0f", m.hand.pts);
        const float high = m.hand.pts;
        m.trust -= 0.5f, run(s, 0.2f, u);
        CHECK(m.hand.pts < high - 100, "cruelty costs nothing");
    }
    if (on(13)) {  // nobody says what it cannot know
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(17), s.eye = {0, 0.34f, 0.46f};
        s.build(PIT);
        Actor* k[4];
        for (int i = 0; i < 4; i++) { auto a = make(next++, 1900 + uint64_t(i) * 7, 20); a->place = mind::AT_PIT; k[i] = &s.spawn(std::move(a), {-0.05f + 0.035f * float(i), 0.001f, 0}, 0); }
        namespace N = says::News;
        CHECK(!s.knowing(*k[0], N::Thief, k[1]->e.id), "knows of a theft that never was");
        s.learnt(*k[0], Ken::Deed, k[1]->e.id, N::Thief, {}, true, -1);
        Fx fx;
        for (Actor* a : k) a->e.mind.emo[mind::ANGER] = 0, a->e.mind.trait[mind::TRUSTING] = 1, a->e.mind.trait[mind::DECEIT] = 0;
        Convo c = s.said(*k[0], *k[2], {{Move::News, N::Thief, k[1]->e.id}}, fx);
        CHECK(s.knowing(*k[0], N::Thief, k[1]->e.id) == 2 && s.sourceOf(c, *k[0]) == says::Source::Saw, "saw it and does not say so");
        CHECK(s.knowing(*k[2], N::Thief, k[1]->e.id) == 1 && s.sourceOf(c, *k[2]) == says::Source::Heard, "was told, and says it saw it");
        CHECK(!s.knowing(*k[3], N::Thief, k[1]->e.id) && s.sourceOf(c, *k[3]) == says::Source::Vague, "was not there, and claims to know");
        // a place: only what has been seen; and not for ever
        vec3 at;
        CHECK(!s.findFor(*k[0], says::AskWhere::Friend, 99999, at), "knows where somebody is whom it has never seen");
        Crumbs far;
        far.p = {0.4f, 0, 0.1f}, far.ml = 0.5f;
        s.crumbs.push_back(far);
        CHECK(!s.findFor(*k[0], says::AskWhere::Food, -1, at), "knows of crumbs it has never seen");
        // sentences that claim something
        k[0]->e.mind.need[mind::N_FOOD] = 0;
        CHECK(!s.holds(*k[0], Claim::Hungry) && !s.truth(*k[0], Topic::Fly) && !s.truth(*k[0], Topic::Family, k[1]->e.id) && !s.holds(*k[0], Claim::SawSteal, k[2]->e.id), "says what is not so");
        k[0]->e.mind.need[mind::N_FOOD] = 0.8f;
        CHECK(s.holds(*k[0], Claim::Hungry) && s.holds(*k[0], Claim::SawSteal, k[1]->e.id), "may not say what is so");
        // everything they say to each other in five minutes is looked at: news, places and sources
        int news = 0, blind = 0, src = 0, wrong = 0, where = 0, lost = 0;
        s.onLine = [&](const Actor& a, const Actor&, const Line& l) {
            if (l.move == Move::News && l.about >= 0 && a.e.mind.trait[mind::DECEIT] < 0.6f) news++, blind += !s.knowing(a, l.arg, l.about);
            if (l.move == Move::Source && l.arg == says::Source::Saw) { src++; const Convo* q = s.convoOf(a.e.id); wrong += q && a.e.mind.trait[mind::DECEIT] < 0.6f && s.knowing(a, q->news, q->person) != 2; }
            if (l.move == Move::Where && a.e.mind.trait[mind::DECEIT] < 0.5f) { where++; if (const Convo* q = s.convoOf(a.e.id); q && !q->lied) { bool known = false; for (const Ken& e : a.ken) known |= length(e.at - q->spot) < 0.02f; lost += !known; } }
        };
        Tally u;
        for (int i = 0; i < 20; i++) { s.calm(); for (Actor* a : k) if (!a->e.dead) a->e.mind.emo[mind::ANGER] *= 0.2f, a->e.mind.need[mind::N_COMPANY] = 0.9f; run(s, 8, u); }
        printf("  news %d (%d without knowing), saw %d (%d did not), where %d (%d unseen)\n", news, blind, src, wrong, where, lost);
        CHECK(!blind && !wrong && !lost, "words that do not fit the facts");
    }
    if (on(14)) {  // everybody can die, and of more than one thing
        const char* how[] = {"beaten", "beaten on the head", "bled again and again", "stabbed", "sepsis", "dread", "age", "a little of everything"};
        for (int way = 0; way < 8; way++) {
            int dead = 0, left = 0, worst = 0;
            std::map<int, int> causes;
            for (int one = 0; one < 10; one++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(31 + one)), s.eye = {0, 0.34f, 0.46f};
                s.build(PIT);
                auto a = make(next++, 5200 + uint64_t(one) * 13, 20);
                a->place = mind::AT_PIT;
                Actor& v = s.spawn(std::move(a), {0, 0.001f, -0.1f}, 0);
                Tally u;
                run(s, 0.5f, u);
                int n = 0;
                for (; n < 260 && !v.e.dead; n++) {
                    Fx fx;
                    if (way == 0) s.hurt(v, {s.rng.range(-10, 10), s.rng.range(10, 60), 8}, s.rng.range(0.5f, 0.9f), fx);
                    else if (way == 1) s.hurt(v, {s.rng.range(-8, 8), 58, 8}, 0.7f, fx);
                    else if (way == 2) { v.e.blood = std::min(v.e.blood, 0.31f), v.e.gouge({s.rng.range(-15, 15), s.rng.range(5, 40), 8}, 3, true); if (v.dying > 0) for (Nick& k : v.e.nick) k.bleed = 0; }
                    else if (way == 3) v.e.slash({s.rng.range(-10, 10), s.rng.range(5, 60), 8}, {0, 0, 1}, {1, 0.3f, 0}, 7, 5);
                    else if (way == 4) { if (n % 4 == 0) v.e.germs = std::max(v.e.germs, 1.0f), v.e.night(mind::AT_PIT, 1, 0, 0, 0); }
                    else if (way == 5) v.e.mind.emo[mind::PANIC] = v.e.mind.emo[mind::DESPAIR] = 1, v.e.toil(60, 1, 0.5f);
                    else if (way == 6) v.e.age += 12 * 1.f * 10;
                    else { v.e.toll.worn = std::min(0.66f, v.e.toll.worn + 0.02f), v.e.toll.strain = 0.66f, v.e.germs = std::max(v.e.germs, 0.8f), v.e.blood = std::min(v.e.blood, 0.62f); }
                    run(s, 0.5f, u);
                }
                run(s, 22, u);
                dead += v.e.dead, left += !v.e.dead, worst = std::max(worst, n);
                for (int b = 0; b < 11; b++) if (v.e.toll.cause >> b & 1) causes[1 << b]++;
                if (v.e.dead) CHECK(v.e.toll.cause && v.a.pulse == 0 && v.e.mind.phys[mind::HEART] == 0, "dead, and its heart beats on (cause %d pulse %.2f)", v.e.toll.cause, v.a.pulse);
            }
            printf("  %s: %d of 10 dead, after %d at most; causes", how[way], dead, worst);
            for (auto& [b, n] : causes) printf(" %d:%d", b, n);
            printf("\n");
            CHECK(!left, "%s: %d live on whatever is done to them", how[way], left);
            if (way == 7) CHECK(causes.size() >= 3, "only one cause");
        }
        // a slap does not kill, and a healthy one does not run out of strength
        Eraser e;
        e.birth(1, 5, 0, 0.6f);
        for (int i = 0; i < 5; i++) e.shock({0, 58, 8}, 0.3f, false);
        for (int i = 0; i < 6000; i++) e.toil(1, 0.3f, 1);
        CHECK(e.doom() < 0.35f, "worn out by nothing: %.2f", e.doom());
        // rubber: a harder blow goes deeper, less than in proportion; and it heals
        const float d1 = Eraser(e).batter({0, 30, 8}, {0, 0, -1}, 0.02f, 5), d2 = Eraser(e).batter({0, 30, 8}, {0, 0, -1}, 0.08f, 5);
        CHECK(std::fabs(d2 / d1 - std::pow(4.f, 0.4f)) < 0.01f, "not Hertz: %.2f %.2f", d1, d2);
        e.batter({0, 30, 8}, {0, 0, -1}, 0.08f, 5);
        const float fresh = e.dent[0].depth;
        for (int i = 0; i < 6000; i++) e.bleed(0.01f);
        const float after = e.dent[0].depth;
        int days = 0;
        for (; days < 60 && e.dent[0].r > 0; days++) e.night(mind::AT_HOME, 0, 0.2f, 0, 1);
        printf("  dent %.1f mm, a minute later %.1f mm, gone after %d days\n", fresh, after, days);
        CHECK(fresh > 1 && after < 0.8f * fresh && after > 0.2f && days > 4 && days < 45, "a dent that does not behave");
    }
    if (on(16)) {  // a whole life in memory, and what it does
        using namespace mind;
        {   // room for a lifetime: 180 days with 360 events each, written and read back
            Annals n;
            Rng r(5);
            auto a0 = std::chrono::steady_clock::now();
            for (int d = 0; d < 200; d++) {
                for (int k = 0; k < 360; k++) {
                    Trace t;
                    t.at = uint32_t(d * 1000 + k * 2), t.what = uint8_t(1 + r.below(STIM_COUNT - 1)), t.who = r.below(40), t.whom = 7, t.valence = int8_t(r.range(-100, 100)), t.weight = uint8_t(r.range(18, 160)), t.place = uint8_t(r.below(96));
                    if (d == 3 && k == 5) t.weight = 255, t.valence = -100, t.what = S_CUT, t.who = 39;
                    n.note(t, appraisal(Stim(t.what)).cue);
                }
                n.night(0.5f);
            }
            const double fill = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count();
            a0 = std::chrono::steady_clock::now();
            int hits = 0;
            Reason why;
            why.born(1);
            for (int k = 0; k < 200; k++) hits += n.recall(200000, -1, 1 + k % 38, 0, why, 40) >= 0;
            const double each = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count() / 200;
            bool old = false;
            for (const Trace& t : n.log) old |= t.weight == 255 && t.day() == 3;
            arc::Writer w;
            w(n);
            Annals m;
            arc::Reader rd(w.out);
            rd(m);
            printf("annals: %u lived, %zu kept, %.0f ms for a life, recall %.3f ms, %d/200 found, %.2f MB, day 3 %s\n", n.lived, n.log.size(), fill, each, hits, double(w.out.size()) / 1048576, old ? "still there" : "GONE");
            CHECK(n.log.size() > 50000 && n.log.size() <= Annals::CAP, "%zu", n.log.size());
            CHECK(old && hits > 190 && each < 0.5, "a life is forgotten or takes too long to go through");
            CHECK(rd.ok && m.log.size() == n.log.size() && !memcmp(m.log.data(), n.log.data(), m.log.size() * sizeof(Trace)) && m.regard.size() == n.regard.size(), "not the same after loading");
        }
        // told at length: the listener afterwards knows what was said, and only that
        int tellings = 0, learnt = 0, wrong = 0, second = 0, moves[int(Move::Count)] = {}, flash[3] = {}, uttered = 0, lines = 0, windows = 0;
        std::set<uint64_t> shapes;
        std::map<uint64_t, int> often;
        std::set<std::array<int, 4>> exact;
        int chimes = 0, listeners = 0;
        size_t events = 0, people = 0;
        for (int round = 0; round < 6; round++) {
            Stage s;
            s.rng = Rng(900 + uint64_t(round)), s.tiles = &pool, s.nextId = &next, s.day = 9;
            if (round < 3) s.buildHome(2, false); else s.build(PIT);
            std::vector<int> ids;
            for (int i = 0; i < 6; i++) {
                auto a = make(next++, 4400 + uint64_t(round * 10 + i), 12);
                a->place = round < 3 ? mind::AT_HOME : mind::AT_PIT;
                ids.push_back(a->e.id), s.spawn(std::move(a), {-0.12f + 0.05f * float(i), round < 3 ? s.plan().level(0) : 0, round < 3 ? 0.02f : -0.2f}, 0);
            }
            for (auto& a : s.actors) {                                          // each has a past of its own
                Mind& m = a->e.mind;
                for (int id : ids) if (id != a->e.id) m.relation(id).like = s.rng.range(0.2f, 0.7f), m.relation(id).known = 0.6f;
                static const uint8_t WHAT[] = {S_CUT, S_ROBBED, S_TEAR, S_FRIEND_DEAD, S_STROKE, S_PRESSED, S_WON_FIGHT, S_RESCUED, S_FALL, S_FLY_PECK, S_THROWN, S_PUNCHED};
                for (int k = 0; k < 30; k++) {
                    Trace t;
                    t.what = WHAT[s.rng.below(int(std::size(WHAT)))], t.at = uint32_t(s.rng.below(8800)), t.who = s.rng.chance(0.6f) ? 20 + s.rng.below(9) : -1, t.whom = a->e.id;
                    t.valence = int8_t(t.what == S_STROKE || t.what == S_WON_FIGHT || t.what == S_RESCUED ? 80 : -80), t.weight = uint8_t(s.rng.range(120, 255)), t.place = uint8_t(s.rng.below(64));
                    m.annals.note(t, appraisal(Stim(t.what)).cue);
                }
            }
            std::map<int, std::vector<int>> talk;                               // by pair
            s.onLine = [&](const Actor& a, const Actor& o, const Line& l) { moves[int(l.move)]++, lines++, talk[std::min(a.e.id, o.e.id) * 1000 + std::max(a.e.id, o.e.id)].push_back(int(l.move) * 1024 + l.arg); };
            Tally u;
            run(s, 200, u);
            for (auto& [k, v] : talk) windows += v.size() > 3 ? int(v.size()) - 3 : 0;
            for (auto& [k, v] : talk) for (size_t i = 0; i + 4 <= v.size(); i++) {
                auto k_ = [&](size_t j) { return uint64_t(v[j] >> 10 == int(Move::Tale) ? 200 + (v[j] & 1023) : v[j] >> 10); };       // a story told in turns: every line of it is another
                const uint64_t w = k_(i) << 48 | k_(i + 1) << 32 | k_(i + 2) << 16 | k_(i + 3); shapes.insert(w), often[w]++, exact.insert({v[i], v[i + 1], v[i + 2], v[i + 3]}); }
            learnt += s.handed, chimes += s.chimes, listeners += s.listeners, second += s.lessons, tellings += moves[int(Move::PastEnd)] + moves[int(Move::PastFelt)];
            for (int k = 0; k < 3; k++) flash[k] += s.musings[k];
            for (int k = 0; k < int(Move::Count); k++) uttered += s.uttered[k];
            for (auto& a : s.actors) for (const Trace& t : a->e.mind.annals.log) if (t.src == Trace::Told) {      // against the one it was told by
                const Actor* o = s.find(t.from);
                bool ok = false;
                if (o) for (const Trace& q : o->e.mind.annals.log) ok |= q.what == t.what && q.at == t.at && (t.who < 0 || q.who == t.who) && (t.place == Trace::DARK || q.place == t.place);
                wrong += o && !ok;
            }
            for (auto& a : s.actors) events += a->e.mind.annals.lived - 30, people++;
        }
        printf("memory: %d lines, %d memories handed on (%d wrong), %d warnings, then/felt/at/end/lesson/taught/same/theirs %d/%d/%d/%d/%d/%d/%d/%d; came back by itself good/bad/wound %d/%d/%d, aloud %d; %.0f events each in 200 s; %zu different runs of four lines out of %d, %zu with what they are about; %d words from bystanders, %d things overheard\n", lines, learnt, wrong, second,
               moves[int(Move::AskThen)], moves[int(Move::PastFelt)], moves[int(Move::PastAt)], moves[int(Move::PastEnd)], moves[int(Move::Lesson)], moves[int(Move::Taught)], moves[int(Move::SameHere)], moves[int(Move::Theirs)], flash[0], flash[1], flash[2], uttered, double(events) / double(people), shapes.size(), windows, exact.size(), chimes, listeners);
        {   std::vector<std::pair<int, uint64_t>> top;
            for (auto& [k, n] : often) top.push_back({n, k});
            std::sort(top.rbegin(), top.rend());
            for (size_t i = 0; i < std::min<size_t>(top.size(), 8); i++) { printf("  x%d:", top[i].first); for (int b = 48; b >= 0; b -= 16) printf(" %s", (top[i].second >> b & 0xffff) >= 200 ? "Tale" : says::NAMES[top[i].second >> b & 0xffff]); printf("\n"); }
        }
        CHECK(learnt > 5 && wrong == 0, "%d handed on, %d wrong", learnt, wrong);
        CHECK(moves[int(Move::PastEnd)] > 2 && moves[int(Move::PastFelt)] > 2 && moves[int(Move::Lesson)] > 0, "not told in detail");
        CHECK(flash[0] > 5 && flash[1] + flash[2] > 5, "nothing ever comes back");
        CHECK(windows > 0 && shapes.size() * 100 > size_t(windows) * 75 && exact.size() * 100 > size_t(windows) * 86, "patterns: %zu, word for word %zu of %d", shapes.size(), exact.size(), windows);
    }
    if (on(18)) {  // wind and water: what brews, comes out; the room notices, each in its own way
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(23), s.eye = {0, 0.34f, 0.46f}, s.site = HOME;
        s.buildHome(1);
        std::vector<Actor*> k;
        for (int i = 0; i < 8; i++) { auto a = make(next++, 7300 + uint64_t(i) * 17, 24); a->place = mind::AT_HOME; k.push_back(&s.spawn(std::move(a), {-0.09f + 0.055f * float(i % 4), 0.001f, -0.03f + 0.06f * float(i / 4)}, 0)); }
        Tally t;
        run(s, 1, t);
        for (Actor* a : k) a->gas = 0.35f + 0.06f * float(a->e.id % 8), a->bladder = 0.2f;
        float hop = 0;
        size_t clouds = 0;
        int kinds = 0;
        for (int i = 0; i < 90 || (i < 300 && !s.noses); i++) {      // whether somebody stands in it is chance
            run(s, 1, t);
            if (i >= 90) for (Actor* a : k) a->gas = std::max(a->gas, 0.4f);
            for (Actor* a : k) if (a->windT > 0) hop = std::max(hop, s.phys.bodies[size_t(a->body)].v.y);
            clouds = std::max(clouds, s.fluids.puffs.size());
        }
        int n = 0;
        for (int w : s.winds) n += w, kinds += w > 0;
        printf("wind: %d in 90 s (plain %d, long %d, squeaking %d, silent %d), %d noses found one, blamed on others %d, up to %zu clouds, water %d times\n", n, s.winds[0], s.winds[1], s.winds[2], s.winds[3], s.noses, s.denied, clouds, s.happened[Happening::Pee]);
        CHECK(n >= 1 && n <= 40 && kinds >= 1, "too little or too much wind: %d of %d kinds", n, kinds);
        CHECK(s.noses >= 1, "nobody smells anything: %d", s.noses);
        CHECK(clouds >= 3, "nothing to be seen of it");
        // gas thins as it spreads, and is never stronger further away
        Stage::Whiff w{{0, 0, 0}, 1, 0.5f, 1, 1, true};
        CHECK(s.smellAt(w, {0.02f, 0, 0}) > s.smellAt(w, {0.08f, 0, 0}), "it smells more at a distance");
        const float near0 = s.smellAt(w, {0, 0, 0}), far0 = s.smellAt(w, {0.10f, 0, 0});
        w.t = 4;
        CHECK(s.smellAt(w, {0, 0, 0}) < near0 && s.smellAt(w, {0.10f, 0, 0}) > far0, "it does not spread");
        // a full bladder and a fright
        Actor& a = *k[0];
        a.will.drop(), a.bladder = 0.95f, a.e.mind.trait[mind::COWARD] = 0.95f;
        const int before = s.puddles;
        for (int i = 0; i < 40 && s.puddles == before; i++) a.e.mind.emo[mind::PANIC] = 1, run(s, 0.25f, t);
        CHECK(s.puddles > before, "it holds its water whatever happens");
        run(s, 4.5f, t);
        CHECK(a.bladder < 0.75f, "it is as full as before: %.2f", a.bladder);
        // and in peace it goes and does it by itself
        for (Actor* x : k) x->bladder = 0.8f;
        const int was = s.happened[Happening::Pee];
        run(s, 40, t);
        printf("  water: %d went of their own accord\n", s.happened[Happening::Pee] - was);
        CHECK(s.happened[Happening::Pee] - was >= 3, "only %d went", s.happened[Happening::Pee] - was);
    }
    if (on(19)) {  // illness: incubates, breaks out, is overcome or not; jumps over on every one of its ways; and what is done against it
        using namespace plague;
        int over = 0, slow = 0, twice = 0;
        float peak[2] = {}, felt0 = 0;
        for (int i = 0; i < 40; i++) {                              // the course in a strong body and in a weak one
            Rng r(uint64_t(900 + i));
            for (int w = 0; w < 2; w++) {
                Health h;
                const int g = i % GERMS;
                const float s = w ? r.range(0.10f, 0.22f) : r.range(0.75f, 1.05f);
                while (!h.expose(g, 2, s, r)) {}
                felt0 = std::max(felt0, h.sickness());
                float top = 0;
                for (int d = 0; d < 240; d++) h.live(0.1f, s), top = std::max(top, h.load[size_t(g)]);
                peak[w] += top / 40;
                if (!w) { over += !h.any(); int n = 0; for (int k = 0; k < 20; k++) n += h.expose(g, 0.5f, s, r); twice += n; } else slow += h.any() || h.peril() > 0.4f;
            }
        }
        printf("illness: overcome in 24 days by %d of 40 strong ones and %d of 40 weak ones, peak %.2f / %.2f, caught again %d times out of 800\n", over, 40 - slow, peak[0], peak[1], twice);
        CHECK(felt0 < 0.01f, "it is ill the moment it is infected");
        CHECK(over >= 30 && slow > 40 - over && peak[1] > peak[0], "strong and weak fare alike");
        CHECK(twice < 60, "no immunity: %d", twice);
        // the same room, the same patient: as it is; windows and door open, and the patient kept apart
        int hit[3] = {}, tried[3] = {}, reacts = 0, all[GERMS] = {};
        for (int rep = 0; rep < 4; rep++) for (int mode = 0; mode < 3; mode++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(61 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = HOME;
            s.buildHome(1);
            std::vector<Actor*> k;
            for (int i = 0; i < 7; i++) { auto a = make(next++, 7700 + uint64_t(i + rep * 9) * 17, 24); a->place = mind::AT_HOME; a->e.health = {}; k.push_back(&s.spawn(std::move(a), {mode == 2 && i == 0 ? 0.13f : -0.10f + 0.045f * float(i % 4), 0.001f, -0.03f + 0.05f * float(i / 4)}, 0)); }
            const int g = rep % 2 ? int(Blaze) : int(Sniffle);
            k[0]->e.health.load[size_t(g)] = 0.8f;
            Tally t;
            Fx fx;
            if (mode) s.cages[0].window = s.cages[0].door = true;
            for (int i = 0; i < 70; i++) { k[0]->e.health.load[size_t(g)] = 0.8f; run(s, 1, t); if (mode == 2) s.putAt(*k[0], {0.16f, s.foot(*k[0]).y, 0.02f}, 0), k[0]->will.drop(); }
            for (int i = 1; i < 7; i++) hit[mode] += k[size_t(i)]->e.health.any(), tried[mode]++;
            for (int q = 0; q < GERMS; q++) all[q] += s.caught_[q];
            reacts += s.shuns_ + s.avoided_ + s.nursings_ + s.washed_;
        }
        printf("  caught in 70 s: closed room %d of %d, windows open %d, open and kept apart %d; kept away, nursed or washed hands %d times\n", hit[0], tried[0], hit[1], hit[2], reacts);
        CHECK(hit[0] >= 3 && hit[1] < hit[0] && hit[2] < hit[0], "isolation and air do not help: %d %d %d", hit[0], hit[1], hit[2]);
        CHECK(reacts > 6, "nobody does anything about it: %d", reacts);
        // blood into a wound, dirty food, a fly, a sleeve
        int ways[4] = {};
        for (int i = 0; i < 60; i++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(300 + i)), s.site = PIT;
            s.build(PIT);
            auto a = make(next++, 100 + uint64_t(i), 24); a->place = mind::AT_PIT, a->e.health = {};
            Actor& x = s.spawn(std::move(a), {0, 0.001f, 0.02f}, 0);
            s.foul(s.foot(x), Gripe, 1);
            Crumbs c{s.foot(x), 0.3f, false, 0, -1};
            for (const Stage::Taint& q : s.taints_) if (len2(q.p - c.p) < sq(0.03f)) s.dose(x, q.germ, 0.6f * q.s * kind(q.germ).food);
            ways[0] += x.e.health.any();
        }
        printf("  ate where somebody had been sick: %d of 60 caught it\n", ways[0]);
        CHECK(ways[0] > 10 && ways[0] < 58, "food");
        // in the end it kills, if nobody does anything for long enough
        Eraser e;
        e.birth(next++, 4242, 0, 0.6f), e.mind.phys[mind::IMMUNITY] = 0.05f, e.fedDays = 0, e.health.load[Blaze] = 0.5f;
        int days = 0;
        for (; days < 60 && !e.dead && e.doom() < 1; days++) e.health.live(1, 0.08f), e.toilNight(0.2f, false), e.mind.phys[mind::INFECTION] = 0.85f * e.health.sickness();
        printf("  left alone, a weak one is dead after %d days\n", days);
        CHECK(days > 2 && days < 60, "days %d", days);
    }
    if (on(20)) {  // ten of them in a carton for four minutes: they do things together, everybody gets his turn, and what is said there counts
        using namespace mind;
        int kinds = 0, beats = 0, joined = 0, named = 0, handed = 0, scenes = 0, misread = 0;
        std::set<int> acts, miens;
        for (int rep = 0; rep < 3; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(812 + rep)), s.eye = {0, 0.5f, 0.6f}, s.site = FACTORY;
            s.build(FACTORY);
            s.boxAt = {0.3f, 0.001f, 0.05f}, s.boxFront = {0.3f, 0, 0.12f}, s.boxR = 0.075f;
            for (int i = 0; i < 8; i++) { auto a = make(next++, 5100 + uint64_t(i + rep * 11) * 13, 24); a->place = mind::AT_BOX, a->slot = i; s.spawn(std::move(a), {0.21f + 0.036f * float(i % 5), 0.001f, 0.03f + 0.03f * float(i / 5)}, 0); }
            for (auto& a : s.actors) for (Stim k : {S_RESCUED, S_THROWN, S_STROKE, S_WON_FIGHT}) s.feel(*a, k, 1, -1, {});
            Tally t;
            std::set<int> busy;
            for (int i = 0; i < 600; i++) {
                run(s, 0.2f, t);
                for (auto& a : s.actors) { if (a->order.left > 0) acts.insert(int(a->order.act)); if (a->wearT > 0) miens.insert(int(a->wear)); }
                for (int id : s.ring_.ids) busy.insert(id);
                s.boxLid = rep == 2 && i > 400 ? std::min(0.8f, 0.01f * float(i - 400)) : 0;
            }
            for (int k = 0; k < int(Ringing::Count); k++) scenes += s.rings_[k], kinds |= s.rings_[k] ? 1 << k : 0;
            beats += s.ringBeats_, joined += int(busy.size()), named += s.named_, handed += s.handed, misread += s.misread_;
        }
        printf("carton: %d scenes of %d kinds, %d parts played by %d of 24, %d gestures, %d faces, %d names learnt, %d memories passed on\n", scenes, __builtin_popcount(unsigned(kinds)), beats, joined, int(acts.size()), int(miens.size()), named, handed);
        CHECK(scenes > 24 && __builtin_popcount(unsigned(kinds)) >= 12 && beats > 300, "nothing is done together");
        CHECK(joined >= 20 && acts.size() >= 45 && miens.size() >= 20, "always the same");
        CHECK(misread == 0, "%d times a line that does not exist", misread);
        CHECK(named > 10 && handed > 3, "words without effect: %d names, %d memories", named, handed);
    }
    if (on(21)) {  // groups of every sort find themselves, choose a head, and do things together that have consequences
        using namespace mind;
        int found[Crew::KINDS] = {}, doings[Crew::DOINGS] = {}, beats = 0, crowns = 0, real = 0;
        std::set<int> kinds;
        for (int rep = 0; rep < 12; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2100 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = rep % 2 ? PIT : HOME;
            if (rep % 2) s.build(PIT); else s.buildHome(2, false);
            std::vector<Actor*> k;
            for (int i = 0; i < 6; i++) {
                auto a = make(next++, 9100 + uint64_t(i + rep * 11) * 29, 24);
                a->place = rep % 2 ? mind::AT_PIT : mind::AT_HOME, a->e.health = {}, a->purse = {0.6f, 0.4f};
                Mind& m = a->e.mind;
                m.trait[mind::SOCIAL] = std::max(m.trait[mind::SOCIAL], 0.55f), m.trait[mind::TEMPER] *= 0.7f;
                if (i == 0) { const int w = rep / 2; m.trait[SOCIAL] = 0.9f; if (w == 1) m.trait[EMPATHY] = m.trait[LOYAL] = 0.95f; if (w == 2) m.trait[SUPERSTITIOUS] = m.trait[TALKATIVE] = 0.98f; if (w == 3) m.trait[DOMINANT] = m.trait[TEMPER] = m.trait[BRAVADO] = 0.97f; }
                k.push_back(&s.spawn(std::move(a), {-0.10f + 0.045f * float(i % 4), 0.001f, -0.02f + 0.05f * float(i / 4)}, 0));
            }
            for (Actor* a : k) for (Actor* b : k) if (a != b) { Relation& r = a->e.mind.relation(b->e.id); r.like = 0.35f, r.known = 0.5f, r.bond = 0.15f; }
            k[0]->gang = k[0]->e.id;
            for (int i = 1; i < 5; i++) k[size_t(i)]->gang = k[0]->e.id;
            Tally t;
            run(s, 150, t);
            for (int i = 0; i < Crew::KINDS; i++) found[i] += s.founded_[i];
            for (int i = 0; i < Crew::DOINGS; i++) doings[i] += s.doings_[i];
            beats += s.crewBeats_, crowns += s.crowns_, real += s.meals_ + s.offered_ + s.oaths_ + s.extorted_ + s.honoured_ + s.joined_ + s.marches_ + s.scolded_ + s.expelled_;
        }
        int sorts = 0, n = 0;
        for (int d : doings) sorts += d > 0, n += d;
        printf("groups: %d herds %d families %d faiths %d gangs; %d activities of %d sorts, %d parts played, %d new heads, %d real consequences\n", found[0], found[1], found[2], found[3], n, sorts, beats, crowns, real);
        CHECK(found[1] && found[2] && found[3] && found[0] + found[1] + found[2] + found[3] >= 8, "not every sort of group comes about");
        CHECK(n >= 24 && sorts >= 9 && beats >= 3 * n && real > 25, "groups do nothing");
        Stage s;                                                   // the head dies: somebody else takes over
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.site = PIT;
        s.build(PIT);
        std::vector<Actor*> k;
        for (int i = 0; i < 4; i++) { auto a = make(next++, 60 + uint64_t(i), 24); a->place = mind::AT_PIT, k.push_back(&s.spawn(std::move(a), {-0.05f + 0.04f * float(i), 0.001f, 0.03f}, 0)); }
        for (Actor* a : k) a->gang = k[0]->e.id;
        Tally t;
        run(s, 2, t);
        Fx fx;
        s.kill(*k[0], fx), run(s, 3, t);
        CHECK(s.crews.size() == 1 && s.crews[0].lead != k[0]->e.id && k[1]->gang == s.crews[0].lead && k[2]->gang == s.crews[0].lead, "the group has no head any more");
    }
    if (on(22)) {  // one lies there bleeding: somebody gives orders, the others take their part, and it does him good
        using namespace mind;
        int musters = 0, orders = 0, done = 0, tasks = 0, no = 0, saved = 0, alone = 0, learned = 0;
        std::set<int> sorts;
        int given[Team::TASKS] = {}, did[Team::TASKS] = {};
        float left[2] = {};
        for (int rep = 0; rep < 12; rep++) for (int with = 0; with < 2; with++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2200 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT;
            s.build(PIT);
            std::vector<Actor*> k;
            for (int i = 0; i < (with ? 6 : 1); i++) { auto a = make(next++, 9900 + uint64_t(i + rep * 11) * 31, 24); a->place = mind::AT_PIT, a->e.health = {}, a->purse = {0.3f, 0.2f}; k.push_back(&s.spawn(std::move(a), {-0.06f + 0.05f * float(i % 3), 0.001f, 0.02f + 0.06f * float(i / 3)}, 0)); }
            for (Actor* a : k) for (Actor* b : k) if (a != b) { Relation& r = a->e.mind.relation(b->e.id); r.like = 0.3f, r.known = 0.5f; }
            Actor& v = *k[0];
            for (Limb& l : v.e.arm) l.cut = 0.3f, l.bleed = 0.7f, l.days = 0;              // he cannot help himself
            v.e.slash({0, 58, 8}, {0, 0, 1}, {1, 0.3f, 0}, 9, 9), s.refit(v);
            Tally t;
            run(s, 30, t);
            (with ? saved : alone) += !v.e.dead, left[with] += v.e.blood / 12;
            musters += s.musters_, no += s.refusals_;
            for (int i = 0; i < Team::TASKS; i++) { orders += s.orders_[i], done += s.tasksDone_[i], given[i] += s.orders_[i], did[i] += s.tasksDone_[i]; if (s.orders_[i]) sorts.insert(i); }
            for (Actor* a : k) learned += a->drill > 0;
        }
        tasks = int(sorts.size());
        for (int i = 0; i < Team::TASKS; i++) printf("  task %d: %d given, %d done\n", i, given[i], did[i]);
        printf("in need: %d calls to order, %d tasks given of %d sorts, %d done, %d refused; %d have learned from it; blood left %.2f with them, %.2f alone; alive %d / %d of 12\n", musters, orders, tasks, done, no, learned, left[1], left[0], saved, alone);
        CHECK(musters >= 8 && orders >= 20 && tasks >= 4 && done * 20 >= (orders - no) * 11 && no * 2 < orders, "nobody takes charge");
        CHECK(left[1] > left[0] && saved >= alone, "it does him no good");
        CHECK(learned > 12, "nobody learns to work together");
    }
    if (on(23)) {  // ground of one's own: chosen, marked where one can see it, held against strangers, open to friends, lost and won back
        using namespace mind;
        int staked = 0, marked = 0, trespass = 0, left = 0, evict = 0, guests = 0, lost = 0, retake = 0, gifts = 0;
        float line = 0, wiped = 0;
        for (int rep = 0; rep < 8; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2300 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = rep % 2 ? PIT : HOME;
            if (rep % 2) s.build(PIT); else s.buildHome(2, false);
            std::vector<Actor*> k;
            for (int i = 0; i < 5; i++) { auto a = make(next++, 8800 + uint64_t(i + rep * 11) * 23, 24); a->place = rep % 2 ? mind::AT_PIT : mind::AT_HOME, a->e.health = {}, a->purse = {0.3f, 0.2f}; k.push_back(&s.spawn(std::move(a), {-0.09f + 0.06f * float(i % 3), 0.001f, -0.02f + 0.06f * float(i / 3)}, 0)); }
            Tally t;
            run(s, 110, t);
            Actor* owner = nullptr;
            for (Actor* a : k) if (a->turf.on && !a->e.dead) staked++, owner = a;
            if (bool sheet = false; owner) {
                vec2 on;
                for (const Patch& q : s.fluids.patches) sheet |= q.n.y > 0.7f && q.at(owner->turf.at + vec3{0.03f, 0, 0}, 0.012f, on);
                if (!sheet) continue;
                s.border(owner->turf.at, 1), line = std::max(line, s.borderLeft(owner->turf.at));
                for (size_t i = 0; i < s.fluids.patches.size(); i++) if (s.fluids.patches[i].n.y > 0.7f) for (int y = -6; y <= 6; y++) for (int x = -6; x < 6; x++) {      // short strokes, right up to the edges
                    vec2 p, q;
                    if (s.fluids.patches[i].at(owner->turf.at + vec3{0.02f * float(x), 0, 0.02f * float(y)}, 0.012f, p) && s.fluids.patches[i].at(owner->turf.at + vec3{0.02f * float(x + 1), 0, 0.02f * float(y)}, 0.012f, q)) for (int c = 0; c < 4; c++) s.fluids.wipe(int(i), p, q, 0.034f, 1, 1);
                }
                wiped = std::max(wiped, s.borderLeft(owner->turf.at) - 0.f);
                // a friend, and then somebody it does not know, step on it
                for (int who = 0; who < 2; who++) {
                    Actor* o = nullptr;
                    for (Actor* a : k) if (a != owner && !a->e.dead) { o = a; if (who == 0) break; }
                    if (!o) continue;
                    Relation& r = owner->e.mind.relation(o->e.id);
                    r.like = who ? -0.1f : 0.8f, r.bond = who ? 0 : 0.7f, owner->warnT = 0, owner->greeted = -1, owner->gang = o->gang = -1;
                    for (int i = 0; i < 14; i++) { if (i < 4) s.putAt(*o, owner->turf.at + vec3{0.036f, 0, 0}, 0), s.putAt(*owner, owner->turf.at - vec3{0.012f, 0, 0}, 1.57f), o->will.drop(), owner->will.drop(), owner->warnT = std::min(owner->warnT, 1.f); run(s, 1, t); if (!owner->turf.on) break; }
                    if (!owner->turf.on) break;
                }
            }
            marked += s.marked_, trespass += s.trespasses_, left += s.left_, evict += s.evictions_, guests += s.guests_, lost += s.lostTurf, retake += s.retakes_, gifts += s.presents_;
        }
        printf("ground: %d hold some, marked %d times (line %.2f, after a cloth %.2f), %d warnings, %d left, %d thrown out, %d guests bidden in, %d presents, lost %d, %d tried to get it back\n", staked, marked, line, wiped, trespass, left, evict, guests, gifts, lost, retake);
        CHECK(staked >= 8 && marked >= 8, "nobody has ground of its own");
        CHECK(line > 0.12f && wiped < 0.7f * line, "the border cannot be seen, or not be wiped away");
        CHECK(trespass >= 4 && left + evict + lost >= 3 && guests >= 2, "it means nothing");
        // taken by a stronger one, and won back with friends
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(9), s.site = PIT;
        s.build(PIT);
        std::vector<Actor*> k;
        for (int i = 0; i < 2; i++) { auto a = make(next++, 70 + uint64_t(i), 24); a->place = mind::AT_PIT; k.push_back(&s.spawn(std::move(a), {-0.03f + 0.07f * float(i), 0.001f, 0.03f}, 0)); }
        Fx fx;
        k[0]->turf = {true, s.foot(*k[0]), 0, false, {}, PIT};
        s.ousted(*k[0], k[1], fx);
        CHECK(!k[0]->turf.on && k[1]->turf.on && k[0]->lost.on, "ousted, and nothing has changed");
        k[0]->e.mind.trait[mind::GRUDGE] = k[0]->e.mind.trait[mind::STUBBORN] = 1, k[0]->e.mind.trait[mind::COWARD] = 0, k[1]->e.mind.trait[mind::COWARD] = 1, k[0]->lost.t = 1;
        Tally t;
        run(s, 60, t);
        CHECK(s.retakes_ > 0, "it puts up with that");
    }
    if (on(24)) {  // a friend in the hand; and cloth that belongs to nobody, or to somebody else
        using namespace mind;
        int went = 0, ways[5] = {}, tugs = 0, back = 0, calm = 0, freed = 0;
        for (int rep = 0; rep < 14; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2400 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT;
            s.build(PIT);
            std::vector<Actor*> k;
            for (int i = 0; i < 4; i++) { auto a = make(next++, 7700 + uint64_t(i + rep * 11) * 37, 24); a->place = mind::AT_PIT, a->e.health = {}; k.push_back(&s.spawn(std::move(a), {-0.05f + 0.05f * float(i % 3), 0.001f, 0.02f + 0.06f * float(i / 3)}, 0)); }
            Actor& v = *k[0];
            for (int i = 1; i < 4; i++) { Relation& r = k[size_t(i)]->e.mind.relation(v.e.id); r.like = 0.8f, r.bond = 0.75f, r.known = 1, r.trust.tie = Tie::Best; }
            Hand h;
            Tally t;
            const bool gentle = rep >= 11;                         // stroked, not hurt: nobody has any business there
            h.there = true, h.p = s.foot(v) + vec3{0, gentle ? 0.09f : 0.075f, 0}, h.holding = v.e.id;
            v.held = true, s.phys.bodies[size_t(v.body)].held = true, s.phys.bodies[size_t(v.body)].target = h.p, s.phys.bodies[size_t(v.body)].holdForce = 4;
            for (int i = 0; i < 24; i++) { if (gentle) v.e.mind.emo[mind::FEAR] = v.e.mind.emo[mind::PANIC] = 0; else v.e.mind.emo[mind::PANIC] = 0.8f, v.e.mind.emo[mind::FEAR] = 0.8f; run(s, 0.5f, t, h); }
            freed += v.wriggle > 0.3f;
            v.held = false, s.phys.bodies[size_t(v.body)].held = false;
            run(s, 10, t);
            int n = 0;
            for (int i = 0; i < 5; i++) n += s.saves_[i], ways[i] += gentle ? 0 : s.saves_[i];
            (gentle ? calm : went) += n, tugs += s.tugs_, back += s.reunited_;
        }
        printf("in the hand: %d went for a friend (after him %d, begged %d, offered itself %d, wept %d, called others %d), %d tugs, %d helped loose, %d reunions; when stroked %d\n", went, ways[0], ways[1], ways[2], ways[3], ways[4], tugs, freed, back, calm);
        CHECK(went >= 20 && (ways[0] > 0) + (ways[1] > 0) + (ways[2] > 0) + (ways[3] > 0) + (ways[4] > 0) >= 3, "nobody cares, or all do the same");
        CHECK(back >= 6 && calm == 0 && tugs > 0, "no reunion, or they are afraid of a gentle hand");
        int dressed = 0, bound = 0, padded = 0, robbed = 0, ill = 0;
        for (int rep = 0; rep < 16 || (rep < 48 && !(dressed >= 2 && bound >= 4 && padded >= 1 && robbed >= 1)); rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2500 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT;
            s.build(PIT);
            std::vector<Actor*> k;
            for (int i = 0; i < 3; i++) { auto a = make(next++, 6600 + uint64_t(i + rep * 11) * 41, 24); a->place = mind::AT_PIT, a->e.health = {}; k.push_back(&s.spawn(std::move(a), {-0.05f + 0.05f * float(i), 0.001f, 0.02f}, 0)); }
            Fx fx;
            Tally t;
            Actor& a = *k[0];
            if (rep % 4 != 3) { if (Loose* l = s.strip(*k[1], fx, false)) l->owner = -1, l->s.germs[plague::Spot] = 0.9f; }
            if (rep % 4 == 1) a.e.sleeve.pattern = -1, s.refit(a);
            if (rep % 4 >= 2) a.e.sleeve.pattern = -1, a.e.gouge({0, 40, 8}, 5, true), s.refit(a);
            if (rep % 4 == 0) a.e.mind.trait[mind::GREED] = 1, a.e.mind.trait[mind::COWARD] = 0.9f;
            run(s, 40, t);
            for (Actor* q : k) bound += q->e.band[0].on(), ill += q->e.health.skin[plague::Spot] > 0.02f || q->e.health.load[plague::Spot] > 0;
            dressed += rep % 4 == 1 && (!a.e.naked() || !k[1]->e.naked()), padded += s.padded_ + s.swapped_, robbed += s.robbedFor_;
        }
        printf("cloth: %d of 4 naked ones have dressed, %d bandages, %d put on better or thicker things, %d took from another's back, %d caught something from it\n", dressed, bound, padded, robbed, ill);
        CHECK(dressed >= 2 && bound >= 4 && padded >= 1 && robbed >= 1, "cloth is of no use to them");
    }
    if (on(25)) {  // pain is as loud as it is, sounds like what it is, runs out of voice; fear climbs, holds fast, breaks out and ebbs
        using namespace mind;
        float loud[6] = {};
        std::set<int> kinds, voices[6];
        int quiet = 0, n = 0;
        const float force[6] = {0.12f, 0.25f, 0.45f, 0.65f, 0.85f, 1.0f};
        const std::pair<Stim, Part> way[] = {{S_PUNCHED, P_FACE}, {S_PUNCHED, P_BELLY}, {S_CUT, P_CHEST}, {S_SQUEEZE, P_CHEST}, {S_TEAR, P_LEFT}, {S_PART_LOST, P_ARM_L}, {S_STABBED, P_EYES}, {S_FLY_PECK, P_CHEST}};
        int per[8] = {}, late = 0, hoarse = 0, choke = 0;
        for (int rep = 0; rep < 6; rep++) for (int f = 0; f < 6; f++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2550 + rep * 7 + f)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT;
            s.build(PIT);
            Tally t;
            for (int i = 0; i < 8; i++) { auto a = make(next++, 5500 + uint64_t(i + rep * 13) * 31, 24); a->place = AT_PIT, a->e.health = {}; s.spawn(std::move(a), {-0.12f + 0.08f * float(i % 4), 0.001f, -0.03f + 0.09f * float(i / 4)}, 0); }
            run(s, 0.3f, t);
            for (int i = 0; i < 8; i++) { Actor& a = *s.actors[size_t(i)]; a.agony = {}, a.speaking = 0; s.feel(a, way[i].first, force[f], -1, s.shoulder(a), way[i].second); }
            for (int k = 0; k < 24; k++) { run(s, 0.05f, t); for (int i = 0; i < 8; i++) if (Actor& a = *s.actors[size_t(i)]; a.agony.force > 0 && !a.e.dead) { loud[f] += a.agony.force, n++, voices[f].insert(int(a.sound)), per[i]++; a.agony.force = 0; } }
            quiet += f == 0 ? 1 : 0;
            for (int k = 0; k < 16; k++) if (s.aches_[k]) kinds.insert(k);
            run(s, 4, t);
            for (auto& a : s.actors) late += a->agony.step > 0;
            choke += s.aches_[says::Pain::Choke];
            if (f == 5) {                                          // again and again: the voice goes
                Actor& a = *s.actors[0];
                for (int k = 0; k < 14 && !a.e.dead; k++) s.feel(a, S_TEAR, 1, -1, s.shoulder(a), P_CHEST), a.e.mind.pain = {}, run(s, 1.5f, t);
                hoarse += a.agony.hoarse > 0.5f;
                Actor& b = *s.actors[1];                          // held tight for a few seconds: no air, and then a gasp
                for (int k = 0; k < 8; k++) s.feel(b, S_SQUEEZE, 0.9f, -1, s.shoulder(b), P_CHEST), b.e.mind.pain = {}, run(s, 0.4f, t);
                run(s, 2, t), choke += s.aches_[says::Pain::Choke];
            }
        }
        printf("pain: loudness %.2f %.2f %.2f %.2f %.2f %.2f; %d kinds of it; %d cried out a second time; %d of 6 hoarse; %d fought for air\n", loud[0] / 48, loud[1] / 48, loud[2] / 48, loud[3] / 48, loud[4] / 48, loud[5] / 48, int(kinds.size()), late, hoarse, choke);
        CHECK(loud[5] > 1.6f * loud[1] && loud[3] > loud[1] && loud[1] > loud[0], "a scratch sounds like the end of the world");
        CHECK(kinds.size() >= 8 && late > 60 && hoarse >= 3 && choke > 0, "it all sounds the same");
        int froze = 0, broke = 0, ebbed = 0, seen[8] = {}, order = 0;
        for (int rep = 0; rep < 6; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2590 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT;
            s.build(PIT);
            Tally t;
            for (int i = 0; i < 4; i++) { auto a = make(next++, 5900 + uint64_t(i + rep * 13) * 31, 24); a->place = AT_PIT, a->e.health = {}; s.spawn(std::move(a), {-0.09f + 0.06f * float(i), 0.001f, 0.02f}, 0); }
            std::vector<int> top(4, 0);
            for (int k = 0; k < 70; k++) {
                const float f = k < 40 ? 0.025f * float(k) : 0;    // comes nearer, stays, goes
                for (int i = 0; i < 4; i++) { Actor& a = *s.actors[size_t(i)]; if (k < 40) a.e.mind.emo[FEAR] = std::max(a.e.mind.emo[FEAR], f), a.e.mind.emo[PANIC] = std::max(a.e.mind.emo[PANIC], f - 0.35f); else a.e.mind.emo[FEAR] *= 0.6f, a.e.mind.emo[PANIC] *= 0.5f; if (a.agony.stage > top[size_t(i)]) order += a.agony.stage == top[size_t(i)] + 1, top[size_t(i)] = a.agony.stage; }
                run(s, 0.5f, t);
            }
            froze += s.froze_, broke += s.broke_, ebbed += s.ebbed_;
            for (int i = 0; i < 8; i++) seen[i] += s.dreads_[i];
        }
        printf("fear: uneasy %d, frozen %d, rising %d, broke out %d, begged %d, after it %d, laughed %d; %d over it; %d steps one after the other\n", seen[0], seen[1], seen[2], seen[3], seen[4], seen[5], seen[6], ebbed, order);
        CHECK(seen[0] >= 12 && seen[2] >= 12 && broke >= 8 && froze >= 2 && ebbed >= 12 && order >= 40, "fear has no steps");
    }
    if (on(26)) {  // what goes on around it is understood and answered, each thing in its own way; and rubber has room to move
        using namespace mind;
        int kinds = 0, total = 0, per[size_t(Notice::Count)] = {};
        std::set<int> acts;
        float longest = 0, shortest = 9, twist = 0, bend = 0;
        for (int rep = 0; rep < 8; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2650 + rep)), s.eye = {0, 0.34f, 0.46f}, s.site = rep % 2 ? PIT : HOME;
            if (rep % 2) s.build(PIT); else s.buildHome(2, false);
            std::vector<Actor*> k;
            for (int i = 0; i < 6; i++) { auto a = make(next++, 5300 + uint64_t(i + rep * 11) * 31, 24); a->place = rep % 2 ? AT_PIT : AT_HOME, a->e.health = {}, a->purse = {0.3f, 0.2f}; k.push_back(&s.spawn(std::move(a), {-0.10f + 0.06f * float(i % 3), 0.001f, -0.02f + 0.07f * float(i / 3)}, 0)); }
            for (Actor* a : k) for (Actor* b : k) if (a != b) a->e.mind.relation(b->e.id).like = (a->e.id + b->e.id) % 3 ? 0.4f : -0.8f, a->e.mind.relation(b->e.id).bond = (a->e.id + b->e.id) % 3 ? 0.5f : 0;
            s.put(Thing::Ball, {0, 0.02f, 0.03f}), s.put(Thing::Blade, {0.06f, 0.02f, 0.05f});
            Tally t;
            Hand h;
            for (int step = 0; step < 90; step++) {
                const float u = float(step) / 90;
                h = {}, h.there = step % 12 > 3, h.tool = step / 12 % 5, h.p = {0.16f * std::sin(u * 40), 0.12f, 0.06f * std::cos(u * 31)}, h.v = {0.3f * std::cos(u * 40), 0, 0.1f};
                if (step == 20) s.happen(Happening::Bang, -1, {0, 0.03f, 0});
                if (step == 30) s.happen(Happening::Fall, k[1]->e.id, s.foot(*k[1]));
                if (step == 40) s.happen(Happening::Vomit, k[2]->e.id, s.foot(*k[2]));
                if (step == 50) s.stainAround({0, 0.001f, 0.03f}, 0.08f, 24, k[2]->e.id);
                if (step == 55) { Fx fx; s.kill(*k[5], fx); }
                if (step == 14) s.coughs(*k[3], true, *std::make_unique<Fx>());
                if (step == 5) k[0]->e.mind.trust = k[4]->e.mind.trust = 0.9f, k[0]->e.mind.belief[B_HAND_KIND] = k[4]->e.mind.belief[B_HAND_KIND] = 0.9f;
                if (step == 16) k[4]->will.nap = 20;
                if (step == 25) s.dress(*k[2], k[2]->e.sleeve, *std::make_unique<Fx>()), k[2]->dressT = 12;
                if (step == 35) for (Actor* a : k) a->e.mind.phys[WARMTH] = 0.95f, a->e.mind.need[N_FOOD] = 0.8f;
                if (step == 50) for (Actor* a : k) a->order = {Act::Stretch, s.shoulder(*a), 1.2f, 2, {}, false};
                if (step == 36) k[1]->order = {Act::Eat, s.shoulder(*k[1]), 1.2f, 3, {}, false};
                if (step > 60) s.dark = 0.8f;
                if (step == 70) for (Actor* a : k) a->e.mind.phys[WARMTH] = 0.1f, a->e.mind.need[N_FOOD] = 0.8f;
                run(s, 0.8f, t, h);
                for (Actor* a : k) if (!a->e.dead && !a->lying) longest = std::max(longest, a->g.pose0.x), shortest = std::min(shortest, a->g.pose0.x), twist = std::max(twist, std::fabs(a->g.pose0.w)), bend = std::max(bend, std::hypot(a->g.pose0.y, a->g.pose0.z));
            }
            for (int i = 0; i < int(Notice::Count); i++) per[i] += s.notices[i], total += s.notices[i];
            for (int i = 0; i < int(Act::Count); i++) if (t.acts[i]) acts.insert(i);
        }
        for (int i = 0; i < int(Notice::Count); i++) kinds += per[i] > 0, printf("%s%d:%d", i ? " " : "  noticed ", i, per[i]);
        printf("\naware: %d reactions to %d of %d kinds of things, %d different gestures; length %+.0f%% to %+.0f%%, twist %.0f deg, bend %.0f deg\n", total, kinds, int(Notice::Count), int(acts.size()), 100 * shortest, 100 * longest, 57.3f * twist, 57.3f * bend);
        CHECK(kinds >= 24 && total > 250 && acts.size() >= 90, "it does not notice what goes on");
        CHECK(longest > 0.15f && shortest < -0.15f && twist > 0.9f && bend > 0.6f, "stiff as a board");
    }
    if (on(27)) {  // a kind hand counts everywhere: on the belt, in the pit, at home; and a cruel one is forgiven by its friends sooner
        using namespace mind;
        for (int site : {FACTORY, PIT, HOME}) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(2700 + site)), s.eye = {0, 0.34f, 0.46f}, s.site = site;
            if (site == HOME) s.buildHome(2, false); else s.build(site);
            Tally t;
            Fx fx;
            std::vector<Actor*> k;
            for (int i = 0; i < 3; i++) { auto a = make(next++, 5500 + uint64_t(i + site * 7) * 13, 24); a->place = site == PIT ? AT_PIT : site == HOME ? AT_HOME : AT_TRAY, a->e.health = {}; k.push_back(&s.spawn(std::move(a), {-0.05f + 0.05f * float(i), 0.001f, 0.02f}, 0)); }
            for (Actor* a : k) a->e.mind.trust = a->e.mind.handWas = 0, a->e.mind.need[N_FOOD] = 0.7f, a->e.mind.hand = {};
            float at[7] = {}, by[size_t(Care::Count)] = {};
            for (int c = 0; c < int(Care::Count); c++) {
                const float was = k[0]->e.mind.trust;
                if (c == int(Care::Feed)) CHECK(s.feedBy(*k[0], 0.5f, false, 0, fx), "it will not eat from the hand"); else s.tended(*k[0], Care(c), 1, fx);
                by[c] = k[0]->e.mind.trust - was, at[c] = k[0]->e.mind.trust;
                CHECK(by[c] > 0.001f, "care %d does not count at %d", c, site);
                run(s, 0.6f, t);
            }
            const float before = k[0]->e.mind.trust, pts = k[0]->e.mind.hand.pts;
            for (int i = 0; i < 40; i++) s.tended(*k[0], Care::Stroke, 1, fx);
            const float dull = (k[0]->e.mind.trust - before) / 40;
            printf("care at %d: stroke %.4f feed %.3f dress %.3f wipe %.4f gentle %.4f bandage %.3f free %.3f; %.0f points, step %d; the same forty times over: %.5f each; onlooker %.3f\n", site, by[0], by[1], by[2], by[3], by[4], by[5], by[6], pts, int(k[0]->e.mind.hand.tie), dull, k[1]->e.mind.belief[B_HAND_KIND]);
            CHECK(dull < 0.6f * by[0] && pts > 20, "kindness does not wear, or does not add up");
            // the same cruelty: a stranger and a friend
            for (int i = 1; i < 3; i++) k[size_t(i)]->e.mind.trust = 0.5f, k[size_t(i)]->e.mind.trait = k[1]->e.mind.trait, k[size_t(i)]->e.mind.habit = k[1]->e.mind.habit, k[size_t(i)]->e.mind.belief = k[1]->e.mind.belief;
            k[1]->e.mind.hand.tie = Tie::Stranger, k[2]->e.mind.hand.tie = Tie::Family;
            for (int i = 1; i < 3; i++) k[size_t(i)]->thrown = 1, s.feel(*k[size_t(i)], S_THROWN, 0.8f, -1);
            run(s, 1.2f, t);                                       // it takes a moment to sink in, for some longer than for others
            CHECK(k[2]->e.mind.trust > k[1]->e.mind.trust + 0.005f, "family forgives no more than a stranger: %.3f %.3f", k[2]->e.mind.trust, k[1]->e.mind.trust);
            (void)at;
        }
    }
    if (on(28)) {  // outside the law: a way out through the wall, a tout, an informer, a court, a spider
        using namespace mind;
        auto pit = [&](Stage& s, uint64_t seed, int n) {
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(seed), s.eye = {0, 0.34f, 0.46f}, s.site = PIT, s.build(PIT);
            std::vector<Actor*> k;
            for (int i = 0; i < n; i++) {
                auto a = make(next++, seed * 31 + uint64_t(i) * 17, 24);
                a->place = AT_PIT, a->e.health = {}, a->e.mind.habit = {}, a->e.mind.need[N_FOOD] = 0;
                k.push_back(&s.spawn(std::move(a), {-0.10f + 0.05f * float(i % 5), 0.002f, -0.30f + 0.06f * float(i / 5)}, 0.3f * float(i)));
            }
            return k;
        };
        Tally t;
        {   // ---- the hole: found, dug, handed on, used
            Stage s;
            auto k = pit(s, 2801, 5);
            for (Actor* a : k) { Mind& m = a->e.mind; m.trait[CLEVER] = m.trait[CURIOUS] = m.trait[VIGOUR] = m.trait[STUBBORN] = 0.9f, m.trait[LAZY] = m.trait[COWARD] = 0.1f, m.belief[B_ESCAPE] = 1; }
            int found = -1, open = -1;
            for (int sec = 0; sec < 420 && s.slipped.empty(); sec++) {
                run(s, 1, t);
                if (getenv("DBG") && sec % 4 == 0 && s.den.state == 2) { printf("%d den %d %.2f at %.2f:", sec, s.den.state, s.den.deep, s.den.at.x); for (Actor* a : k) printf(" [%s%d lore%d odd%.1f pain%.1f fear%.1f %.2f lie%d court%d]", a->will.busy ? will::name(a->will.now.deed) : "-", a->will.step, int(a->lore), a->oddT, a->e.mind.painTotal(), a->e.mind.emo[FEAR], a->e.mind.emo[DESPAIR], a->lying, s.court.step); printf("\n"); }
                if (s.den.state >= 1 && found < 0) found = sec;
                if (s.den.state == 1 && s.den.deep > 0.15f) s.den.deep = std::max(s.den.deep, 0.9f);        // the days in between
                if (s.den.state == 2 && open < 0) open = sec;
                for (Actor* a : k) a->e.mind.belief[B_ESCAPE] = 1, a->e.mind.emo[DESPAIR] = 0, a->e.mind.phys[FATIGUE] *= 0.9f;
            }
            printf("den: found after %d s, through after %d s, %zu gone through it\n", found, open, s.slipped.size());
            CHECK(found >= 0 && open > found && !s.slipped.empty(), "nobody got out: state %d, deep %.2f", s.den.state, s.den.deep);
            arc::Writer w;
            w(s.den);
            Stage::Den d;
            arc::Reader r(w.out);
            r(d);
            CHECK(d.state == s.den.state && d.deep == s.den.deep, "the hole is not kept");
        }
        {   // ---- the tout takes his crumbs, and then he goes and tells
            int taken = 0, told = 0, back = 0;
            float cost = 0;
            for (uint64_t seed = 0; seed < 6; seed++) {
                Stage s;
                auto k = pit(s, 2850 + seed, 3);
                Mind &m = k[0]->e.mind, &v = k[1]->e.mind;
                for (Actor* a : k) a->e.mind.trait[CRUEL] = a->e.mind.trait[TEMPER] = a->e.mind.trait[DOMINANT] = 0.05f, a->e.mind.trait[GREED] = 0.2f;
                m.trait[DECEIT] = m.trait[GREED] = m.trait[SELFISH] = 0.95f, m.trait[EMPATHY] = m.trait[LOYAL] = m.trait[CLEVER] = 0.05f, v.trait[TRUSTING] = 0.95f, v.trait[CLEVER] = 0.1f, v.trait[GRUDGE] = 0.9f, v.belief[B_ESCAPE] = 0.8f;
                k[1]->purse = {0, 1.5f};
                for (Actor* a : k) a->e.mind.emo = {}, a->e.mind.memory = {};
                for (int i = 0; i < 150 && !s.swindles_; i++) { const float had = k[1]->purse.y; run(s, 1, t); if (s.swindles_) cost += had - k[1]->purse.y; if (i % 15 == 14) k[0]->cheatT = 0; }
                taken += s.swindles_ > 0;
                if (getenv("DBG")) printf("tout seed %d: begun %d, ended %d/%d; purse %.2f; escape %.2f; pain %.2f; other deeds:", int(seed), s.counts[will::D_SWINDLE], s.came[will::D_SWINDLE][0], s.came[will::D_SWINDLE][1], k[1]->purse.y, v.belief[B_ESCAPE], m.painTotal());
                if (getenv("DBG")) { for (int d = 0; d < will::DEED_COUNT; d++) if (s.counts[d]) printf(" %s %d", will::name(will::Deed(d)), s.counts[d]); printf("\n"); }
                if (!s.swindles_) continue;
                Hand h;
                h.there = true;
                for (int i = 0; i < 40 && !s.informed_; i++) h.p = s.foot(*k[0]) + vec3{0.02f, 0.16f, 0.10f}, run(s, 1, t, h);
                told += s.informed_ > 0;
                for (int i = 0; i < 60 && !s.paybacks_ && s.informed_; i++) run(s, 1, t);
                back += s.paybacks_ > 0;
                if (getenv("DBG")) printf("  told %d back %d payback %d T %.1f, asleep/held %d\n", s.informed_, s.paybacks_, k[1]->payback, k[1]->paybackT, k[1]->held);
            }
            printf("tout: %d of 6 swindled for %.2f ml, %d told on, %d paid back\n", taken, cost, told, back);
            CHECK(taken >= 2 && cost > 0.2f, "nobody was taken in, or it cost nothing");
            CHECK(told >= 1 && back >= 1, "nobody told on the one that had paid, or got away with it: %d %d", told, back);
        }
        {   // ---- a court: a ring, a judge, words, a verdict that has consequences
            int held = 0, guilty = 0, clear = 0;
            for (uint64_t seed = 0; seed < 4; seed++) {
                Stage s;
                auto k = pit(s, 2810 + seed, 7);
                k[2]->e.mind.trait[DOMINANT] = k[2]->e.mind.trait[DUTIFUL] = 0.95f;
                s.feel(*k[0], S_ROBBED, 1, k[1]->e.id, s.foot(*k[1]));
                run(s, 0.5f, t);
                s.courtOpen(*k[0], *k[1], S_ROBBED, seed % 2 == 0, *std::make_unique<Fx>());
                CHECK(s.court.step >= 0, "no court came together");
                for (int i = 0; i < 90 && s.court.step >= 0; i++) run(s, 1, t);
                CHECK(s.court.step < 0, "the court sits for ever");
                held += s.trials_, guilty += s.verdicts_[1], clear += s.verdicts_[0];
            }
            printf("court: %d trials, guilty %d, let off %d\n", held, guilty, clear);
            CHECK(held >= 4 && guilty + clear >= 3, "no verdicts");
        }
        {   // ---- she sits in her web, catches what flies into it, and has friends
            Stage s;
            auto k = pit(s, 2830, 4);
            s.spider = {}, s.spider.there = true, s.spider.p = s.spider.to = WEB_AT;
            for (Actor* a : k) a->e.mind.trait[EMPATHY] = a->e.mind.trait[CURIOUS] = 0.95f, a->e.mind.trait[COWARD] = a->e.mind.trait[CRUEL] = 0.05f, a->webT = 0;
            k[3]->e.mind.trait[COWARD] = 0.95f, k[3]->e.mind.trait[EMPATHY] = k[3]->e.mind.trait[CURIOUS] = 0.05f;
            for (Actor* a : k) s.putAt(*a, vec3{WEB_AT.x + 0.03f * float(a->e.id % 4) - 0.05f, 0.001f, -0.50f}, PI);
            Fly f;
            f.p = WEB_AT + vec3{0.01f, 0.01f, 0.004f}, f.state = Fly::Roam, f.goal = WEB_AT;
            s.flies.push_back(f);
            float far = 0;
            for (int i = 0; i < 60; i++) run(s, 1, t), far = std::max(far, length(s.spider.p - WEB_AT));
            printf("spider: caught %d, friends %zu, moved %.0f mm\n", s.snared_, s.spider.friends.size(), far * 1000);
            CHECK(s.snared_ > 0 && !s.spider.friends.empty() && far > 0.004f, "she is dead");
        }
    }
    if (on(30)) {  // friends in two glass houses; and mould, from one to the next
        using namespace mind;
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(30), s.eye = {0, 0.2f, 0.6f}, s.site = HOME;
        s.buildHome(1, true);
        std::vector<Actor*> k;
        for (int i = 0; i < 4; i++) {
            const TankPlan& p = s.plan(i % 2);
            auto a = make(next++, 9100 + uint64_t(i) * 7, 40);
            a->place = mind::AT_HOME, a->yearnT = 2;
            k.push_back(&s.spawn(std::move(a), {p.x0 + 0.03f * float(i / 2), p.level(0) + 0.001f, 0.02f}, 0));
        }
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) if (i != j) { Relation& r = k[size_t(i)]->e.mind.relation(k[size_t(j)]->e.id); r.like = 0.8f, r.known = 0.8f, r.bond = 0.6f; }
        Tally t;
        for (int i = 0; i < 4 && !(i && s.mutual_); i++) run(s, 75, t);
        printf("two houses: %d times at the glass, %d times both of them\n", s.gazes_, s.mutual_);
        CHECK(s.gazes_ >= 2 && s.mutual_ >= 1, "they do not look for each other");
        const int was = s.gazes_;
        s.cages[1].cloth = true, run(s, 60, t);
        CHECK(s.gazes_ == was, "through the cloth");
        Stage q;
        q.tiles = &pool, q.nextId = &next, q.rng = Rng(31), q.site = PIT;
        q.build(PIT);
        Actor* m[3];
        for (int i = 0; i < 3; i++) { auto a = make(next++, 9300 + uint64_t(i) * 7, 20); a->place = mind::AT_PIT, a->e.mould = i ? 0 : 0.6f; m[i] = &q.spawn(std::move(a), {i == 2 ? 0.25f : 0.034f * float(i), 0.001f, 0}, 0), m[i]->pinned = true; }
        run(q, 120, t);
        printf("mould: 0.60 beside it %.3f, far away %.3f\n", m[1]->e.mould, m[2]->e.mould);
        CHECK(m[1]->e.mould > 0.03f && m[2]->e.mould < 0.005f, "mould does not go from skin to skin");
        Eraser e;
        e.birth(1, 4, 1, 0.8f), e.mould = 0.2f, e.dirt = 0;
        for (int i = 0; i < 12; i++) e.night(mind::AT_HOME, 0.02f, rules::MEAL_ML, 0, 2);
        CHECK(e.mould < 0.05f, "young mould does not go away in a clean place: %.2f", e.mould);
        e.mould = 0.5f;
        for (int i = 0; i < 12; i++) e.night(mind::AT_HOME, 0.02f, rules::MEAL_ML, 0, 2);
        CHECK(e.mould > 0.5f, "old mould goes by itself");
    }
    if (on(31)) {  // a census: everything they are able to do is done by somebody, sooner or later
        using namespace mind;
        int total[will::DEED_COUNT] = {}, fine[will::DEED_COUNT] = {}, acts[int(Act::Count) + 1] = {};
        for (int round = 0; round < 8; round++) {
            Stage s;
            const bool home = round == 2 || round == 5;      // some things can only be done at home
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(700 + uint64_t(round)), s.eye = {0, 0.34f, 0.46f}, s.dark = home ? 0.1f : 0.5f;
            if (home) s.site = HOME, s.buildHome(3, false); else s.site = PIT, s.build(PIT);
            const int n = home ? 9 : 13;
            const bool calm = round % 2 == 1;                // every other room is an ordinary one
            for (int i = 0; i < n; i++) {
                auto a = make(next++, 15000 + uint64_t(round * 131 + i * 17), i == 5 ? 300.f : 30.f + 9 * float(i));
                a->place = home ? AT_HOME : AT_PIT, a->e.mind.snapped = !home, a->e.mind.social = 0.2f + 0.07f * float(i), a->e.fedDays = float(i % 4);
                const TankPlan& p = s.plan(0);
                const vec3 at = home ? vec3{p.x0 - p.w / 2 + 0.035f + 0.036f * float(i % 7), p.level(0) + 0.001f, i < 7 ? 0.02f : -0.02f} : vec3{-0.42f + 0.085f * float(i % 5), 0.001f, -0.30f + 0.12f * float(i / 5)};
                Actor& k = s.spawn(std::move(a), at, 0.7f * float(i));
                for (int j : {i - 1, i + 1}) if (j >= 0 && j < n) { Relation& r = k.e.mind.relation(k.e.id + j - i); r.like = (i + j) % 6 == 1 ? 0.75f : (i + j) % 6 == 3 ? -0.6f : 0.2f, r.bond = r.like > 0.5f ? 0.6f : 0, r.known = 0.9f; }
                Fx fx;
                if (i == 1 && !calm) s.kill(k, fx);
                if (i == 3 && !calm) s.sever(k, normalize(vec3{1, 0.3f, 0}), 11, 1, fx);
                if (i == 8 && !calm) k.pinned = true;
                if (calm && i % 3 == 0) k.e.mind.phys[FATIGUE] = 0.8f, k.bladder = 0.9f;
                if (i == 6) k.e.mind.need[N_SHIPPING] = 1;
                if (i == 7 && !home) k.e.sleeve = {};
            }
            // what lies about: needles, leads, a blade, a gun, a bale of straw, fruit, putty
            for (int i = 0; i < (calm ? 5 : 12); i++) {
                static const Thing::Kind K[] = {Thing::Needle, Thing::Lead, Thing::Blade, Thing::Mikan, Thing::Bale, Thing::Lead, Thing::Lead, Thing::Putty, Thing::Needle, Thing::Lead, Thing::Lead, Thing::Lead};
                s.put(K[i], home ? vec3{-0.08f + 0.015f * float(i), 0.02f, 0.03f} : vec3{-0.36f + 0.06f * float(i), 0.02f, -0.05f - 0.02f * float(i % 3)});
            }
            for (int i = 0; i < 10; i++) s.crumbs.push_back({{home ? -0.10f + 0.02f * float(i) : -0.35f + 0.07f * float(i), 0.001f, home ? -0.01f : -0.22f}, 0.8f, i % 3 != 0, 0});
            for (int i = 0; home && i < 3; i++) s.put(i % 2 ? Thing::Block : Thing::Ball, {0.04f * float(i), 0.02f, 0.04f});
            for (int i = 0; i < 6; i++) { Fly f; f.p = {0.05f * float(i), 0.15f, 0}, f.goal = {0, 0.1f, 0}; s.flies.push_back(f); }
            Tally t;
            run(s, 115, t);                              // what they begin they stay with longer than they used to: the same number of deeds takes a quarter more time
            Hand h;
            h.there = true, h.tool = home ? 0 : 1, h.p = home ? vec3{0, 0.10f, 0.05f} : vec3{-0.25f, 0.10f, -0.20f};
            run(s, 12, t, h);
            run(s, 75, t);
            for (int d = 0; d < will::DEED_COUNT; d++) total[d] += s.counts[d], fine[d] += s.came[d][1];
            for (int i = 0; i < int(Act::Count); i++) acts[i] += t.acts[i];
        }
        int never = 0, still = 0;
        printf("deeds: ");
        for (int d = 0; d < will::DEED_COUNT; d++) printf("%s %d/%d  ", will::name(will::Deed(d)), fine[d], total[d]), never += !total[d];
        printf("\nnever: ");
        for (int d = 0; d < will::DEED_COUNT; d++) if (!total[d]) printf("%s ", will::name(will::Deed(d)));
        printf("\nacts never ordered: ");
        for (int i = 0; i < int(Act::Count); i++) if (!acts[i]) printf("%d ", i), still++;
        printf("\n%d deeds and %d gestures of %d not seen\n", never, still, int(Act::Count));
        CHECK(never <= 57, "%d deeds nobody ever did", never);
    }
    if (on(32)) {  // what needs its own occasion: given the occasion, it is carried through
        using namespace mind;
        using namespace will;
        struct Try { Deed d; Site site; bool who; };
        for (const Try& k : std::initializer_list<Try>{{D_BULLY, PIT, true}, {D_SKIN, PIT, true}, {D_LICK, PIT, false}, {D_ESCAPE, PIT, false}, {D_EATFLY, PIT, false}, {D_STAB, PIT, true}, {D_BEG, PIT, false}, {D_STRIKE, PIT, false},
                 {D_RETREAT, PIT, true}, {D_SORRY, PIT, true}, {D_HAUL, PIT, true}, {D_VOW, PIT, false}, {D_PUTTY, PIT, false}, {D_SHOOT, PIT, true}, {D_CRAFT, PIT, false}, {D_SHARE, HOME, true}, {D_HIRE, HOME, true}, {D_BORROW, HOME, true},
                 {D_KNOCK, HOME, false}, {D_SCRUB, PIT, false}, {D_HUM, PIT, false}, {D_PLAY, HOME, false}, {D_SEEKHAND, HOME, false}}) {
            int begun = 0, done = 0, over = 0, died = 0;
            for (int n = 0; n < 8 && done < 1; n++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(900 + uint64_t(n) * 13 + k.d), s.eye = {0, 0.3f, 0.5f};
                if (k.site == HOME) s.site = HOME, s.buildHome(1); else s.site = PIT, s.build(PIT);
                Actor* p[2];
                for (int i = 0; i < 2; i++) {
                    auto a = make(next++, 26000 + uint64_t(k.d) * 97 + uint64_t(n * 7 + i), 60);
                    a->place = k.site == HOME ? AT_HOME : AT_PIT, a->e.mind.snapped = false, a->think = 40;
                    p[i] = &s.spawn(std::move(a), k.site == HOME ? vec3{-0.04f + 0.07f * float(i), 0.001f, 0.02f} : vec3{-0.30f + 0.07f * float(i), 0.001f, -0.40f}, i ? -1.5f : 1.5f);
                }
                Actor &a = *p[0], &o = *p[1];
                Mind& m = a.e.mind;
                m.trait[COWARD] = 0.1f, m.trait[DOMINANT] = 0.8f, o.e.mind.trait[COWARD] = 0.8f, o.e.mind.trait[TOUCHY] = 0.2f, o.e.mind.trait[GREED] = 0.9f;
                const bool foul = stanceOf(k.d) == Stance::Hostile || k.d == D_SKIN || k.d == D_BURGLE;
                Relation &r = m.relation(o.e.id), &q = o.e.mind.relation(a.e.id);
                r.known = q.known = 0.8f, r.like = foul ? -0.9f : 0.6f, q.like = foul ? -0.5f : 0.6f, r.heat = q.heat = foul ? 1.f : 0.f;
                if (foul) m.emo[RAGE] = m.emo[ANGER] = 0.9f, a.lastFoe = o.e.id, a.foeT = 60;
                Fx fx;
                Hand h;
                Tally t0;
                int thg = -1;
                vec3 at = k.who ? s.foot(o) : s.foot(a);
                float reach = 0.036f;
                switch (k.d) {
                    case D_SKIN: s.severArm(o, 0, 0.6f, 1, fx), s.severArm(o, 1, 0.6f, 1, fx), o.lying = true; break;
                    case D_LICK: at = {-0.30f, 0, -0.605f}, reach = 0.030f; break;
                    case D_ESCAPE: at = {0, 0, -0.585f}, reach = 0.05f; break;
                    case D_EATFLY: { Fly f; f.p = s.foot(a) + vec3{0.012f, 0.003f, 0.012f}, f.state = Fly::Dead, f.goal = f.p; s.flies.push_back(f); reach = 1; break; }
                    case D_STAB: case D_SHOOT: { Thing& t = s.put(k.d == D_STAB ? Thing::Blade : Thing::Gun, s.foot(a) + vec3{0, 0.03f, 0.02f}); t.holder = a.e.id, t.side = 0, a.item = t.id, t.rounds = 30, a.ammo = 60; reach = k.d == D_SHOOT ? 0.3f : 0.036f; break; }
                    case D_BEG: case D_STRIKE: h.there = true, h.p = s.shoulder(a) + vec3{0.03f, 0.02f, 0}, h.tool = 1, reach = 1; break;
                    case D_HAUL: s.kill(o, fx); break;
                    case D_VOW: a.vow = o.e.id, reach = 1; break;
                    case D_PUTTY: { a.putty = 1; const vec3 cut = normalize(vec3{1, 0, 0.3f}); s.sever(a, cut, dot(cut, a.e.centre()) + 13.5f, 1, fx), run(s, 6, t0), reach = 1; break; }   // a shaving off one side, no more
                    case D_CRAFT: a.leads = 2, reach = 1; break;
                    case D_SHARE: a.purse = {6, 4}, o.e.mind.need[N_FOOD] = 0.9f; break;
                    case D_HIRE: a.purse = {6, 6}; break;
                    case D_BORROW: o.purse = {6, 6}, a.purse = {}; break;
                    case D_KNOCK: at = {-0.04f, 0, s.plan().d / 2 - 0.004f}, reach = 0.030f; break;
                    case D_PLAY: thg = s.put(Thing::Ball, s.foot(a) + vec3{0.02f, 0.012f, 0.02f}).id; break;
                    case D_SEEKHAND: m.belief[B_HAND_KIND] = 0.9f, m.hand.gain(400), h.there = true, h.p = s.shoulder(a) + vec3{0.08f, 0, 0.01f}, at = {h.p.x, s.foot(a).y, h.p.z}, reach = 0.03f; break;
                    case D_SCRUB: case D_HUM: reach = 1; break;
                    default: break;
                }
                Offer f;
                f.deed = k.d, f.who = k.who ? o.e.id : -1, f.thing = thg, f.at = at, f.reach = reach, f.value = 0.8f, f.meant = true;
                a.will.drop(), a.will.begin(f), a.think = 30, begun++;
                Tally t;
                const auto came = [&](int i) { return s.came[k.d][i] + (k.d == D_BULLY ? s.came[D_GRAPPLE][i] : 0); };      // a cruel one ends up kneeling on him
                for (int c = 0; c < 50 && !came(0) && !came(1); c++) run(s, 0.5f, t, h), a.think = std::max(a.think, 5.f), o.think = std::max(o.think, 5.f);
                done += came(1), over += came(0); died += a.e.dead;
                if (!s.came[k.d][0] && !s.came[k.d][1]) printf("  %s hangs: busy %d deed %s step %d for %.1f s, out %d dead %d dying %.1f, awake %.2f oxygen %.2f, hands %d %d, gait %d\n", name(k.d), a.will.busy, name(a.will.now.deed), a.will.step, a.will.t, m.out(), a.e.dead, a.dying, m.phys[AWAKE], a.e.organs.oxygen, a.e.arm[0].usable(), a.e.arm[1].usable(), int(a.gait.kind));
            }
            printf("  %s: %d tried, %d done, %d given up%s\n", name(k.d), begun, done, over, died ? ", some died" : "");
            CHECK(done > 0 || (over > 0 && (k.d == D_ESCAPE || k.d == D_EATFLY || k.d == D_KNOCK || k.d == D_BEG)), "%s cannot be done at all", name(k.d));
        }
    }
    if (on(33)) {  // flies, holes, leads, the last words, and half an hour of being left alone
        using namespace mind;
        auto put = [&](Stage& s, int i, vec3 at, float months = 40) -> Actor& {
            auto a = make(next++, 41000 + uint64_t(i) * 131, months);
            a->place = s.site == HOME ? AT_HOME : AT_PIT, a->e.mind.snapped = false;
            return s.spawn(std::move(a), at, 0);
        };
        auto fly = [](vec3 p) { Fly f; f.p = f.goal = p; return f; };
        {   // ---- it drinks twice, then it has had enough; from a sick one it carries the illness along; a quick hand crushes it, a slow one does not
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.site = PIT, s.build(PIT);
            Actor& a = put(s, 1, {-0.1f, 0.001f, -0.3f});
            Fx fx;
            s.severArm(a, 0, 0.4f, 1, fx), s.severArm(a, 1, 0.4f, 1, fx);
            for (int i = 0; i < 6; i++) s.flies.push_back(fly(s.foot(a) + vec3{0.03f * float(i - 3), 0.12f, 0.05f}));
            int enough = 0, sips = 0;
            Tally t;
            for (int i = 0; i < 240; i++) { run(s, 0.5f, t); int now = 0; for (Fly& f : s.flies) { now += f.full; if (f.sips > sips) sips = f.sips; } enough = std::max(enough, now); if (enough >= 3) break; }
            printf("flies: %d have had enough, at most %d sips\n", enough, sips);
            CHECK(enough >= 1 && sips == 2, "a fly is never full");
            s.flies.clear(), s.flies.push_back(fly({0.1f, 0.10f, -0.3f})), s.flies.push_back(fly({0.3f, 0.10f, -0.3f}));
            Hand h;
            h.there = true, h.p = s.flies[0].p, h.v = {0.9f, 0, 0}, run(s, 0.02f, t, h);
            const bool crushed = s.flies[0].state == Fly::Dead;
            h.p = s.flies[1].p, h.v = {0.05f, 0, 0}, run(s, 0.02f, t, h);
            CHECK(crushed && s.flies[1].state != Fly::Dead, "the hand does not touch flies as it should: %d %d", int(s.flies[0].state), int(s.flies[1].state));
        }
        {   // ---- shut is shut
            for (int open = 0; open < 2; open++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(6), s.site = HOME, s.buildHome(1);
                Actor& a = put(s, 2, {-0.04f, 0.001f, 0.02f});
                a.e.dirt = 0.8f, a.e.rot = 0.5f;
                for (Cage& c : s.cages) c.door = c.window = open;
                for (int i = 0; i < 10; i++) s.flies.push_back(fly({s.plan().x0 - s.plan().w / 2 - 0.04f - 0.004f * float(i), 0.10f, 0.05f}));
                for (Fly& f : s.flies) CHECK(s.houseOf(f.p) < 0, "begins inside");
                Tally t;
                int in = 0;
                for (int i = 0; i < 360; i++) { run(s, 0.5f, t); for (Fly& f : s.flies) in += s.houseOf(f.p) >= 0; }
                printf("house %s: %d times a fly in it\n", open ? "open" : "shut", in);
                if (open) CHECK(in > 0, "an open house keeps the flies out"); else CHECK(in == 0, "flies in a closed house: %d", in);
            }
        }
        {   // ---- a needle leaves a hole and often comes out behind; a lead breaks on the strong and goes into the weak; a bullet leaves a hole
            int holes = 0, through = 0, sleeve = 0, snapped[2] = {}, shots = 0;
            for (int n = 0; n < 40; n++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(60 + uint64_t(n)), s.site = PIT, s.build(PIT);
                Actor &a = put(s, 3, {-0.07f, 0.001f, -0.27f}), &v = put(s, 4, {-0.07f, 0.001f, -0.3f});
                Tally t;
                run(s, 0.3f, t);
                const int kind = n % 4;                      // 0 needle, 1 lead on the strong, 2 lead on the weak, 3 the gun
                Thing& k = s.put(kind == 0 ? Thing::Needle : kind == 3 ? Thing::Gun : Thing::Lead, s.foot(a) + vec3{0, 0.03f, 0.02f});
                k.holder = a.e.id, k.side = 0, k.rounds = 30, a.item = k.id;
                v.e.mind.trait[VIGOUR] = kind == 2 ? 0.1f : 0.9f;
                run(s, 0.3f, t);
                a.order.target = s.shoulder(v);
                Fx fx;
                if (kind == 3) { for (int i = 0; i < 5; i++) s.shoot(a, v, fx); shots += int(v.e.hole.size()); continue; }
                s.stab(a, v, fx);
                if (kind) { snapped[kind - 1] += a.item < 0; continue; }
                holes += int(v.e.hole.size());
                bool front = false, back = false;
                for (const Hole& h : v.e.hole) (dot(h.n, vec3{0.3f, 0, 1}) > 0 ? front : back) = true;
                through += front && back, sleeve += v.e.bleeding() > 0;
            }
            printf("needle: %d holes in 10 thrusts, %d right through; lead: snaps %d of 10 on the strong, %d of 10 on the weak; %d of 50 bullets hit\n", holes, through, snapped[0], snapped[1], shots);
            CHECK(holes >= 10 && through >= 2 && sleeve >= 8, "no holes");
            CHECK(snapped[0] >= 5 && snapped[1] == 0, "a lead does not know weak from strong");
            CHECK(shots >= 25, "bullets leave nothing behind");
        }
        {   // ---- dying beside its friend: last words, and the friend is not the same afterwards
            int said = 0, grieved = 0, looked = 0;
            for (int n = 0; n < 6; n++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(80 + uint64_t(n)), s.site = PIT, s.build(PIT);
                Actor &a = put(s, 10 + n, {-0.1f, 0.001f, -0.3f}), &v = put(s, 30 + n, {-0.06f, 0.001f, -0.3f});
                for (auto* q : {&a, &v}) { Relation& r = q->e.mind.relation(q == &a ? v.e.id : a.e.id); r.known = 1, r.like = 0.95f, r.bond = 0.9f; }
                Fx fx;
                Tally t;
                a.e.mind.trait[EMPATHY] = 0.9f;
                v.e.blood = rules::BLOOD_FATAL + 0.01f, s.severArm(v, 0, 0.2f, 1, fx), s.severArm(v, 1, 0.2f, 1, fx);
                bool words = false;
                for (int i = 0; i < 120 && !v.e.dead; i++) { run(s, 0.25f, t); words |= v.farewell; if (i > 60 && !v.e.dead) v.e.blood = std::min(v.e.blood, rules::BLOOD_FATAL - 0.01f); }
                const float sad = a.e.mind.emo[DISTRESS] + a.e.mind.emo[DESPAIR];
                run(s, 45, t);
                said += words, grieved += a.loss.stage != Loss::Nobody || sad > 0.3f, looked += s.counts[will::D_CHECK] + s.counts[will::D_MOURN] + s.counts[will::D_HAUL] + s.counts[will::D_ATTEND] > 0;
            }
            printf("six deaths beside a friend: %d said something last, %d friends grieve, %d go and look\n", said, grieved, looked);
            CHECK(said >= 4 && grieved >= 5 && looked >= 5, "a friend dies and it means nothing");
        }
        {   // ---- half an hour with nobody there
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(9), s.site = HOME, s.buildHome(2);
            for (int i = 0; i < 9; i++) put(s, 50 + i, {-0.10f + 0.045f * float(i % 5), 0.001f, i < 5 ? 0.02f : -0.02f}, 20 + 6 * float(i));
            Tally t;
            const int secs = getenv("LONG") ? atoi(getenv("LONG")) : 120;
            run(s, float(secs), t);
            int living = 0;
            for (auto& a : s.actors) living += !a->e.dead;
            printf("%d s left alone: %d of 9 live, %zu things, %zu bits, %zu drops at most %d\n", secs, living, s.things.size(), s.bits.size(), s.fluids.drops.size(), t.drops);
            CHECK(s.things.size() < 400 && s.bits.size() < 400, "it piles up");
        }
    }
    if (on(29)) {  // grown together; what is handed on; signs without a word; home on its own feet; all at once
        using namespace mind;
        Tally t;
        auto house = [&](Stage& s, uint64_t seed, int n, int level) {
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(seed), s.eye = {0, 0.2f, 0.6f}, s.buildHome(level, false);
            std::vector<Actor*> k;
            for (int i = 0; i < n; i++) {
                auto a = make(next++, seed * 37 + uint64_t(i) * 19, 24);
                a->place = AT_HOME, a->e.health = {}, a->e.mind.habit = {}, a->e.mind.need[N_FOOD] = 0;
                k.push_back(&s.spawn(std::move(a), {-0.05f + 0.05f * float(i), 0.002f, 0.01f}, 0));
            }
            return k;
        };
        {   // ---- two in one: stay side by side wherever they go, and come apart only with a price
            Stage s;
            auto k = house(s, 2901, 3, 1);
            s.putAt(*k[1], s.foot(*k[0]) + rotate(s.phys.bodies[size_t(k[0]->body)].q, {0.0295f, 0, 0}), 0);
            s.pair(*k[0], *k[1]);
            float worst = 0, path = 0;
            vec3 was = s.foot(*k[0]);
            for (int i = 0; i < 40 && k[0]->fused >= 0; i++) {
                run(s, 0.5f, t);
                const vec3 f = s.foot(*k[0]);
                path += length(f - was), was = f;
                if (k[0]->fused >= 0) worst = std::max(worst, std::fabs(length(s.foot(*k[1]) - f) - 0.0295f));
                if (getenv("DBG")) printf("pair %.1f mm lie%d/%d air%d/%d guide%d strain%.2f %s%d y%.3f\n", 1000 * (length(s.foot(*k[1]) - f) - 0.0295f), k[0]->lying, k[1]->lying, int(k[0]->air), int(k[1]->air), int(k[0]->guide.kind), k[0]->strain, k[0]->will.busy ? will::name(k[0]->will.now.deed) : "-", k[0]->will.step, f.y);
            }
            printf("fused: walked %.0f mm, apart by %.1f mm at most, still one %d\n", path * 1000, worst * 1000, k[0]->fused >= 0);
            CHECK(worst < 0.012f, "they drift apart: %.1f mm", worst * 1000);
            if (k[0]->fused < 0) s.pair(*k[0], *k[1]);
            Fx fx;
            const float before = k[0]->e.volume;
            s.unfuse(*k[0], true, fx);
            run(s, 1, t);
            CHECK(k[0]->fused < 0 && k[1]->fused < 0 && k[0]->e.volume < before - 0.0005f, "torn apart, and nothing is missing: %.4f %.4f", before, k[0]->e.volume);
        }
        {   // ---- one knows it, and then the others know it
            Stage s;
            auto k = house(s, 2902, 3, 1);
            k[0]->lore |= L_FLYCURE, k[0]->e.mind.relation(k[1]->e.id).like = 0.7f;
            s.queue(*k[0], will::D_TEACH, k[1]->e.id, -1, true, s.foot(*k[1]), 0.055f);
            for (int i = 0; i < 80 && !(k[1]->lore & L_FLYCURE); i++) run(s, 1, t);
            CHECK(k[1]->lore & L_FLYCURE, "nothing is handed on");
        }
        {   // ---- the hand comes: a sign, and nobody has been doing anything
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(2903), s.eye = {0, 0.34f, 0.46f}, s.site = PIT, s.build(PIT);
            std::vector<Actor*> k;
            for (int i = 0; i < 4; i++) { auto a = make(next++, 8800 + uint64_t(i) * 23, 24); a->place = AT_PIT, a->e.health = {}, a->e.mind.habit = {}, a->lore |= L_TUNNEL, a->e.mind.belief[B_ESCAPE] = 1, a->e.mind.trait[DECEIT] = a->e.mind.trait[SELFISH] = 0.2f, a->e.mind.trait[FOCUS] = 0.8f; k.push_back(&s.spawn(std::move(a), {0.05f + 0.045f * float(i), 0.002f, -0.52f}, PI)); }
            s.den = {1, {0.090f, 0.001f, -0.6235f}, 0.2f};
            int signs = 0, clears = 0;
            for (int round = 0; round < 6 && !clears; round++) {
                for (int i = 1; i < 3; i++) s.queue(*k[size_t(i)], will::D_DIG, -1, -1, true, s.den.at + vec3{0.02f * float(i) - 0.03f, 0, 0.034f}, 0.020f);
                run(s, 3, t);
                Hand h;
                h.there = true, h.p = {0.10f, 0.16f, -0.36f};
                run(s, 4, t, h), run(s, 5, t);
                signs = s.signals_, clears = s.clears_;
            }
            printf("signs: %d given, %d times all clear\n", signs, clears);
            CHECK(signs > 0 && clears > 0, "nobody keeps a look-out");
        }
        {   // ---- been out, seen it all, and back over the sill
            int back = 0, again = 0;
            for (uint64_t seed = 0; seed < 3; seed++) {
                Stage s;
                auto k = house(s, 2910 + seed, 2, 1);
                Fx fx;
                s.openDoor(true, fx);
                run(s, 1.5f, t);
                const TankPlan& tp = s.plan();
                s.putAt(*k[0], {0.05f, -0.124f, tp.d / 2 + 0.10f}, 0), run(s, 0.3f, t);
                s.queue(*k[0], will::D_RETURN, -1, -1, true, s.foot(*k[0]), 0.02f);
                k[0]->e.mind.trust = 0.8f, k[0]->e.mind.belief[B_HAND_KIND] = 0.8f, k[0]->e.mind.belief[B_ESCAPE] = 0, k[0]->tour = {}, k[0]->tour.rest = k[1]->tour.rest = 999, k[0]->will.drop();
                for (int i = 0; i < 120 && !s.returns_; i++) { run(s, 0.5f, t); if (getenv("DBG") && i < 24) printf("%d ret %s%d t%.1f stk%.1f %.3f %.3f %.3f lie%d air%d hands%d talking%d\n", i, k[0]->will.busy ? will::name(k[0]->will.now.deed) : "-", k[0]->will.step, k[0]->will.t, k[0]->will.stuck, s.foot(*k[0]).x, s.foot(*k[0]).y, s.foot(*k[0]).z, k[0]->lying, int(k[0]->air), k[0]->e.hands(), k[0]->talking); }
                back += s.returns_ > 0 && s.storeyOf(s.foot(*k[0])) == 0;
                if (!s.returns_) printf("  stands at %.3f %.3f %.3f\n", s.foot(*k[0]).x, s.foot(*k[0]).y, s.foot(*k[0]).z);
                run(s, 1.2f, t);
                again += s.returns_ > 0 && s.storeyOf(s.foot(*k[0])) != 0;       // the door stands open: over the sill once more
            }
            printf("home again on their own feet: %d of 3, %d of them out again at once\n", back, again);
            CHECK(back >= 2, "cannot find the way home");
        }
        {   // ---- in the dark: hatred and a leader make a rising; without either there is none
            for (int kind = 0; kind < 3; kind++) {
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(2920 + uint64_t(kind)), s.eye = {0, 0.34f, 0.46f}, s.site = PIT, s.build(PIT);
                for (int i = 0; i < 5; i++) {
                    auto a = make(next++, 9900 + uint64_t(i) * 23, 24);
                    a->place = AT_PIT, a->e.health = {}, a->e.mind.habit = {};
                    Mind& m = a->e.mind;
                    m.belief[B_HAND_CRUEL] = kind == 1 ? 0.f : 1.f, m.trust = kind == 1 ? 0.5f : -0.8f, m.trait[COWARD] = 0.1f, m.trait[DOMINANT] = kind != 2 && !i ? 0.95f : 0.2f, m.trait[BRAVADO] = kind != 2 && !i ? 0.9f : 0.2f, m.trait[VIGOUR] = 0.4f, m.social = 0.6f;
                    s.spawn(std::move(a), {-0.10f + 0.05f * float(i), 0.002f, -0.30f}, 0);
                }
                for (auto& a : s.actors) for (auto& o : s.actors) if (a != o) a->e.mind.relation(o->e.id).like = 0.4f;
                run(s, 0.2f, t);
                Fx fx;
                const int n = s.rise(fx);
                run(s, 4, t);
                printf("rising %s: %d\n", kind == 0 ? "hatred and a leader" : kind == 1 ? "no hatred" : "no leader", n);
                CHECK((n > 0) == (kind == 0), "a rising of %d in case %d", n, kind);
            }
        }
    }
    if (on(17)) {  // the lantern: many scenes in little room, true to what happened, and never the same telling twice
        using namespace mind;
        Stage s;
        s.rng = Rng(77), s.tiles = &pool, s.nextId = &next, s.day = 3;
        s.buildHome(2, false);
        for (int i = 0; i < 8; i++) {
            auto a = make(next++, 5200 + uint64_t(i), 12);
            a->place = mind::AT_HOME, s.spawn(std::move(a), {-0.12f + 0.035f * float(i), s.plan().level(0), 0.02f}, 0);
        }
        Tally u;
        double worst = 0, sum = 0;
        size_t numbers = 0;
        int checked = 0;
        for (int k = 0; k < 90; k++) {
            for (auto& a : s.actors) if (s.rng.chance(0.25f)) {                                     // an eventful life
                static const Stim WHAT[] = {S_STROKE, S_PUNCHED, S_ROBBED, S_HUGGED, S_HUMILIATED, S_CUT, S_AIMED, S_ATE_WHITE, S_FRIEND_DEAD, S_BANG};
                a->e.mind.feel({WHAT[s.rng.below(int(std::size(WHAT)))], s.rng.range(0.5f, 1.f), s.actors[size_t(s.rng.below(8))]->e.id, {}});
            }
            run(s, 2, u);
            Actor& a = *s.actors[size_t(k) % s.actors.size()];                                      // against the living one
            const Slots now = film::slots(s.likeness(a), s.foot(a));
            Slots base = film::slots({}, {}), back = base;
            Bytes b;
            film::write(b, now, base);
            const uint8_t* p = b.data();
            CHECK(film::read(p, p + b.size(), back) && back == now && p == b.data() + b.size(), "film damaged");
            CHECK(film::unwind(film::wind(b)) == b, "the roll comes off differently: %zu bytes", b.size());
            Bytes noise;
            for (int i = 0; i < 3000; i++) noise.push_back(uint8_t(s.rng.below(k & 1 ? 256 : 3)));
            CHECK(film::unwind(film::wind(noise)) == noise, "noise comes off differently");
            const std::vector<std::vector<Slots>> f(2, std::vector<Slots>(1, now));
            const Moment::Pose q = film::between(f, 0, 0.5f, s.foot(a));
            const vec3 off[3] = {{q.g.tx - a.g.tx, q.g.ty - a.g.ty, q.g.tz - a.g.tz}, q.arm[0].w - a.arms[0].w, q.box.c - s.boxOf(a).c};
            for (const vec3& d : off) worst = std::max(worst, double(length(d))), sum += double(length(d)), numbers++;
            CHECK(q.g.seed == a.g.seed && q.g.flags == a.g.flags && q.face.seed == a.a.face.seed, "it is somebody else");
            checked++;
        }
        size_t scenes = 0, bytes = 0, faces = 0, broken = 0, kinds[Moment::KINDS] = {}, with[4] = {};
        for (auto& a : s.actors) {
            scenes += a->past.size(), bytes += Stage::reelBytes(*a), faces += a->album.size();
            for (const Moment& m : a->past) { std::vector<std::vector<Slots>> f; broken += !film::open(m, a->album, f) || int(f.size()) != m.frames, kinds[m.kind]++, with[m.with]++; }
        }
        printf("lantern: %zu scenes of 8 in 180 s, %zu portraits, %.0f bytes a scene all in (one uncoded frame of one of them: %zu), off by %.3f mm on average, %.3f at worst; kinds %zu/%zu/%zu/%zu/%zu/%zu/%zu with %zu/%zu/%zu/%zu\n", scenes, faces, double(bytes) / double(scenes), sizeof(Moment::Pose),
               1000 * sum / double(numbers), 1000 * worst, kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], kinds[5], kinds[6], with[0], with[1], with[2], with[3]);
        CHECK(broken == 0 && scenes > 80 && double(bytes) / double(scenes) < 9000 && worst < 0.0003, "%zu broken, %zu scenes", broken, scenes);
        // loading gives the same scenes back
        Actor& one = *s.actors[0];
        arc::Writer w;
        w(one);
        Actor two;
        arc::Reader rd(w.out);
        rd(two);
        CHECK(rd.ok && two.past.size() == one.past.size() && two.album.size() == one.album.size() && !two.past.empty() && two.past.back().film == one.past.back().film, "the lantern does not survive saving");
        // the way it is told: from the first day to the last, with words that are true of what is shown, and the same life always in the same way
        std::set<std::string> ways, words;
        std::set<int> themes;
        int odd = 0, order = 0, false_ = 0, silent = 0, shots = 0, spoken = 0;
        auto check = [&](const Actor& a) {
            const ReelPlan p = s.planReel(a);
            std::string x{char(p.theme), char(p.tone), char(p.pace), char(p.door), char(p.close)}, y;
            themes.insert(p.theme);
            order += p.shots.empty() || p.shots[0].scene != 0 || p.shots.back().scene != int(a.past.size()) - 1;
            for (size_t k = 0; k < p.shots.size(); k++) {
                const auto& q = p.shots[k];
                const Moment& m = a.past[size_t(q.scene)];
                order += k && q.scene <= p.shots[k - 1].scene;
                x += char(q.scene), x += char(q.lens), x += char(q.turn), x += char(q.cut);
                odd += q.sec < 1.8f || q.sec > 9 || q.says > 3 || q.lens == q.turn, shots++, silent += !q.says;
                for (int i = 0; i < q.says; i++) {
                    const Move w = Move(q.say[size_t(i)][0]);
                    const int arg = q.say[size_t(i)][1];
                    y += char(w), y += char(arg), spoken++;
                    false_ += w == Move::Reel && (arg != m.kind * 4 + m.with || !Stage::rings(m));
                    false_ += w == Move::Past && arg != m.tells;
                    false_ += w == Move::ReelWhen && arg == says::ReelWhen::Last && k + 1 != p.shots.size();
                    false_ += w == Move::ReelTurn && (arg == says::ReelTurn::Back || (arg == says::ReelTurn::But && !(k && m.light() < 0 && a.past[size_t(p.shots[k - 1].scene)].light() > 0)));
                }
            }
            ways.insert(x), words.insert(y);
            CHECK(p.shots.back().say[size_t(p.shots.back().says - 1)][0] == int(Move::ReelEnd) && p.shots[0].say[0][0] == int(Move::ReelOpen), "no beginning or no end");
            const ReelPlan again = s.planReel(a);
            CHECK(again.shots.size() == p.shots.size() && again.theme == p.theme, "the same life is told in another way");
        };
        for (auto& a : s.actors) check(*a);
        printf("lantern: the eight of them: %d scenes shown, %d words\n", shots, spoken);
        for (int k = 0; k < 3000; k++) {                                          // other lives
            Actor& a = *s.actors[size_t(k & 7)];
            const auto kept = a.past;
            const float age = a.e.age;
            a.e.age = s.rng.range(1, 60), a.past.resize(1);
            uint32_t at = uint32_t(std::max(float(s.now()) - a.e.age * 1000, 0.f));
            for (int i = s.rng.below(40); i-- > 0;) {
                Moment m = kept[size_t(s.rng.below(int(kept.size())))];
                m.kind = uint8_t(1 + s.rng.below(6)), m.with = uint8_t(s.rng.below(4)), m.weight = s.rng.range(0.25f, 1.2f), m.other = m.with == Moment::Friend || m.with == Moment::Foe ? s.actors[size_t(s.rng.below(8))]->e.id : -1;
                m.tells = s.rng.below(says::Past::Nothing + 12) - 12, m.tells = std::max(m.tells, -1), m.at = at += uint32_t(s.rng.below(900));
                a.past.push_back(m);
            }
            check(a);
            a.past = kept, a.e.age = age;
        }
        printf("lantern: 3000 lives, %zu different to look at, %zu different in words, %zu themes; %d out of order, %d untrue, %d silent of %d\n", ways.size(), words.size(), themes.size(), order, false_, silent, shots);
        CHECK(ways.size() > 2500 && words.size() > 2500 && themes.size() >= 8 && !odd && !order && !false_, "%zu %zu, %d odd shots, %d out of order, %d untrue", ways.size(), words.size(), odd, order, false_);
    }
    if (on(15)) {  // the press takes whatever is under it, and no more
        const vec3 at{-0.455f, 0.046f, -0.235f};
        auto squeeze = [&](std::vector<std::array<float, 4>> who, const char* name) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(77), s.eye = {0, 0.34f, 0.46f};
            s.build(PIT);
            std::vector<Actor*> k;
            for (auto& w : who) {
                auto a = make(next++, 6200 + uint64_t(k.size()) * 7, 20);
                a->place = mind::AT_PIT;
                k.push_back(&s.spawn(std::move(a), {at.x + w[0], at.y + 0.001f, at.z + w[1]}, 0));
                if (w[2] > 0) { phys::Body& b = s.phys.bodies[size_t(k.back()->body)]; b.q = axisAngle({0, 1, 0}, w[3]) * axisAngle({1, 0, 0}, -PI / 2), b.p = {at.x + w[0], at.y + 0.009f, at.z + w[1]}, k.back()->e.mind.swoon = 60; }
            }
            Tally u;
            run(s, 0.4f, u);
            Fx fx;
            int flat = 0;
            for (int i = 0; i < 360; i++) { s.press(at, {0.07f, 0.06f}, std::max(0.004f, 0.16f - 0.0006f * float(i)), 1 / 60.f, fx), run(s, 1 / 60.f, u); int n = 0; for (auto& a : s.actors) n += a->squash > 0.8f && a->e.dead; flat = std::max(flat, n); }
            printf("  %s: %d flattened;", name, flat);
            for (Actor* a : k) printf(" [%s volume %.2f cause %d]", a->e.dead ? "dead" : "alive", a->e.volume, a->e.toll.cause);
            printf("\n");
            std::vector<float> r;
            for (Actor* a : k) r.push_back(a->e.dead ? -a->e.volume : a->e.volume);
            r.push_back(float(flat));
            return r;
        };
        auto two = squeeze({{-0.02f, 0, 1, 0.f}, {0.02f, 0, 1, 0.f}}, "two lying side by side");
        CHECK(two[2] == 2, "it takes only one of them");
        auto edge = squeeze({{0.0f, 0.050f, 1, 0.f}}, "feet over the edge");
        CHECK(std::fabs(edge[0]) < 0.97f && std::fabs(edge[0]) > 0.2f, "half under it, and nothing or everything is lost: %.2f", edge[0]);
        auto away = squeeze({{0.0f, 0.13f, 1, 0.f}}, "beside it");
        CHECK(away[0] > 0.97f && away[1] == 0, "crushed from afar");
    }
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
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(61), s.eye = {0, 0.34f, 0.46f}, s.podThere = true, s.podP = POD_AT + vec3{0, POD_H.y + POD_T + 0.0005f, 0};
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
        // ---- three against one, six times over
        int holds = 0, held = 0, both = 0, off = 0;
        for (int round = 0; round < 6; round++) {
            Stage q;
            q.tiles = &pool, q.nextId = &next, q.rng = Rng(610 + uint64_t(round)), q.eye = {0, 0.34f, 0.46f};
            q.buildHome(1);
            std::vector<Actor*> g;
            for (int i = 0; i < 4; i++) {
                auto a = make(next++, 5400 + uint64_t(round * 5 + i) * 31, 24);
                a->place = mind::AT_HOME;
                Actor& k = q.spawn(std::move(a), {-0.08f + 0.05f * float(i), 0.001f, i % 2 ? -0.02f : 0.02f}, 0.4f);
                k.e.mind.trait[mind::COWARD] = 0.2f, g.push_back(&k);
            }
            for (int i = 0; i < 3; i++) g[size_t(i)]->gang = 7, g[size_t(i)]->e.mind.trait[mind::CRUEL] = 0.95f, g[size_t(i)]->e.mind.trait[mind::EMPATHY] = 0.05f;
            run(q, 0.5f, t);
            Actor& v = *g[3];
            will::Offer f;
            f.deed = will::D_FIGHT, f.who = v.e.id, f.value = 1, f.at = q.foot(v), f.reach = 0.034f;
            g[0]->fought = -1e3, g[0]->e.mind.relation(v.e.id).heat = 1, g[0]->e.mind.emo[mind::RAGE] = 0.96f;
            g[0]->will.begin(f);
            for (int k = 0; k < 150; k++) { run(q, 0.1f, t); held += v.grabT[0] > 0 || v.grabT[1] > 0, both += v.grabT[0] > 0 && v.grabT[1] > 0; if (v.e.dead) break; }
            holds += q.came[will::D_HOLDARM][0] + q.came[will::D_HOLDARM][1], off += q.came[will::D_HAULOFF][1];
        }
        printf("  three against one: %d holds, an arm held %d, both %d tenths of a second; hauled off %d\n", holds, held, both, off);
        CHECK(held > 10 && both > 0, "nobody holds it");
        // ---- the little room, in his hand: whoever is in it loses his footing, is knocked about, and stays in it as long as it is shut
        {
            phys::Body& pod = s.phys.bodies[size_t(s.podBody)];
            Actor* in[2] = {add(s.podPoint({-0.02f, -POD_H.y + 0.002f, 0})), add(s.podPoint({0.025f, -POD_H.y + 0.002f, 0.005f}))};
            run(s, 2, t);
            const vec3 stood = s.podP;
            CHECK(s.inPod(s.foot(*in[0])) && s.inPod(s.foot(*in[1])), "they do not stand in it");
            for (Actor* a : in) CHECK(a->upAxis.y > 0.9f, "%d fell although nobody touched the room", a->e.id);
            auto hold = [&](vec3 at, quat q) { phys::Body& b = s.phys.bodies[size_t(s.podBody)]; b.held = true, b.through = b.lifted = false, b.grip = {}, b.target = at, b.targetQ = q, b.holdForce = 16, b.holdTorque = 0.6f, b.holdRate = 26, b.holdRateQ = 15, b.wake(); };
            const float hurt0 = in[0]->e.damage() + in[1]->e.damage() + in[0]->e.mind.painTotal() + in[1]->e.mind.painTotal();
            for (int k = 0; k < 20; k++) hold(stood + vec3{0, 0.08f * float(k + 1) / 20, 0}, {}), run(s, 0.05f, t);
            CHECK(std::fabs(s.podP.y - stood.y - 0.08f) < 0.02f, "it cannot be lifted: %.3f", double(s.podP.y - stood.y));
            CHECK(in[0]->upAxis.y > 0.7f || in[1]->upAxis.y > 0.7f, "lifting it gently throws everybody over");
            int down = 0, outside = 0;
            float worst = 0;
            for (int k = 0; k < 160; k++) {
                hold(stood + vec3{0.07f * std::sin(float(k) * 0.38f), 0.10f + 0.03f * std::cos(float(k) * 0.53f), 0}, axisAngle({0, 0, 1}, 0.5f * std::sin(float(k) * 0.21f))), run(s, 0.025f, t);
                for (Actor* a : in) down += a->upAxis.y < 0.8f, outside += !s.inPod(s.boxOf(*a).c, 0.003f);
                worst = std::max(worst, length(s.podA));
            }
            const float hurt1 = in[0]->e.damage() + in[1]->e.damage() + in[0]->e.mind.painTotal() + in[1]->e.mind.painTotal();
            printf("  little room shaken with up to %.0f m/s2: down %.0f %% of the time, hurt %.2f -> %.2f, outside %d\n", double(worst), double(down) / 3.2, double(hurt0), double(hurt1), outside);
            CHECK(down > 25 || hurt1 > hurt0 + 0.5f, "shaken, they stay on their feet, and nothing happens to them");
            CHECK(outside == 0, "got out of the locked room");
            CHECK(hurt1 > hurt0 + 0.05f, "it does not hurt");
            // let go of, askew, a hand's breadth above the desk: it falls, comes to rest on it and does not sink in
            hold(stood + vec3{0, 0.10f, 0}, axisAngle({0, 0, 1}, 0.4f)), run(s, 0.5f, t);
            pod.held = false, pod.wake(), run(s, 4, t);
            float low = 1e9f;
            for (int c = 0; c < 8; c++) low = std::min(low, s.podPoint({(c & 1 ? 1 : -1) * (POD_H.x + POD_T), (c & 2 ? 1 : -1) * (POD_H.y + POD_T), (c & 4 ? 1 : -1) * (POD_H.z + POD_T)}).y);
            printf("  it lies %.2f mm above the desk, moving %.4f m/s, upright %d\n", double(low - DESK_Y) * 1000, double(length(s.phys.bodies[size_t(s.podBody)].v)), s.podUpright());
            CHECK(low - DESK_Y > -0.001f && low - DESK_Y < 0.003f, "it hangs in the air or sinks in");
            CHECK(length(s.phys.bodies[size_t(s.podBody)].v) < 0.01f, "it never comes to rest");
            for (Actor* a : in) CHECK(s.inPod(s.boxOf(*a).c, 0.004f), "%d is not in it any more", a->e.id);
            // the key: open, tipped forwards, everybody slides out; shut again, nobody does
            for (int turn = 0; turn < 2; turn++) {
                hold(stood + vec3{0, 0.10f, 0}, {}), run(s, 1, t);
                s.podOpen = turn == 1, run(s, 0.6f, t);
                CHECK((s.podDoorA > 0.9f) == s.podOpen && (s.podDoorA < 0.02f) == !s.podOpen, "the door does not go where it should: %.2f", double(s.podDoorA));
                for (int k = 0; k < 30; k++) hold(stood + vec3{0, 0.12f, 0}, axisAngle({1, 0, 0}, 1.1f * std::min(1.f, float(k) / 15))), run(s, 0.05f, t);
                int left = 0;
                for (Actor* a : in) left += s.inPod(s.boxOf(*a).c, 0.004f);
                printf("  %s and tipped forwards: %d of 2 still in it\n", turn ? "open" : "locked", left);
                CHECK(turn ? left == 0 : left == 2, "the door does not do what it looks like");
            }
            for (Actor* a : in) s.putAt(*a, stood + vec3{-0.35f, 0, a == in[0] ? -0.1f : -0.2f}, 0);        // out from under it
            s.podOpen = false, hold(stood + vec3{0, 0.004f, 0}, {}), run(s, 1.5f, t), pod.held = false, run(s, 1, t);
            CHECK(s.podShut() && s.podUpright(), "it is not shut: door %.2f, up %.2f at %.3f %.3f %.3f", double(s.podDoorA), double(toMat(s.podQ).c[1].y), double(s.podP.x - stood.x), double(s.podP.y - stood.y), double(s.podP.z - stood.z));
            // over to another part of the world, with whoever is in it
            Stage far;
            far.tiles = &pool, far.nextId = &next, far.rng = Rng(66), far.eye = {0, 0.34f, 0.46f}, far.build(FACTORY);
            Actor* guest = add(s.podPoint({0, -POD_H.y + 0.002f, 0}));
            const int gid = guest->e.id;
            who.pop_back(), run(s, 1, t);
            s.podPass(far, vec3{0, 0.02f, 0.1f} - s.podP + vec3{0, POD_H.y, 0}, mind::AT_LOOSE);
            CHECK(!s.podThere && far.podThere && far.find(gid) && !s.find(gid), "it does not go over with its guest");
            run(far, 2, t);
            if (Actor* k = far.find(gid)) CHECK(far.inPod(far.foot(*k)), "lost on the way");
        }
        // ---- the big house, pushed to and fro: the floor goes, they stay behind and fall
        {
            Stage q;
            q.tiles = &pool, q.nextId = &next, q.rng = Rng(67), q.eye = {0, 0.34f, 0.46f}, q.buildHome(1);
            std::vector<Actor*> g;
            for (int i = 0; i < 5; i++) { auto a = make(next++, 5700 + uint64_t(i) * 31, 24); a->place = mind::AT_HOME; g.push_back(&q.spawn(std::move(a), {-0.10f + 0.05f * float(i), 0.001f, i % 2 ? -0.02f : 0.02f}, 0.4f)); }
            run(q, 1, t);
            int down = 0, out = 0;
            for (int k = 0; k < 80; k++) { q.shakeTo = {k % 8 < 4 ? 0.035f : -0.035f, 0, 0}, run(q, 0.03f, t); for (Actor* a : g) down += a->upAxis.y < 0.5f, out += q.storeyOf(q.foot(*a)) < 0; }
            q.shakeTo = {}, run(q, 2, t);
            printf("  house pushed about: down %.0f %% of the time, outside %d, at rest %.2f mm off\n", double(down) / 4, out, double(length(q.shakeP)) * 1000);
            CHECK(down > 20 && out == 0 && length(q.shakeP) < 0.002f, "the house does not carry them as it should");
        }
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
        openAssets();
        Voices voices;
        CHECK(voices.open(), "no voices");
        {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.eye = {0, 0.34f, 0.46f};
            voices.give(s);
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
                for (const SoundReq& r : fx.sounds) if (r.id == Snd::Count && r.clip == -2) { if (r.who == h.e.id) until = std::min(until, now); }      // broken off by pain: that is the end of a sentence and no new one
                else if (r.id == Snd::Count) {
                    const double end = now + double((r.line ? r.line->sec : voices.bank[r.clip].sec) / r.pitch);
                    if (r.who == h.e.id) said++, own += now < until - 0.05, until = end;
                    else others += now < until - 0.12;
                    any = std::max(any, end);
                }
            }
            printf("  over the press for 90 s: %d utterances, %d into its own words, %d of others into them\n", said, own, others);
            CHECK(said > 5 && own <= 2 && others <= 2, "they talk over each other: %d into its own words, %d of others into them", own, others);      // a conversation that has waited for three seconds goes on: Stage::turnIn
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
        auto schemes = [&] { return total[will::D_TRAP] + total[will::D_PLOT] + total[will::D_STAB] + total[will::D_HUMILIATE]; };
        for (int round = 0; round < 9 || (round < 18 && !schemes()); round++) {      // each of them alone is rare: one or two in sixty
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
                if (k == 1 || k == 3) h.tool = 1;              // an empty hand that only comes closer frightens nobody
                run(s, 7, t, h);
                for (auto& a : s.actors) if (!a->e.dead && a->e.mind.emo[mind::FEAR] > 0.2f) kinds[int(a->e.mind.nerve())]++;
            }
            for (int d = 0; d < will::DEED_COUNT; d++) total[d] += s.counts[d], fine[d] += s.came[d][1];
            for (auto& a : s.actors) dead += a->e.dead, fell += foot_(s, *a) > 0.03f;
        }
        printf("fear: run %d freeze %d give up %d stand %d others first %d | on the press %d, dead %d of 90\n", kinds[0], kinds[1], kinds[2], kinds[3], kinds[4], fell, dead);
        printf("  deeds: ");
        for (int d = 0; d < will::DEED_COUNT; d++) if (total[d]) printf("%s %d/%d  ", will::name(will::Deed(d)), fine[d], total[d]);
        printf("\n");
        CHECK(kinds[0] && kinds[1] && kinds[2] && kinds[3] && kinds[4], "everybody fears alike");
        for (int d : {will::D_FLEE, will::D_NURSE, will::D_SHIELD, will::D_OFFER}) CHECK(total[d], "nobody ever did: %s", will::name(will::Deed(d)));
        CHECK(schemes(), "nobody schemes");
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
        Tally u = t;                               // the whole minute counts: one fight over the food is a third of these last seconds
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
    if (on(34)) {  // stripped of everything, begging the human, and pain that takes the whole body
        Tally t;
        // ---- before all the others
        int floored = 0, jeer = 0, sorry = 0, wails = 0, hid = 0, hated = 0, told = 0, bullied = 0, drops = 0, stood = 0;
        float tears = 0, ashamed = 0, joy0 = 0, joy1 = 0, strain0 = 0, strain1 = 0;
        for (int k = 0; k < 6; k++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(700 + uint64_t(k)), s.eye = {0, 0.2f, 0.5f};
            s.buildHome(1);
            for (int i = 0; i < 9; i++) {
                auto a = make(next++, 41000 + 100 * uint64_t(k) + uint64_t(i), 20);
                a->place = mind::AT_HOME;
                s.spawn(std::move(a), {-0.09f + 0.045f * float(i % 5), 0.002f, -0.02f + 0.05f * float(i / 5)}, i < 5 ? 0.f : 3.1f);
            }
            run(s, 2, t);
            Actor& v = *s.actors[2];
            if (k & 1) v.e.mind.trait[mind::SHAMEFUL] = 0.9f, v.e.mind.trait[mind::BRAVADO] = 0.1f;       // half of them are of the kind that cannot bear to be looked at
            for (auto& a : s.actors) if (a.get() != &v) a->e.mind.phys[mind::CORTISOL] = 0.5f, a->e.mind.emo[mind::DISTRESS] = 0.4f;
            for (auto& a : s.actors) if (a.get() != &v) joy0 += a->e.mind.emo[mind::JOY], strain0 += a->e.mind.phys[mind::CORTISOL];
            Fx fx;
            v.will.drop(), v.will.chained = 0, v.think = 1;            // not on its way up the stairs just now: that is not the sleeve's doing
            run(s, 0.3f, t);
            s.strip(v, fx, true);
            const vec3 p0 = s.foot(v);
            float up = 0;
            for (int q = 0; q < 12; q++) run(s, 1.01f / 60, t), up = std::max(up, s.foot(v).y - p0.y);
// whoever stands on a stair, or on somebody, has something else under its feet than the floor
            if (p0.y < 0.010f) { floored++; CHECK(up < 0.012f, "its own sleeve throws it %.0f mm into the air", 1000.0 * double(up)); }
            float cry = 0, red = 0;
            std::map<int, float> glad;
            for (int q = 0; q < 9; q++) { for (int f = 0; f < 60; f++) { run(s, 1.01f / 60, t); int n = 0; for (auto& d : s.fluids.drops) n += d.kind == 1; drops = std::max(drops, n); }
                for (auto& a : s.actors) if (a.get() != &v) glad[a->e.id] = std::max(glad[a->e.id], a->e.mind.emo[mind::JOY]);
                cry = std::max(cry, v.e.mind.phys[mind::TEARS]), red = std::max(red, v.e.mind.emo[mind::SHAME]);}
            for (auto& [id, x] : glad) joy1 += x;
            for (auto& a : s.actors) if (a.get() != &v) strain1 += a->e.mind.phys[mind::CORTISOL];
            run(s, 45, t);
            tears += cry / 6, ashamed += red / 6, wails += s.wailed_, jeer += s.jeered_, sorry += s.worried_, hid += s.hid_, hated += s.hated_, told += s.gossips_, bullied += s.picked_, stood += s.defended_;
        }
        CHECK(floored >= 4, "only %d of 6 stood on the floor", floored);
        printf("stripped: tears %.2f shame %.2f, wailed %d, %d tears in the air; laughed %d, sorry %d, stood up %d, told on %d, picked on %d, hid %d, hates him %d/6; joy %.2f -> %.2f, strain %.3f -> %.3f\n", double(tears), double(ashamed), wails, drops, jeer, sorry, stood, told, bullied, hid, hated, double(joy0 / 48), double(joy1 / 48), double(strain0 / 48), double(strain1 / 48));
        CHECK(tears > 0.7f && ashamed > 0.75f && wails >= 6, "it hardly minds: tears %.2f shame %.2f", double(tears), double(ashamed));
        CHECK(drops > 5, "no tears to be seen: %d", drops);
        CHECK(jeer > 2 * sorry && sorry > 0, "laughed %d, sorry %d", jeer, sorry);
        CHECK(told > 0 && bullied > 0 && hid > 0, "told %d, bullied %d, hid %d", told, bullied, hid);
        CHECK(joy1 > joy0 && strain1 < 0.95f * strain0, "laughing does them no good");
        {   // the same thing done to three hundred of them: not one like the other
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(77);
            s.buildHome(0);
            int hate = 0, hide = 0, thick = 0;
            float hands = -9;
            for (int i = 0; i < 300; i++) {
                auto a = make(next++, 52000 + uint64_t(i), 12);
                a->place = mind::AT_HOME;
                s.stripped(*a, -1), hate += a->bare.hates, hide += a->bare.hide > 0, thick += a->bare.deep < 0.6f;
                if (a->bare.hates) hands = std::max(hands, a->e.mind.trust);
            }
            printf("  of 300: %d hate him for it, %d hide, %d hardly mind\n", hate, hide, thick);
            CHECK(hate > 40 && hate < 200 && hide > 90 && hide < 285 && thick < 60 && hands < -0.5f, "hate %d hide %d thick %d trust %.2f", hate, hide, thick, double(hands));
        }
        // ---- to the human
        int beg = 0, sworn = 0, called = 0, silent = 0, firm = 0, loose = 0, throes[12] = {}, writhes = 0, spasms = 0, out = 0;
        std::set<int> ways;
        float spin = 0, still = 0;
        int spins = 0;
        for (int k = 0; k < 5; k++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(800 + uint64_t(k)), s.eye = {0, 0.2f, 0.5f};
            s.buildHome(2);
            for (int i = 0; i < 10; i++) {
                auto a = make(next++, 43000 + 100 * uint64_t(k) + uint64_t(i), 20);
                a->place = mind::AT_HOME;
                s.spawn(std::move(a), {-0.12f + 0.055f * float(i % 5), 0.002f, -0.03f + 0.07f * float(i / 5)}, 0);
            }
            run(s, 1, t);
            Hand h;
            h.there = true, h.p = {0, 0.10f, 0.05f}, h.tool = k & 1 ? 3 : 1;      // his own scissors, his own knife
            run(s, 0.05f, t, h);
            for (auto& a : s.actors) s.feel(*a, k & 1 ? mind::S_KNIFE_CUT : mind::S_CUT, 1, -1, h.p, mind::P_BELLY);
            for (int q = 0; q < 14 * 6; q++) {
                run(s, 1.f / 6, t, h);
                for (auto& a : s.actors) {
                    if (a->e.mind.ordeal.rules()) spin += length(s.phys.bodies[size_t(a->body)].w), spins++, still += length(s.phys.bodies[size_t(a->body)].w) < 1.0f;
                    if (a->e.mind.ordeal.tier() >= 3 && a->order.left > 0) ways.insert(int(a->order.act));
                    out += a->e.mind.out();
                }
            }
            for (auto& a : s.actors) if (a->oath.left > 0) (a->oath.firm > 0.5f ? firm : loose)++;
            called += s.outcries_, beg += s.implored_, sworn += s.sworn_, writhes += s.writhes_, spasms += s.spasms_;
            for (int i = 0; i < 12; i++) throes[i] += s.throes_[i];
        }
        int kinds = 0;
        for (int n : throes) kinds += n > 0;
        printf("hurt by the human: called to him %d times, begged %d, swore %d (%d mean it, %d do not); %d kinds of throes, %zu gestures, turning at %.1f rad/s, still %.0f%%, %d spasms, senseless %.1f%% of the time\n", called, beg, sworn, firm, loose, kinds, ways.size(), double(spin / float(std::max(spins, 1))), 100.0 * double(still) / std::max(spins, 1), spasms, 100.0 * out / (50 * 84));
        CHECK(called > 60 && beg > 20 && beg < called && sworn > 4, "called %d begged %d swore %d", called, beg, sworn);
        CHECK(firm > 0 && loose > 0, "firm %d loose %d", firm, loose);
        CHECK(kinds >= 11 && ways.size() >= 14, "throes %d gestures %zu", kinds, ways.size());
        CHECK(spin > 3.0f * float(spins) && still < 0.2f * float(spins), "it does not fight: %.2f rad/s", double(spin / float(std::max(spins, 1))));
        CHECK(out < 50 * 84 * 4 / 100, "they faint: %d", out);
        (void)silent;
        {   // in the hand it fights as well
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5);
            s.buildHome(0);
            auto a = make(next++, 44001, 20);
            a->place = mind::AT_HOME;
            s.spawn(std::move(a), {0, 0.002f, 0}, 0);
            Actor& v = *s.actors[0];
            phys::Body& b = s.phys.bodies[size_t(v.body)];
            v.held = b.held = true, b.target = {0, 0.2f, 0}, b.holdForce = 4, b.holdTorque = 0.10f, b.holdRate = 30, b.holdRateQ = 16;
            run(s, 1, t);
            s.feel(v, mind::S_TEAR, 1, -1, {}, mind::P_ARM_L);
            float w = 0;
            for (int i = 0; i < 60 * 3; i++) run(s, 1.f / 60, t), w += length(b.w) / 180;
            printf("  held: %d jerks in 3 s, %.1f rad/s, %.0f mm from the hand, called %d\n", s.writhes_, double(w), 1000.0 * double(length(b.p - b.target)), s.outcries_);
            CHECK(s.writhes_ > 12 && w > 1.5f && length(b.p - b.target) < 0.03f && s.outcries_ > 0, "it hangs there: %d, %.2f", s.writhes_, double(w));
        }
        {   // a word is a word, or it is not
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(9), s.eye = {0, 0.2f, 0.5f};
            s.buildHome(2);
            for (int i = 0; i < 12; i++) {
                auto a = make(next++, 45000 + uint64_t(i), 25);
                a->place = mind::AT_HOME, a->e.mind.trait[mind::TEMPER] = 0.9f, a->e.mind.trait[mind::DOMINANT] = 0.9f, a->e.mind.trait[mind::EMPATHY] = 0.1f, a->e.mind.need[mind::N_FREEDOM] = 0.9f;
                a->oath.what = 7, a->oath.left = 100 + 10 * float(i), a->oath.firm = i & 1 ? 0.95f : 0.05f;
                s.spawn(std::move(a), {-0.12f + 0.055f * float(i % 5), 0.002f, -0.04f + 0.04f * float(i / 5)}, 0);
            }
            std::vector<int> f, l;
            for (auto& a : s.actors) (a->oath.firm > 0.5f ? f : l).push_back(a->e.id);
            int brokeF = 0, brokeL = 0;
            std::map<int, float> was;
            for (int q = 0; q < 95; q++) {
                for (auto& a : s.actors) was[a->e.id] = a->oath.left;
                std::map<int, int> did;
                for (auto& a : s.actors) did[a->e.id] = a->will.busy ? int(a->will.now.deed) : -1;
                run(s, 1, t);
                for (auto& a : s.actors) if (was[a->e.id] > 2 && a->oath.left <= 0 && !a->e.dead) (std::find(f.begin(), f.end(), a->e.id) != f.end() ? brokeF : brokeL)++, printf("    %d broke it at %d s: before %s, now %s\n", a->e.id, q, did[a->e.id] < 0 ? "-" : will::name(will::Deed(did[a->e.id])), a->will.busy ? will::name(a->will.now.deed) : "-");
            }
            run(s, 130, t);
            printf("  sworn: %d of 6 who meant it broke it, %d of 6 who did not; kept to the end %d\n", brokeF, brokeL, s.oathKept_);
            CHECK(brokeF < brokeL && s.oathKept_ > 0, "meant %d, not meant %d", brokeF, brokeL);
        }
        {   // whoever is ill or hurt gets something to eat brought
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(11), s.eye = {0, 0.2f, 0.5f};
            s.buildHome(1);
            for (int i = 0; i < 6; i++) {
                auto a = make(next++, 46000 + uint64_t(i), 25);
                a->place = mind::AT_HOME, a->e.mind.trait[mind::EMPATHY] = 0.95f, a->e.mind.need[mind::N_FOOD] = i ? 0.05f : 0.8f;
                if (i & 1) a->purse = {0, 0.8f};
                s.spawn(std::move(a), {-0.06f + 0.045f * float(i % 3), 0.002f, -0.02f + 0.05f * float(i / 3)}, 0);
            }
            s.crumbs.push_back({{0.05f, 0.002f, 0.06f}, 1.5f});
            Fx fx;
            s.queue(*s.actors[1], will::D_NURSE, s.actors[0]->e.id, -1, true, s.foot(*s.actors[0]), 0.041f);
            s.queue(*s.actors[2], will::D_NURSE, s.actors[0]->e.id, -1, true, s.foot(*s.actors[0]), 0.041f);
            run(s, 60, t);
            printf("  nurses: went for food %d times, brought it %d times, the sick one is at %.2f\n", s.fetched_, s.brought_, double(s.actors[0]->e.mind.need[mind::N_FOOD]));
            CHECK(s.fetched_ > 0 && s.brought_ > 0, "nobody brings food: %d %d", s.fetched_, s.brought_);
        }
        {   // no will left: what brings it back
            auto until = [&](int how) {
                float sum = 0;
                for (int i = 0; i < 20; i++) {
                    mind::Mind m;
                    m.birth(61000 + uint64_t(i), false);
                    mind::Context c;
                    c.place = mind::AT_HOME, c.privacy = 1;
                    m.emo[mind::DESPAIR] = m.mood[mind::DESPAIR] = 0.95f;
                    float q = 0;
                    for (; q < 1500 && !m.kindled; q += 1.f / 30) {
                        c.dt = 1.f / 30;
                        const int k = int(q * 30);
                        if (how == 1 && k % (30 * 12) == 0) m.feel(mind::S_TALKED, 0.8f, 7);
                        if (how == 2) m.emo[mind::JOY] = std::max(m.emo[mind::JOY], 0.5f);
                        m.tick(c);
                    }
                    sum += q / 20;
                }
                return sum;
            };
            const float alone = until(0), talk = until(1), glad = until(2);
            printf("  no will left: back after %.0f s by itself, %.0f s with somebody to talk to, %.0f s when it has something to be glad of\n", double(alone), double(talk), double(glad));
            CHECK(alone < 700 && alone > 60 && talk < 0.8f * alone && glad < 0.5f * alone, "alone %.0f talk %.0f glad %.0f", double(alone), double(talk), double(glad));
        }
    }
    if (on(35)) {  // what one of them makes of another: only what can be seen and heard, never what goes on inside; and what follows from it with a stranger
        using namespace mind;
        struct Pair { Stage s; Actor *a, *b; };
        auto pair = [&](vec3 at, uint64_t k = 0) {
            auto q = std::make_unique<Pair>();
            Stage& s = q->s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(3 + k), s.eye = {0, 0.34f, 0.46f}, s.build(PIT);
            for (int i = 0; i < 2; i++) {
                auto x = make(next++, 71000 + k * 31 + uint64_t(i) * 7, 24);
                x->place = AT_PIT, x->tour.rest = 500;
                (i ? q->b : q->a) = &s.spawn(std::move(x), i ? at : vec3{0, 0.001f, -0.15f}, i ? 3.14159f : 0);       // face to face
            }
            return q;
        };
        auto look = [](Pair& q, int n = 14) { for (int i = 0; i < n; i++) q.s.looks(*q.a, 1); return q.a->regards(q.b->e.id); };
        const vec3 before{0, 0.001f, 0}, behind{0, 0.001f, -0.30f};
        auto weeps = [](Actor& b) { b.a.mien = Mien::Bawling, b.e.mind.phys[TEARS] = 1; };
        {
            auto q = pair(before); weeps(*q->b);
            q->a->e.mind.trait[EMPATHY] = 0.6f;
            const Glimpse* g = look(*q);
            printf("  before its eyes, weeping: sad %.2f, sure %.2f, plight %.2f\n", g ? double(g->sad) : -1, g ? double(g->sure) : -1, g ? double(g->plight()) : -1);
            CHECK(g && g->sad > 0.6f && g->sure > 0.4f && g->plight() > 0.4f, "does not see it weep");
        }
        {
            auto q = pair(behind); weeps(*q->b);
            const Glimpse* g = look(*q);
            CHECK(!g, "sees behind its back");
            q->s.overhears(*q->b, Voice::Sob, 0.8f);
            g = q->a->regards(q->b->e.id);
            printf("  behind its back, sobbing: sad %.2f, sure %.2f\n", g ? double(g->sad) : -1, g ? double(g->sure) : -1);
            CHECK(g && g->sad > 0.4f && g->sure < 0.5f, "does not hear it sob");
        }
        {
            auto q = pair(before); weeps(*q->b);
            phys::Static w;
            w.c = {0, 0.05f, -0.075f}, w.h = {0.10f, 0.05f, 0.004f}, w.id = ST_WALL;
            q->s.phys.statics.push_back(w);
            CHECK(!look(*q), "sees through a wall");
            q->s.phys.statics.back().id = ST_GLASS;
            CHECK(look(*q), "does not see through glass");
        }
        {
            auto q = pair(before); weeps(*q->b);
            for (auto& e : q->a->e.eye) e.gone = true;
            CHECK(!look(*q), "sees without eyes");
        }
        {   // a brave face: nobody is told what is behind it
            auto q = pair(before);
            Mind& m = q->b->e.mind;
            q->b->a.mien = Mien::Smile, m.phys[TEARS] = 0, m.emo[SADNESS] = m.emo[GRIEF] = m.emo[RAGE] = 1, m.hunger = 15, m.need[N_FOOD] = 1;
            const Glimpse* g = look(*q);
            printf("  rage, grief and hunger behind a smile: looks sad %.2f, angry %.2f, hungry %.2f, glad %.2f\n", double(g->sad), double(g->angry), double(g->hungry), double(g->glad));
            CHECK(g && g->sad < 0.1f && g->hungry < 0.1f && g->glad > 0.3f, "looks into its head");
            q->s.betrays(*q->b, says::State::Hungry);
            CHECK(q->a->regards(q->b->e.id)->hungry > 0.5f, "does not listen");
        }
        {   // the same stranger in tears, and four kinds of character
            const char* WHO[] = {"kind", "curious", "shy", "cruel"};
            int did[4][4] = {};                         // asks or comforts, looks on, keeps away, mocks or hurts
            for (int w = 0; w < 4; w++) for (int k = 0; k < 12; k++) {
                auto q = pair({0, 0.001f, -0.04f}, uint64_t(k) + 1);
                Mind& m = q->a->e.mind;
                auto& T = m.trait;
                m.need[N_FOOD] = 0.1f, m.hunger = 0;
                T[EMPATHY] = 0.2f, T[CRUEL] = 0.1f, T[SOCIAL] = 0.4f, T[CURIOUS] = 0.4f, T[SELFISH] = 0.5f, T[TOUCHY] = 0.4f, T[TEMPER] = 0.4f;
                if (w == 0) T[EMPATHY] = 0.9f, T[SELFISH] = 0.1f, T[SOCIAL] = 0.7f, m.social = 0.7f;
                if (w == 1) T[CURIOUS] = 0.95f, T[SOCIAL] = 0.15f, T[IMPULSE] = 0.1f, T[PATIENT] = 0.8f, T[TALKATIVE] = 0.1f;
                if (w == 2) T[EMPATHY] = 0.05f, T[SOCIAL] = 0.05f, T[TOUCHY] = 0.9f, T[COWARD] = 0.9f, T[CURIOUS] = 0.05f, T[TALKATIVE] = 0.05f, T[SELFISH] = 0.9f, T[DOMINANT] = 0.05f;
                if (w == 3) T[EMPATHY] = 0.02f, T[CRUEL] = 0.95f, T[DOMINANT] = 0.9f, T[POLITE] = 0.02f, T[SELFISH] = 0.95f, T[BRAVADO] = 0.9f;
                q->s.character(*q->a), q->a->will.made = true, q->a->will.mark.fill(0);          // its character alone, without ways of its own (test_ways looks at those)
                Tally t2;
                for (int i = 0; i < 20; i++) {
                    q->b->e.mind.emo[SADNESS] = 0.9f, q->b->e.mind.phys[TEARS] = std::max(q->b->e.mind.phys[TEARS], 0.7f);
                    run(q->s, 0.5f, t2);
                    if (!q->a->will.busy || q->a->will.now.who != q->b->e.id) continue;
                    const will::Deed d = q->a->will.now.deed;
                    const int c = d == will::D_ASK || d == will::D_COMFORT || d == will::D_CONSOLE || d == will::D_HELP || d == will::D_CALL || d == will::D_HUG ? 0 : d == will::D_EYE || d == will::D_WATCH ? 1 : d == will::D_KEEPOFF || d == will::D_FLEE || d == will::D_RETREAT ? 2 : will::stanceOf(d) == will::Stance::Hostile || d == will::D_LOOT || d == will::D_ROB ? 3 : -1;
                    if (c >= 0) { did[w][c]++; break; }
                }
            }
            for (int w = 0; w < 4; w++) printf("  %-8s before a stranger in tears: asks or comforts %d, looks on %d, keeps away %d, mocks or hurts %d of 12\n", WHO[w], did[w][0], did[w][1], did[w][2], did[w][3]);
            CHECK(did[0][0] >= 8 && did[0][3] == 0, "the kind one does not care: %d", did[0][0]);
            CHECK(did[1][1] >= 5, "the curious one does not look: %d", did[1][1]);
            CHECK(did[2][2] >= 5 && did[2][0] <= 2, "the shy one does not keep away: %d", did[2][2]);
            CHECK(did[3][0] <= 1 && did[3][3] >= 3, "the cruel one: %d %d", did[3][0], did[3][3]);
        }
        {   // what the others know is only supposed: from having seen them stand by, or told them
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.build(HOME);
            for (int i = 0; i < 4; i++) s.spawn(make(next++, 700 + uint64_t(i), 60.f), {0.05f * float(i), 0.001f, 0}, 0);
            Actor &a = *s.actors[0], &thief = *s.actors[1], &by = *s.actors[2], &far = *s.actors[3];
            const int N = says::News::Thief, id = thief.e.id;
            s.learnt(a, Ken::Deed, id, N, {}, true, -1), s.reckon(a, N, id, by.e.id);
            CHECK(s.reckons(a, N, id, by.e.id) && s.reckons(a, N, id, id) && !s.reckons(a, N, id, far.e.id), "who is taken to know it");
            s.learnt(far, Ken::Deed, id, N, {}, true, -1);
            CHECK(!s.reckons(a, N, id, far.e.id), "looked into its head");
            s.learnt(by, Ken::Deed, id, N, {}, false, far.e.id);
            CHECK(s.reckons(by, N, id, far.e.id), "has forgotten who told it");
        }
        {   // whoever slips out of sight is lost: one that is after him looks where he saw him last, and gives up
            int lost = 0, hit = 0;
            for (uint64_t r = 0; r < 4; r++) {
                auto q = pair(before, r + 40);
                look(*q);
                will::Offer f;
                f.deed = will::D_FIGHT, f.who = q->b->e.id, f.at = q->s.foot(*q->b), f.reach = 0.034f, f.value = 1;
                q->a->e.mind.emo[mind::RAGE] = 0.9f, q->a->will.drop(), q->a->will.begin(f), q->a->think = 60;
                q->s.putAt(*q->b, vec3{0.02f, 0.001f, -0.62f}, 0);                  // behind its back, and far
                const float was = q->a->e.mind.painTotal() + q->b->e.mind.painTotal();
                for (int i = 0; i < 24 && !q->s.lostSight_; i++) { Tally t2; q->b->think = 60, run(q->s, 0.5f, t2); }
                lost += q->s.lostSight_ > 0, hit += q->b->e.mind.painTotal() > was + 0.05f;
            }
            printf("  out of sight: %d of 4 lost, %d beaten all the same\n", lost, hit);
            CHECK(lost >= 3 && hit == 0, "it knows where he is without seeing him: %d %d", lost, hit);
        }
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    printf("stage: %s, %.0f ms\n", bad ? "FAILED" : "ok", ms);
    return bad != 0;
}
