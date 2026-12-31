// Do word, face, hands and deed go together, for hours, whatever happens to them? (REQUIREMENTS 399, 402 to 406, 557.) Everything that
// does not is counted and named; the test wants none. Whoever hides something for a reason of his own is not counted: that is meant.
#include "why.h"
#include "voices.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

#include "core/util.h"
#include "game/rules.h"
#include "game/stage.h"

using namespace mind;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// What may follow a question. Danger, an end or a remark on what is happening right there may always come between.
static const std::map<Move, std::set<Move>> ANSWERS = {
    {Move::AskName, {Move::MyName, Move::AskName /* you first */, Move::WontTell, Move::Scoff, Move::Retort}},
    {Move::AskState, {Move::State, Move::WontTell, Move::Scoff, Move::Retort, Move::LetItBe}},
    {Move::AskPast, {Move::Past, Move::Tide, Move::PastAt, Move::When, Move::WontTell, Move::DontKnow, Move::Tale, Move::LetItBe, Move::State}},      // "what happened?" "it hurts so much"
    {Move::AskSource, {Move::Source, Move::WontTell, Move::DontKnow}},
    {Move::AskWhere, {Move::Where, Move::DontKnow, Move::WontTell}},
    {Move::AskGo, {Move::Going, Move::WontTell, Move::DontKnow}},
    {Move::AskDoing, {Move::Doing, Move::WontTell}},
    {Move::AskFelt, {Move::PastFelt, Move::WontTell, Move::LetItBe}},
    {Move::AskThen, {Move::PastEnd, Move::PastFelt, Move::PastAt, Move::WontTell, Move::DontKnow}},
    {Move::AskView, {Move::View, Move::WontTell, Move::DontKnow}},
    {Move::Propose, {Move::Agree, Move::Decline, Move::Counter, Move::WontTell, Move::Scoff}},
    {Move::AskItem, {Move::Give, Move::Deny, Move::Trade, Move::Lack}},
    {Move::Trade, {Move::Deal, Move::NoDeal, Move::Counter}},
    {Move::Invite, {Move::InviteBack, Move::State}}, {Move::Secret, {Move::SecretBack}}, {Move::IntroAsk, {Move::Intro, Move::IntroBack, Move::WontTell, Move::MyName}},
    {Move::Accuse, {Move::Admit, Move::DenyIt, Move::Excuse, Move::Retort, Move::Blame, Move::QuarBack}}, {Move::Quar, {Move::QuarBack, Move::Quar, Move::Excuse, Move::Admit, Move::Retort}},
    {Move::Mourn, {Move::MournBack}}, {Move::OfHuman, {Move::OfHumanBack, Move::OfHuman}}, {Move::Odd, {Move::OddBack, Move::Odd}},
};
static const std::set<Move> ALWAYS = {Move::BreakOff, Move::NoTalk, Move::Bye, Move::ByeBack, Move::Warn, Move::Aizuchi, Move::Pain, Move::Alarm, Move::Wind, Move::Ill, Move::Dread, Move::Grasp, Move::Echo, Move::AndYou, Move::Count, Move::Odd, Move::Stand, Move::Prey, Move::Doing, Move::Care};

int main(int argc, char** argv) {
    openAssets();
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    const float minutes = argc > 2 ? float(atof(argv[2])) : 14;
    const uint64_t seed = argc > 3 ? strtoull(argv[3], nullptr, 10) : 0;
    TilePool pool;
    auto voices = std::make_unique<Voices>();
    CHECK(voices->open(), "no voices");
    int next = 1;
    for (int p = 0; p < 4; p++) {            // at home in peace; at home, and much goes wrong; the pit; the works
        if (part >= 0 && p != part) continue;
        std::map<std::string, int> why;
        int leaves = 0, stays = 0, questions = 0, right = 0, lines = 0, talks = 0, gestures = 0;
        std::map<std::string, int> wrong;
        Stage::Slips sum;
        float watched = 0;
        for (int rep = 0; rep < 2; rep++) {
            Stage s;
            s.tiles = &pool, s.nextId = &next, s.rng = Rng(uint64_t(900 + p * 10 + rep) + seed * 1000);
            voices->give(s);
            const int site = p < 2 ? HOME : p == 2 ? PIT : FACTORY;
            if (site == HOME) s.buildHome(2, false); else s.build(site);
            for (int i = 0; i < 10; i++) {
                auto a = std::make_unique<Actor>();
                a->e.birth(next++, 7100 + seed * 7919 + uint64_t(i + rep * 17 + p * 41) * 131, i % 20, 0.6f);
                a->e.months = 20 + 6 * float(i), a->e.mind.social = 0.3f + 0.05f * float(i), a->place = site == HOME ? AT_HOME : site == PIT ? AT_PIT : AT_LOOSE;
                a->purse = {i & 1 ? 0.6f : 0.f, i % 3 ? 0.9f : 0.1f};
                s.spawn(std::move(a), {-0.20f + 0.042f * float(i), site == HOME ? s.plan().level(0) : 0, site == HOME ? 0.02f : site == PIT ? -0.2f : -0.12f}, 0.6f * float(i % 5 - 2));
            }
            s.eye = {0, 0.15f, 0.5f}, s.lens = {0, 0.05f, 0};
            std::map<uint64_t, std::pair<int, Line>> last;
            std::map<uint64_t, float> when;
            float t = 0;          // who spoke last between these two, and what
            std::map<uint64_t, std::pair<int, float>> gone;       // who has said that it has to go
            s.onLine = [&](const Actor& a, const Actor& o, const Line& l) {
                const uint64_t key = uint64_t(std::min(a.e.id, o.e.id)) << 32 | uint64_t(std::max(a.e.id, o.e.id));
                lines++;
                if (auto g = gone.find(key); g != gone.end()) { if (g->second.first == a.e.id && t - g->second.second < 4) { stays++; if (getenv("SLIP")) printf("STAYS %d to %d, %.1f s after it: %s %d, at %s\n", a.e.id, o.e.id, double(t - g->second.second), l.move < Move::Count ? says::NAMES[int(l.move)] : "topic", l.arg, will::name(a.will.now.deed)); } gone.erase(g); }
                if (l.move == Move::BreakOff && l.arg == says::BreakOff::Need) gone[key] = {a.e.id, t}, leaves++;
                if (auto q = last.find(key); q != last.end() && t - when[key] < 9) {
                    if (const auto w = ANSWERS.find(q->second.second.move); w != ANSWERS.end() && q->second.first != a.e.id) {
                        questions++;
                        const bool ails = l.move == Move::State && (l.arg == says::State::Pain || l.arg == says::State::Bleeding);         // in too much pain to answer, and says so: Stage::instead
                        if (w->second.count(l.move) || ALWAYS.count(l.move) || ails) right++;
                        else wrong[std::string(says::NAMES[int(q->second.second.move)]) + " > " + (l.move < Move::Count ? says::NAMES[int(l.move)] : "?")]++;
                    }
                } else talks++;
                last[key] = {a.e.id, l}, when[key] = t;
            };
            for (int i = 0; i < int(minutes * 30 * 60); i++) {
                Fx fx;
                t = float(i) / 60;
                Hand h;
                if (p >= 1 && i % (60 * 40) == 60 * 25) {           // something happens to one of them: struck, robbed, cut, praised, a death
                    const int k = i / (60 * 40), n = int(s.actors.size());
                    Actor &a = *s.actors[size_t(k * 7 % n)], &b = *s.actors[size_t((k * 7 + 3) % n)];
                    if (!a.e.dead && !b.e.dead && &a != &b) switch (k % 6) {
                        case 0: s.feel(a, S_PUNCHED, 0.7f, b.e.id, s.shoulder(b)); break;
                        case 1: s.feel(a, S_ROBBED, 0.8f, b.e.id, s.shoulder(b)); break;
                        case 2: a.e.gouge({4, 40, 6}, 3, true), s.feel(a, S_CUT, 0.8f, -1, s.shoulder(a)); break;
                        case 3: s.feel(a, S_HELPED, 0.8f, b.e.id, s.shoulder(b)); break;
                        case 4: s.feel(a, S_MOCKED, 0.8f, b.e.id, s.shoulder(b)); break;
                        default: if (k > 6 && n > 7) s.kill(b, fx);
                    }
                    if (b.will.busy && b.will.now.who == a.e.id) b.will.drop();
                    s.slips = {};                                   // that was us
                }
                if (p >= 1 && std::fmod(t, 75.f) > 60) h.there = true, h.p = {0.1f * std::sin(t), 0.10f, 0.05f};       // and now and then the giant reaches in
                s.fluids.clearFrame(), s.tick(1.f / 60, h, fx, nullptr), watched += 1.f / 60;
                if (s.slips.all() > 0) {
                    why[s.slippage]++, gestures++;
                    if (getenv("SLIP")) for (auto& x : s.actors) if (x->heart.slip < -2.9f) {
                        const will::Will& w = x->will;
                        printf("SLIP %d %s | %s for %s meant%d pull %.2f since %.1f/%.1f t %.1f sour %.1f ease %.2f pain %.2f/%.2f rules%d kind %s chained %d talk%d\n", x->e.id, s.slippage.c_str(), will::name(w.now.deed), w.now.why < will::Want::Count ? will::name(w.now.why) : "-", w.now.meant, double(w.pull(x->e.mind, w.now)), double(w.since), double(w.span), double(w.t), double(w.sour), double(w.wants.ease), double(x->heart.score[size_t(heart::Feel::Pain)]), double(x->e.mind.painTotal()), x->e.mind.ordeal.rules(), will::name(w.kind), w.chained, x->speaking > 0);
                    }
                    sum.face += s.slips.face, sum.hand += s.slips.hand, sum.words += s.slips.words, sum.deed += s.slips.deed, sum.ledger += s.slips.ledger, s.slips = {};
                }
            }
        }
        printf("part %d, %.0f min of ten each: face %d, hands %d, words %d, deed %d, ledger %d; %d lines in %d pairs, %d questions, %d answered to the point\n", p, watched / 60, sum.face, sum.hand, sum.words, sum.deed, sum.ledger, lines, talks, questions, right);
        std::vector<std::pair<int, std::string>> l;
        for (auto& [k, n] : why) l.push_back({n, k});
        std::sort(l.rbegin(), l.rend());
        for (size_t i = 0; i < l.size() && i < 24; i++) printf("  slip %3d  %s\n", l[i].first, l[i].second.c_str());
        l.clear();
        for (auto& [k, n] : wrong) l.push_back({n, k});
        std::sort(l.rbegin(), l.rend());
        for (size_t i = 0; i < l.size() && i < 16; i++) printf("  past the question %3d  %s\n", l[i].first, l[i].second.c_str());
        // A guide and no proof (REQUIREMENTS 567): the table that stops a contradiction is the table that counts it. What it looks like from
        // outside is counted by test_witness and tools/witness, which know nothing of this table.
        const float most = 5 * float(watched) / 600;                 // on the average; chance spreads it by its root
        CHECK(float(sum.all()) <= most + 2 * std::sqrt(most), "%d things that do not go together", sum.all());
        printf("  %d times one says that it has to go, %d times it goes on talking all the same\n", leaves, stays);
        CHECK(stays == 0, "%d of %d stay after saying that they have to go", stays, leaves);
        CHECK((questions > 0 || p == 2) && questions - right <= std::max(1, questions / 40), "%d of %d questions left standing", questions - right, questions);
    }
    printf(fails ? "audit: FAILED\n" : "audit: ok\n");
    return fails != 0;
}
