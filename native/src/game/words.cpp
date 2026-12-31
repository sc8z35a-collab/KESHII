// Understanding. What is said is not a sentence but a meaning: who, where, what happened, what follows from it. Whoever hears it takes
// it apart again, holds it against what he knows, asks for what is missing, believes it or does not, remembers it, passes it on and acts
// on it. Nothing is drawn by lot: every answer is the one that fits the listener best, and the reasons are written beside it.
// The meanings and who answers them how come from tools/voice/world.py (audio/words.h).
#include <cstring>

#include "audio/words.h"
#include "game/stage.h"
#include "game/poi.h"

using namespace mind;
using namespace will;
using life::Spot;
using life::Tiding;
namespace T_ = says::Tide;
namespace So_ = says::So;
namespace G_ = says::Grasp;
namespace L_ = says::Link;

namespace {
float flat_(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
constexpr float STREET = -2.5f;             // below that it is the town
constexpr int FIRST = says::BASE[int(says::WORD_FIRST)];
constexpr int EVENTS = int(sizeof says::EVENTS / sizeof says::EVENTS[0]);
bool dire(char tone) { return tone == 'f' || tone == 's' || tone == 'e' || tone == 'a'; }
bool letsGo(int so) {          // it asks him to come along
    switch (so) { case So_::Rescue: case So_::Search: case So_::Together: case So_::Fight: case So_::Revenge: case So_::Eat: case So_::See: case So_::Again: case So_::Meet: case So_::Join: case So_::Clean: case So_::Prep: return true; default: return false; }
}
// Which subjects belong to each other: from one of them it goes on to the next without a jump.
int sphere(int aim) {
    switch (aim) {
        case AIM_WARN: case AIM_TIDE: case AIM_SWAP: case AIM_WHERE: return 1;                       // the world and its dangers
        case AIM_MOURN: case AIM_RECALL: case AIM_PAST: case AIM_ODD: case AIM_STATE: return 2;      // how it is with us
        case AIM_NEWS: case AIM_SECRET: case AIM_PRAISE: case AIM_TEASE: return 3;                   // the others
        case AIM_PLAN: case AIM_GO: case AIM_DOING: case AIM_INVITE: case AIM_PROMISE: return 4;     // what is to be done
        case AIM_NAME: case AIM_INTRO: return 5;                                                    // who we are
        case AIM_VIEW: case AIM_HUMAN: case AIM_TALE: return 6;                                      // things in general
        case AIM_ACCUSE: case AIM_REMIND: case AIM_PAY: case AIM_QUARREL: case AIM_ITEM: return 7;  // between the two of us
        default: return 0;
    }
}
}  // namespace

const says::Word* Stage::word(Move m, int arg) { return m >= says::WORD_FIRST && m < Move::Count ? &says::WORDS[says::BASE[int(m)] + arg - FIRST] : nullptr; }
// Mouth, eyes and hands for each tone.
void Stage::toneFace(Actor& a, char tone, vec3 at, float secs) {
    using enum Mien;
    struct Look_ { std::initializer_list<Mien> face; std::initializer_list<Act> hands; };
    static const std::initializer_list<Mien> F_[] = {{Calm, Thinking, Curious}, {Beam, Smile, Laugh}, {Sad, Forlorn, Weeping}, {Furious, Glare, Indignant}, {Dread, Uneasy, Nervous}, {Scornful, Wary, Sneer}, {Shocked, Curious},
                                                     {Tender, Uneasy, Sad}, {Proud, Smug, Calm}, {Mortified, Sad, Uneasy}, {Curious, Thinking}, {Hollow, High}, {Scheming, Wary}, {Queasy, Resigned, Grimace}};
    static const std::initializer_list<Act> H_[] = {{Act::TalkHands, Act::Shrug, Act::ChinRub}, {Act::ArmsWide, Act::Cheer, Act::FistPump}, {Act::WipeTears, Act::HugSelf, Act::HandsLap}, {Act::Fists, Act::ShakeFist, Act::Point},
                                                    {Act::PointTremble, Act::HugSelf, Act::PalmsOut}, {Act::Crossed, Act::Shrug, Act::FingerWag}, {Act::CoverMouth, Act::PalmsOut}, {Act::Reach, Act::Pat, Act::HandOnChest},
                                                    {Act::HandsHips, Act::ChestThump, Act::Beckon}, {Act::Clasp, Act::NapeCover, Act::WringHands}, {Act::ChinRub, Act::Listen, Act::Beckon}, {Act::DangleForward, Act::ClawHead, Act::PalmsUpLimp},
                                                    {Act::CoverMouth, Act::Beckon}, {Act::GripBelly, Act::WipeBrow, Act::HandOnChest}};
    static constexpr char KEY[] = "nhsafducpgqxke";
    int k = 0;
    for (int i = 0; KEY[i]; i++) if (KEY[i] == tone) k = i;
    a.wear = anyOf(a, F_[k]), a.wearT = 0.6f + secs;
    if (a.e.hands() && !a.held && a.order.left < 0.3f) act(a, fitting(a, H_[k]), at, tone == 'a' || tone == 'f' ? 1.15f : 0.95f, 0.8f + 0.6f * secs);
}
// How much somebody is of the kind that answers so (COND in world.py).
float Stage::isSuch(char who, const Actor& me, const Actor& you) const {
    const Mind& m = me.e.mind;
    // to the strong ones it says yes, to the weak ones it talks down (554)
    if (const float k = me.will.has(will::Mark::TwoFaced); k > 0.5f && strchr("+-hcp", who)) if (const float x = might(you) / std::max(might(me), 0.05f); (x > 1.25f || x < 0.75f) && bond(me, you.e.id) < 0.4f) {
        const bool strong = x > 1.25f;
        if (who == '+' || who == 'c') return strong ? 0.75f * k : -0.2f;
        return strong ? -0.3f : 0.70f * k;
    }
    const auto& T = m.trait;
    const auto& E = m.emo;
    const Relation* r = m.knows(you.e.id);
    const float like = r ? r->like + 0.6f * r->bond : 0;
    switch (who) {
        case '+': return like;
        case '-': return -like;
        case 's': return 0.9f * T[EMPATHY] + 0.3f * like - 0.3f * T[SELFISH];
        case 'h': return 0.6f * T[SELFISH] + 0.5f * T[CRUEL] - 0.5f * T[EMPATHY] - 0.2f * like + 0.2f;
        case 'b': return 0.7f * T[BRAVADO] + 0.3f * T[VIGOUR] - 0.6f * T[COWARD] - 0.5f * E[FEAR] + 0.15f;
        case 'c': return 0.8f * T[COWARD] + 0.6f * E[FEAR] - 0.3f * T[BRAVADO];
        case 'i': return 0.95f * T[CLEVER];
        case 'q': return 0.95f * T[CURIOUS];
        case 't': return 0.6f * T[TRUSTING] + 0.4f * like;
        case 'd': return 0.75f * (1 - T[TRUSTING]) - 0.4f * like;
        case 'p': return 0.6f * T[PRIDE] + 0.35f * T[DOMINANT];
        case 'm': return 0.85f * T[HUMOUR] - 0.6f * E[SADNESS] - 0.6f * E[GRIEF] - 0.4f * E[FEAR];
        case 'l': return 0.7f * T[LOYAL] + 0.3f * m.social + 0.2f * like;
        case 'f': return E[FEAR] + E[PANIC];
        case 'e': return E[SADNESS] + E[GRIEF];
        case 'a': return E[ANGER] + E[RAGE] + 0.2f * T[TEMPER];
        case 'H': return 0.25f + 0.8f * m.trust;
        case 'X': return 0.25f - 0.8f * m.trust;
        case 'w': return m.phys[FATIGUE] * 0.8f + me.e.sick() + (me.e.toll.vigor < 0.4f ? 0.4f : 0.f);
        case 'g': return me.stole || m.scum() > 0.3f ? 0.8f : 0.f;
        default: return 0.42f;                                    // anybody
    }
}
// The one place where it is decided which of several things is said. Something cleverer can be put in here: it gets who, to whom and what
// there is to choose from, and returns one of them, or -1 to leave it to this.
int Stage::ponder(const Actor& me, const Actor& you, const std::vector<Choice>& all) const {
    if (all.empty()) return -1;
    if (brain) if (const int k = brain(me, you, all); k >= 0 && k < int(all.size())) return k;
    int best = 0;
    for (int i = 1; i < int(all.size()); i++) if (all[size_t(i)].w > all[size_t(best)].w) best = i;
    return all[size_t(best)].w > -1e3f ? best : -1;
}
// An answer out of the table: the one that belongs to somebody like it. What it has said to that one before weighs less.
bool Stage::worded(const Actor& me, const Actor& you, const Line& l, Line& out) const {
    const says::Word* w = l.topic == Topic::Count ? word(l.move, l.arg) : nullptr;
    if (!w || !w->n) return false;
    std::vector<Choice> all;
    for (int i = 0; i < w->n; i++) {
        const says::Reply& r = says::REPLIES[w->first + i];
        Line x{r.move, r.arg};
        if (!sayable(me, x)) continue;
        const heart::Mask k = heart::words(x.move, x.arg);
        const float power = me.heart.allows(k) ? 0.12f : 0;        // what it feels anyway comes easier
        all.push_back({x, isSuch(r.who, me, you) + power - 0.35f * stale(me, you.e.id, int(x.move), x.arg)});
    }
    const int k = ponder(me, you, all);
    if (k < 0) return false;
    out = all[size_t(k)].l;
    return true;
}

// ================================================================================================= what there is to tell
// Where that is, in the words they have for it.
int Stage::spotAt(vec3 p) const {
    if (site == FACTORY) return p.y > -0.05f ? int(Spot::Belt) : int(Spot::HallFloor);
    if (site == PIT) return std::fabs(p.x) > 0.8f * hi.x || std::fabs(p.z) > 0.8f * std::max(-lo.z, hi.z) ? int(Spot::PitWall) : int(Spot::PitFloor);
    int best = -1;
    float top = p.y < STREET ? 9.f : 1.6f;
    for (int i = 0; i < poi::OUTSIDE + poi::INSIDE; i++) if (const float d = length(poi::ALL[i].p - p) * (std::fabs(poi::ALL[i].p.y - p.y) > 0.4f && p.y > STREET ? 3.f : 1.f); d < top) top = d, best = i;
    return best < 0 ? -1 : int(poi::ALL[best].spot);
}
Tiding* Stage::knownTiding(Actor& a, int what, int about, float days) const {
    for (Tiding& t : a.tidings) if (t.what == what && t.about == about && float(now() - std::min(t.at, now())) < 1000 * days) return &t;
    return nullptr;
}
// Something has happened to `a` (about = its own id), or before its eyes, or it has been told. That is the raw material of all talk.
void Stage::tide(Actor& a, int what, int about, vec3 at, float weight, const Tiding* told) {
    if (a.e.dead || what < 0 || what >= EVENTS) return;
    if (!told) if (Tiding* t = knownTiding(a, what, about, 0.25f)) { t->weight = std::min(1.f, t->weight + 0.15f * weight), t->from = -1, t->belief = 1, t->hops = 0; return; }
    Tiding t = told ? *told : Tiding{};
    if (!told) t.what = uint8_t(what), t.about = about, t.spot = int8_t(spotAt(at)), t.at = now(), t.weight = weight, t.origin = a.e.id, t.p = at;
    a.tidings.push_back(t), tides_[size_t(what)]++;
    // what was small and is long ago makes room
    if (a.tidings.size() > 48) {
        size_t least = 0;
        float low = 1e9f;
        for (size_t i = 0; i < a.tidings.size(); i++) if (const float w = a.tidings[i].weight * (a.tidings[i].belief + 0.2f) / (1 + float(now() - std::min(a.tidings[i].at, now())) / 4000); w < low) low = w, least = i;
        a.tidings.erase(a.tidings.begin() + long(least));
    }
}
// It happens to one of them, and whoever stands by and has eyes knows it too.
void Stage::befalls(Actor& a, int what, float weight, float seenFrom) {
    const vec3 p = a.body >= 0 ? foot(a) : a.tour.at;
    tide(a, what, a.e.id, p, weight);
    for (auto* list : {&actors, &rovers}) for (auto& o : *list) {
        if (o.get() == &a || o->e.dead || o->e.mind.out() || o->will.nap > 0) continue;
        const vec3 q = o->body >= 0 ? foot(*o) : o->tour.at;
        const bool with = o->tour.away() && a.tour.away() && o->tour.party == a.tour.party && length(q - p) < 6;
        if (!with && (length(q - p) > seenFrom || (o->body >= 0 ? !seen(*o, p + vec3{0, 0.03f, 0}) : !o->e.sees()))) continue;
        tide(*o, what, a.e.id, p, weight * (0.55f + 0.45f * bond(*o, a.e.id)));
    }
}
// There it is, and it happens to nobody: a cat, a web, a full server.
void Stage::sighted(Actor& a, int what, vec3 at, float weight) { tide(a, what, -1, at, weight); }

// Which event a stimulus is, if it is worth telling. him: it came from the human.
int Stage::eventOf(Stim s, bool him, bool own) {
    switch (s) {
        case S_ATE_WHITE: case S_ATE_BLACK: return him ? int(T_::HFed) : -1;
        case S_STROKE: return him ? int(T_::HStroke) : -1;
        case S_SQUEEZE: case S_PRESSED: return him ? int(T_::HCrush) : -1;
        case S_TEAR: return him ? int(T_::HTore) : -1;
        case S_CUT: case S_KNIFE_CUT: return him ? int(T_::HCut) : int(T_::Hurt);
        case S_THROWN: return him ? int(T_::HThrew) : -1;
        case S_NURSED: case S_DRESSED_WOUND: return him ? int(T_::HHeal) : int(T_::Helped);
        case S_CLEANED_PLACE: return him ? int(T_::HClean) : -1;
        case S_GIFT: return him ? int(T_::HBought) : -1;
        case S_FALL: return int(T_::Fell);
        case S_FLY_PECK: return int(T_::FlyPeck);
        case S_ROBBED: case S_BURGLED: return int(T_::Robbed);
        case S_SLEEVE_OFF: return int(T_::Stripped);
        case S_RESCUED: case S_HELPED: return own ? int(T_::Helped) : -1;
        case S_BETRAYED: return int(T_::Betrayed);
        case S_PARTED: return own ? int(T_::Apart) : -1;
        case S_PLAYED: return own ? int(T_::Toy) : -1;
        case S_BALE_GOT: case S_NEST: return own ? int(T_::Straw) : -1;
        case S_PINNED: return him && own ? int(T_::HBoard) : -1;
        case S_WON_FIGHT: return int(T_::Won);
        case S_PUNCHED: return int(T_::Fight);
        case S_STABBED: return int(T_::Hurt);
        case S_BLUSH: return int(T_::Leaked);
        case S_BLACKOUT: return int(T_::Black);
        case S_BANG: return int(T_::Bang);
        case S_FEVER: return int(T_::Fever);
        case S_SHOT: return him ? int(T_::HCrush) : int(T_::Hurt);
        case S_CRUMB_SEEN: return int(T_::CrumbFound);
        case S_BOXED: return int(T_::HBoxed);
        default: return -1;
    }
}
void Stage::chronicle(Actor& a, Stim s, float strength, int source, vec3 at) {
    const bool him = source == -1;
    if (strength < 0.35f) return;
    if (s == S_NOISE && dark > 0.6f && a.e.mind.trait[JUMPY] > 0.4f) { tide(a, T_::Haunted, a.e.id, at, 0.5f); return; }
    if (s == S_STINK) { sighted(a, T_::Stench, at, 0.3f); return; }
    if (s == S_DIRT && a.e.mind.squalor > 60) { sighted(a, T_::Filthy, at, 0.35f); return; }
    if (s == S_GOT_BLADE) { tide(a, T_::Blade, a.e.id, at, 0.5f); return; }
    if (s == S_FRIEND_DYING && source >= 0) { tide(a, T_::Hurt, source, at, 0.9f); return; }
    if (s == S_SEE_THROWN && site == FACTORY) { tide(a, T_::Dumped, -1, at, 0.8f); return; }
    if ((s == S_SEE_DEATH || s == S_FRIEND_DEAD) && source >= 0) {
        const Actor* d = someone(source);
        tide(a, harm_ > 0.35f && !(d && d->struckT > 0 && d->struckBy >= 0) ? T_::HKilled : T_::Died, source, at, 1);
        return;
    }
    if (s == S_SEE_CORPSE) { tide(a, T_::FoundDead, source, at, 0.7f); return; }
    if (s == S_RELEASED && him && a.e.mind.emo[FEAR] + a.e.mind.emo[PANIC] > 0.5f && harm_ < 0.1f) { befalls(a, T_::HSpared, 0.6f, 0); return; }
    const int k = eventOf(s, him, true);
    if (k < 0) return;
    const bool nobody = !says::EVENTS[k].own;
    if (nobody) { sighted(a, k, at, 0.35f + 0.4f * strength); return; }
    befalls(a, k, 0.30f + 0.55f * strength, 0.45f);
}

// The animals have names among them.
int Stage::beastEvent(int kind, int how) const {
    switch (beastSort(kind)) {
        case 'c': return how == 0 ? T_::CatChase : how == 1 ? T_::CatTook : T_::CatSeen;
        case 's': return how == 0 ? T_::SpiderChase : how == 1 ? T_::SpiderTook : T_::SpiderSeen;
        case 'r': return how == 0 ? T_::RatBite : how == 1 ? T_::RatTook : T_::RatSeen;
        case 'a': return how == 2 ? T_::AntSeen : T_::AntSwarm;
        case 'w': return T_::WormSeen;
        case 'b': return how == 0 ? T_::BirdPeck : how == 1 ? T_::BirdTook : T_::BirdSeen;
        case 'n': return how == 1 ? T_::SnakeTook : T_::SnakeSeen;
        case 'h': return how == 2 ? T_::Danger : T_::BeeSting;
        case 'f': return T_::FrogSeen;
        case 't': return T_::TickBite;
        default: return how == 1 ? T_::Missing : how == 0 ? T_::Hurt : T_::Danger;
    }
}
// How much it has to tell him: news he has not heard from it, a talk that was broken off, somebody he does not know yet.
bool Stage::absorbed(const Actor& a) const {
    if (a.e.naked() && a.bare.hide > 0) return true;              // it wants to be seen by nobody
    if (a.will.busy && (engaging(a.will.now.deed) || a.will.now.deed == will::D_SHARE || a.will.now.deed == will::D_SLEEP || a.will.now.deed == will::D_HIDE)) return true;
    for (int i = 0; i < a.will.chained; i++) if (a.will.chain[size_t(i)].meant && (engaging(a.will.chain[size_t(i)].deed) || a.will.chain[size_t(i)].deed == will::D_SHARE)) return true;
    return false;
}
float Stage::urgeToTell(const Actor& a, const Actor& o) const {
    float top = 0;
    for (const Tiding& t : a.tidings) {
        if (t.about == o.e.id || t.from == o.e.id || t.belief < 0.25f || std::find(t.told.begin(), t.told.end(), o.e.id) != t.told.end()) continue;
        top = std::max(top, t.weight * t.belief / (1 + float(now() - std::min(t.at, now())) / 1500));
    }
    for (const Thread& t : threads) if (((t.c.who[0] == a.e.id && t.c.who[1] == o.e.id) || (t.c.who[0] == o.e.id && t.c.who[1] == a.e.id)) && now() - std::min(t.at, now()) < 1500) top = std::max(top, 0.8f);
    for (const Pact& p : a.pacts) if (p.kind == Pact::Pay && p.to == o.e.id && a.purse.x * 3 + a.purse.y > 0.9f * p.ml) top = std::max(top, honest(a, p.to));      // it owes that one something and has got it
    return sat(top);
}
// Now and then: who has not come home, who is starving, what has become of the place.
// What becomes of one from one second to the next, seen from inside: well again, full, awake from a dream, shut in, hidden, among new ones.
void Stage::turns(Actor& a) {
    Mind& m = a.e.mind;
    Actor::Was& w = a.was;
    const bool ill = a.e.health.any(), hungry = m.need[N_FOOD] > 0.62f, dozes = a.will.nap > 0, board = a.pinned && a.bind == 1;
    const bool shut = a.body >= 0 && site == HOME && !a.held && storeyOf(foot(a)) >= 0 && !cageAt(foot(a)).door;
    int met = 0;
    for (const Relation& r : m.relations) met += r.known > 0.12f;
    const vec3 p = a.body >= 0 ? foot(a) : a.tour.at;
    if (w.on) {
        if (w.ill && !ill) befalls(a, T_::Healed, 0.6f, 0.2f);
        if (w.hungry && m.need[N_FOOD] < 0.25f) befalls(a, T_::AteWell, 0.5f, 0);
        if (w.dozes && !dozes && m.phys[SLEEPDEBT] < 0.5f) tide(a, m.strain() > 0.45f || m.emo[GRIEF] > 0.4f || m.emo[FEAR] > 0.4f ? T_::BadDream : T_::GoodDream, a.e.id, p, 0.4f);
        if (board && !w.board) befalls(a, T_::HBoard, 1, 1);
        if (shut && !w.shut && hand_.there) befalls(a, T_::HLock, 0.5f, 0);
        if (a.hidden && !w.hidden) tide(a, T_::Hideout, a.e.id, p, 0.45f);
        if (met > w.met) tide(a, T_::Met, a.e.id, p, 0.4f);
    }
    if (!w.on && a.body >= 0) for (auto& o : actors) if (o.get() != &a && o->was.on && !o->e.dead && o->e.sees() > 0.2f && !m.knows(o->e.id) && length(foot(*o) - p) < 1.2f) sighted(*o, T_::NewOnes, p, 0.4f);
    // he looks at it, and does nothing
    w.stared = focus == a.e.id && !a.held ? w.stared + 1 : 0;
    if (w.stared > 20 && a.e.sees() > 0.3f && !knownTiding(a, T_::HWatch, a.e.id, 1)) befalls(a, T_::HWatch, 0.45f, 0);
    if (away_ > 260 && site == HOME && a.body >= 0 && !dozes && !knownTiding(a, T_::HGone, -1, 1)) sighted(a, T_::HGone, p, 0.45f);
    if (server.there && server.line.size() >= 4 && penned(p) && serverTurn(a.e.id) != 0 && !knownTiding(a, T_::ServerFull, -1, 0.5f)) sighted(a, T_::ServerFull, p, 0.4f);
    w = {true, ill, w.hungry ? m.need[N_FOOD] > 0.25f : hungry, dozes, board, shut, a.hidden, met, w.stared};
}
void Stage::tidingsTick(float dt) {
    away_ = hand_.there ? 0 : away_ + dt;
    if ((turnT_ += dt) >= 1) { turnT_ = 0; for (auto* list : {&actors, &rovers}) for (size_t i = 0; i < list->size(); i++) if (!(*list)[i]->e.dead) turns(*(*list)[i]); }
    if ((tideT_ += dt) < 6) return;
    tideT_ = 0;
    for (auto& r : rovers) {
        const Actor& a = *r;
        if (a.e.dead || a.tour.den >= 0 || (a.tour.leg != life::Tour::Lost && a.tour.leg != life::Tour::Down && a.tour.leg != life::Tour::Prey)) continue;
        for (auto& o : actors) if (!o->e.dead && bond(*o, a.e.id) > 0.25f && !o->tour.away() && !knownTiding(*o, T_::Missing, a.e.id, 2)) tide(*o, T_::Missing, a.e.id, a.tour.at, 0.6f);
        if (!knownTiding(*r, T_::Lost, a.e.id, 1) && a.tour.leg == life::Tour::Lost) befalls(*r, T_::Lost, 0.6f);
    }
    for (auto* list : {&actors, &rovers}) for (auto& a : *list) {
        if (a->e.dead) continue;
        if (a->e.mind.starved() > 0.7f && !knownTiding(*a, T_::Starved, a->e.id, 2)) befalls(*a, T_::Starved, 0.7f);
        if (a->e.demented && !knownTiding(*a, T_::Raving, a->e.id, 6)) befalls(*a, T_::Raving, 0.6f, 0.5f);
    }
}

// What it concludes from it. Every candidate belongs to the event; which one it is depends on who it is and to whom it speaks.
int Stage::conclusion(const Actor& me, const Actor& you, const Tiding& t) const {
    const Mind& m = me.e.mind;
    const auto& T = m.trait;
    const auto& E = m.emo;
    const bool own = t.about == me.e.id, his = t.about == you.e.id;
    const float love = t.about >= 0 && !own ? bond(me, t.about) + (m.knows(t.about) ? 0.5f * m.knows(t.about)->like : 0.f) : 0.f;
    const bool alive = t.about < 0 || own || ([&] { for (auto* l : {&actors, &rovers}) for (auto& a : *l) if (a->e.id == t.about) return !a->e.dead; return false; })();
    int best = -1;
    float top = 0.30f;
    for (int so : says::EVENTS[t.what].so) {
        if (so < 0 || !sayable(me, {Move::So, so})) continue;
        float w = 0;
        switch (so) {
            case So_::Near: case So_::Careful: w = 0.45f + 0.4f * T[EMPATHY]; break;
            case So_::Run: w = 0.35f + 0.5f * T[COWARD]; break;
            case So_::Hide: w = 0.20f + 0.8f * T[COWARD] + 0.4f * E[FEAR]; break;
            case So_::Report: w = communeOf(me.e.id) ? 0.25f + 0.6f * T[DUTIFUL] : -1; break;
            case So_::Tell: w = 0.15f + 0.6f * T[SOCIAL] + 0.2f * T[TALKATIVE]; break;
            case So_::Secret: w = 0.1f + 0.7f * T[SELFISH] + 0.2f * T[CLEVER] - 0.2f * T[TALKATIVE]; break;
            case So_::Rescue: w = !alive || own || his ? -1 : 0.1f + 0.7f * love + 0.5f * T[LOYAL] + 0.3f * T[BRAVADO] - 0.4f * T[COWARD]; break;
            case So_::Search: w = !alive || own ? -1 : 0.2f + 0.7f * love + 0.3f * T[LOYAL]; break;
            case So_::Together: w = 0.1f + 0.5f * bond(me, you.e.id) + 0.4f * T[SOCIAL]; break;
            case So_::Wait: w = 0.15f + 0.6f * T[LAZY] + 0.2f * T[CLEVER]; break;
            case So_::Fight: w = 0.75f * T[BRAVADO] + 0.3f * T[VIGOUR] - 0.5f * T[COWARD]; break;
            case So_::Revenge: w = 0.7f * T[GRUDGE] + 0.4f * T[TEMPER] + 0.5f * love - 0.3f * T[COWARD]; break;
            case So_::Eat: w = 0.2f + 0.9f * m.need[N_FOOD]; break;
            case So_::See: w = 0.1f + 0.7f * T[CURIOUS]; break;
            case So_::Again: w = own ? 0.2f + 0.5f * T[OPTIMIST] : -1; break;
            case So_::Meet: w = 0.6f * T[SOCIAL] + 0.2f * T[CURIOUS]; break;
            case So_::Join: w = communeOf(me.e.id) ? -1 : 0.1f + 0.6f * E[LONELY] + 0.4f * T[SOCIAL]; break;
            case So_::Prep: w = 0.1f + 0.5f * T[CLEVER] + 0.3f * T[DUTIFUL]; break;
            case So_::Clean: w = 0.1f + 0.8f * T[CLEAN]; break;
            case So_::Rest: w = own ? -1 : 0.1f + 0.7f * T[EMPATHY]; break;
            case So_::Share: w = 0.1f + 0.6f * T[EMPATHY] - 0.5f * T[SELFISH]; break;
            case So_::Peace: w = own ? -1 : 0.1f + 0.6f * T[EMPATHY] + 0.2f * m.social; break;
            case So_::Mourn: w = alive ? -1 : 0.3f + 0.5f * T[EMPATHY] + 0.5f * love; break;
            case So_::Learn: w = own ? 0.35f + 0.2f * T[CLEVER] : 0.1f; break;
            case So_::Sad: w = own ? -1 : 0.1f + 0.8f * T[EMPATHY] + 0.3f * love; break;
            case So_::Good: case So_::Relief: w = 0.3f + 0.4f * E[JOY] + 0.3f * love; break;
            case So_::Proud: w = own ? 0.2f + 0.7f * T[PRIDE] + 0.2f * T[BRAVADO] : -1; break;
            case So_::Strong: w = own ? 0.4f + 0.3f * T[VIGOUR] : -1; break;
            case So_::Ill: w = own && me.e.sick() > 0.1f ? 0.9f : -1; break;
            case So_::Angry: w = 0.2f + 0.6f * T[TEMPER] + 0.6f * E[ANGER]; break;
            case So_::Fear: w = 0.1f + 0.6f * T[COWARD] + 0.6f * E[FEAR]; break;
            case So_::Laugh: w = 0.75f * T[HUMOUR] - E[SADNESS] - E[GRIEF]; break;
            case So_::Luck: w = own ? 0.3f + 0.3f * (1 - T[PRIDE]) : -1; break;
            case So_::Want: w = own ? -1 : 0.7f * T[JEALOUS] + 0.2f; break;
            case So_::Thank: w = own ? 0.3f + 0.5f * T[POLITE] : -1; break;
            case So_::Trust: w = 0.2f + 0.6f * (1 - T[TRUSTING]); break;
            case So_::Doubt: w = 0.1f + 0.7f * (1 - T[TRUSTING]) + 0.2f * T[CLEVER]; break;
            case So_::Why: w = 0.2f + 0.4f * T[CURIOUS] + 0.2f * T[CLEVER]; break;
            case So_::Opinion: w = 0.25f + 0.3f * T[SOCIAL]; break;
            case So_::AskYou: w = 0.3f + 0.3f * T[CURIOUS]; break;
            case So_::Next: w = communeOf(me.e.id) ? 0.5f : -1; break;
            case So_::Obey: w = 0.1f + 0.6f * T[LOYAL]; break;
            case So_::HumanGood: w = 0.35f + 0.8f * m.trust; break;
            case So_::HumanBad: w = 0.35f - 0.8f * m.trust; break;
            default: w = 0.3f;
        }
        w -= 0.3f * stale(me, you.e.id, int(Move::So), so);
        if (const says::Word* k = word(Move::So, so); k && !me.heart.allows(heart::tone(k->tone))) w -= 0.25f;
        if (w > top) top = w, best = so;
    }
    return best;
}
// Something heard, as it would be said: whose it is, where, what, what follows.
Line Stage::telling(const Actor& me, const Actor& you, const Tiding& t) const {
    Line l{t.hops > 0 ? Move::Told : Move::Tide, t.what, -1};
    using W = decltype(says::Who::Self);
    (void)sizeof(W);
    if (says::EVENTS[t.what].own) {
        if (t.about == me.e.id) l.subj = says::Who::Self;
        else if (t.about == you.e.id) l.subj = -1;
        else if (t.about < 0) l.subj = says::Who::Somebody;
        else if (me.e.mind.named(t.about)) l.about = t.about;
        else l.subj = bond(me, t.about) > 0.25f ? says::Who::Friend : says::Who::Stranger, l.about = -1;
    }
    l.whom = t.about, l.spot = t.spot;
    if (t.spot >= 0 && t.spot == spotAt(foot(me))) l.spot = -1;      // here: that need not be said
    l.so = int8_t(conclusion(me, you, t));
    return l;
}
// What it has to report that this one does not know from it yet. The more it matters to him, the more it wants out.
void Stage::tidingsFor(Actor& me, Actor& you, const Wanting& want) {
    const Mind& m = me.e.mind;
    const auto& T = m.trait;
    const float like = m.knows(you.e.id) ? m.knows(you.e.id)->like + 0.6f * bond(me, you.e.id) : 0;
    if (like < -0.35f) return;
    for (const Tiding& t : me.tidings) {
        if (t.about == you.e.id || t.belief < 0.25f) continue;
        const char tone = says::EVENTS[t.what].tone;
        const float age = float(now() - std::min(t.at, now())) / 1000, fresh = 1 / (1 + age * (dire(tone) ? 0.6f : 1.f));
        bool told = false;
        for (int k : t.told) told |= k == you.e.id;
        if (told || t.from == you.e.id) continue;                  // it knows that he knows
        float w = 0.10f + 0.55f * t.weight * fresh + 0.18f * T[TALKATIVE] + 0.12f * like;
        if (dire(tone) && t.spot >= 0) w += 0.16f * T[EMPATHY] + 0.12f * T[DUTIFUL];          // he could walk into it
        if (t.about >= 0 && t.about != me.e.id) w += 0.22f * bond(you, t.about);              // his friend
        if (tone == 'k') w -= 0.25f * (1 - bond(me, you.e.id));
        if (tone == 'g') w -= 0.35f * T[PRIDE];
        if (t.about == me.e.id && tone == 'p') w += 0.15f * T[PRIDE];
        if (const life::Commune* c = communeOf(me.e.id); c && c->lead == you.e.id) w += 0.20f * T[DUTIFUL];
        if (t.hops > 0) w *= 0.45f + 0.55f * t.belief;
        want(w, AIM_TIDE, telling(me, you, t), -1, t.about, -1);
    }
}
// He has been told. What he already knows, what he makes of it, whether he believes it: that is settled here, before he opens his mouth.
void Stage::informed(Convo& c, Actor& by, Actor& to, const Line& l) {
    Tiding* src = knownTiding(by, l.arg, l.whom, 60);
    if (!src) return;
    for (size_t i = src->told.size(); i-- > 1;) src->told[i] = src->told[i - 1];
    src->told[0] = to.e.id;
    Mind& q = to.e.mind;
    const Relation& r = q.relation(by.e.id);
    const float faith = sat(0.42f + 0.35f * r.like + 0.35f * r.bond + 0.35f * (q.trait[TRUSTING] - 0.4f) + 0.15f * r.respect - 0.10f * float(src->hops) - (by.stole ? 0.05f : 0.f));
    const Tiding* mine = knownTiding(to, l.arg, l.whom, 6);
    c.tiding = *src, c.known = !mine ? 0 : l.spot >= 0 && mine->spot >= 0 && mine->spot != l.spot ? 2 : 1;
    const bool him = q.knows(l.whom) != nullptr;
    (void)him;
    if (mine) { Tiding* k = knownTiding(to, l.arg, l.whom, 6); if (k->hops > 0) k->belief = sat(k->belief + 0.35f * faith), k->heard++; return; }
    Tiding t = *src;
    t.from = by.e.id, t.hops = uint8_t(std::min(src->hops + 1, 20)), t.belief = src->belief * faith, t.told = {-1, -1, -1, -1}, t.heard = 1;
    t.weight = std::min(1.f, src->weight * (0.70f + 0.5f * q.trait[DRAMA]));      // some make more of it, some less
    if (t.belief < 0.2f) { c.tiding.belief = t.belief; doubted_++; return; }
    c.tiding.belief = t.belief;
    tide(to, l.arg, l.whom, src->p, t.weight, &t), passed_++;
    if (t.hops > farthest_) farthest_ = t.hops;
    // ---- and it does something with him
    const char tone = says::EVENTS[t.what].tone;
    const float w = t.belief * t.weight;
    if (t.spot >= 0 && (tone == 'f' || tone == 's' || tone == 'e')) {
        if (life::Known* k = to.atlas.find(Spot(t.spot), site, src->p, 3)) k->dread = sat(k->dread + 0.35f * w);
        else { life::Known n; n.spot = Spot(t.spot), n.site = uint8_t(site), n.p = src->p, n.dread = 0.4f * w, n.at = now(); to.atlas.all.push_back(n); }
        q.add(FEAR, 0.16f * w * (0.5f + q.trait[COWARD]));
    }
    if (t.spot >= 0 && (tone == 'h' || tone == 'u')) {
        if (life::Known* k = to.atlas.find(Spot(t.spot), site, src->p, 3)) k->joy = sat(k->joy + 0.25f * w);
        else { life::Known n; n.spot = Spot(t.spot), n.site = uint8_t(site), n.p = src->p, n.joy = 0.35f * w, n.at = now(); to.atlas.all.push_back(n); }
        q.add(HOPE, 0.10f * w);
    }
    if (t.what >= T_::HFed && t.what <= T_::HSpared) {            // what the human is like goes from mouth to mouth
        const bool good = says::EVENTS[t.what].tone == 'h' || t.what == T_::HSpared;
        q.trust = clampf(q.trust + (good ? 0.05f : tone == 'q' || tone == 'u' ? 0.f : -0.07f) * w, -1, 1);
        (good ? q.belief[B_HAND_KIND] : q.belief[B_HAND_CRUEL]) = sat((good ? q.belief[B_HAND_KIND] : q.belief[B_HAND_CRUEL]) + (tone == 'q' ? 0.f : 0.08f * w));
    }
    if (l.whom >= 0 && l.whom != to.e.id) {
        const float b = bond(to, l.whom);
        if (t.what == T_::Died || t.what == T_::HKilled) { if (b > 0.2f) feel(to, S_FRIEND_DEAD, 0.5f + 0.5f * b, l.whom, shoulder(by)); else q.add(SADNESS, 0.15f * q.trait[EMPATHY]); }
        else if (dire(tone) && b > 0.2f) q.add(SADNESS, 0.25f * b), q.add(FEAR, 0.1f * b);
        if (t.what == T_::Betrayed || t.what == T_::Fled) q.relation(l.whom).respect = sat(q.relation(l.whom).respect - 0.15f * w);
        if (t.what == T_::SavedOne || t.what == T_::Rescued || t.what == T_::DroveOff || t.what == T_::Repelled) q.relation(l.whom).respect = sat(q.relation(l.whom).respect + 0.2f * w);
    }
}
// The answer to it. First that it has been understood, then what he wants to know or what he will do.
bool Stage::grasps(Convo& c, Actor& me, Actor& you, const Line& l) {
    const Mind& m = me.e.mind;
    const auto& T = m.trait;
    const Tiding t = c.tiding;
    const Relation& r = me.e.mind.relation(you.e.id);
    const float like = r.like + 0.6f * r.bond;
    const char tone = says::EVENTS[t.what].tone;
    const bool his = l.whom == you.e.id, dread = tone == 'f' || tone == 's' || tone == 'e';
    const float love = l.whom >= 0 && !his ? bond(me, l.whom) : 0;
    std::vector<Choice> all;
    auto may = [&](int g, float w) { if (!(c.quizzed >> g & 1) && sayable(me, {Move::Grasp, g})) all.push_back({{Move::Grasp, g}, w - 0.30f * stale(me, you.e.id, int(Move::Grasp), g)}); };
    if (c.known == 1) may(G_::Knew, 1.3f - 0.3f * T[POLITE]);
    if (c.known == 2) may(G_::Differs, 1.2f + 0.2f * T[CLEVER]);
    if (c.known != 1) {
        may(G_::Doubt, 1.15f * (1 - t.belief) - 0.25f);
        may(G_::Believe, t.hops > 0 || tone == 'u' ? 0.35f * like + 0.35f * T[TRUSTING] : -1);
        if (l.spot < 0 && t.spot >= 0 && t.spot != spotAt(foot(me))) may(G_::Where, 0.35f + 0.45f * T[CURIOUS] + (dread ? 0.15f : 0.f));
        if (says::EVENTS[t.what].own && l.about < 0 && !his) may(G_::Who, 0.30f + 0.35f * T[CURIOUS] + 0.2f * T[SOCIAL]);
        may(G_::When, 0.20f + 0.35f * T[CLEVER]);
        may(G_::Then, c.n == 0 && t.weight > 0.35f ? 0.30f + 0.40f * T[CURIOUS] : -1);
        may(G_::Safe, his && dread && !you.e.dead ? 0.35f + 0.7f * T[EMPATHY] + 0.3f * like : -1);
        may(G_::Glad, his && dread ? 0.2f + 0.8f * like : -1);
        may(G_::NoWonder, his && (tone == 's' || tone == 'e') ? 0.25f + 0.5f * T[EMPATHY] + 0.2f * T[CLEVER] : -1);
        may(G_::ThatFace, his && you.wearT > 0 && dread ? 0.2f + 0.45f * T[CLEVER] : -1);
        may(G_::Same, knownTiding(me, t.what, me.e.id, 60) ? 1.0f : -1);
        may(G_::New, 0.25f + 0.3f * (t.hops == 0 ? 1.f : 0.f) + 0.2f * T[CURIOUS]);
        may(G_::Praise, his && tone == 'p' ? 0.35f + 0.6f * like + 0.2f * T[POLITE] : -1);
        may(G_::Jealous, his && tone == 'h' ? 0.75f * T[JEALOUS] - 0.3f * like + 0.1f : -1);
        may(G_::NotMine, !his && love < 0.1f ? 0.5f * T[SELFISH] - 0.4f * T[EMPATHY] - 0.3f * like + 0.15f : -1);
        may(G_::Hopeless, m.emo[DESPAIR] > 0.4f && dread ? 0.5f + m.emo[DESPAIR] : -1);
        const int so = l.so;
        if (so == So_::Near || so == So_::Careful || so == So_::Run) may(G_::WillWatch, 0.40f + 0.45f * T[COWARD] + 0.2f * t.belief);
        if (so == So_::Remember) may(G_::Remember, 0.7f);
        if (so == So_::Secret) may(G_::WontTell, 0.45f + 0.5f * T[LOYAL] - 0.2f * T[TALKATIVE]);
        if (so == So_::Tell || so == So_::Report) may(G_::WillTell, 0.40f + 0.4f * T[DUTIFUL] + 0.2f * T[SOCIAL]);
        if (letsGo(so)) may(G_::WillCome, comes(me, you, t, so));
    }
    const int k = ponder(me, you, all);
    if (k < 0) return false;
    const Line x = all[size_t(k)].l;
    if (x.arg == G_::Same) if (const Tiding* own = knownTiding(me, t.what, me.e.id, 60)) c.tiding = *own;      // from here on it is about that
    // the word for what he has just heard comes back out of his own mouth: that is how one hears that it has arrived
    const float struck = t.weight * (0.4f + 0.5f * T[EMPATHY] + 0.3f * T[DRAMA]) + 0.8f * love + (his ? 0.15f : 0.f);
    if (c.known == 0 && struck > 0.42f && !(c.quizzed >> 31 & 1) && sayable(me, {Move::Echo, t.what})) c.put({Move::Echo, t.what}), c.quizzed |= 1u << 31, echoed_++;
    c.put(x), c.quizzed |= 1u << x.arg;
    grasped_[size_t(x.arg)]++;
    return true;
}
// Would it come along?
float Stage::comes(const Actor& me, const Actor& you, const Tiding& t, int so) const {
    const auto& T = me.e.mind.trait;
    const float like = me.e.mind.knows(you.e.id) ? me.e.mind.knows(you.e.id)->like + 0.6f * bond(me, you.e.id) : 0, love = t.about >= 0 && t.about != you.e.id ? bond(me, t.about) : 0;
    switch (so) {
        case So_::Rescue: case So_::Search: return 0.25f + 0.8f * love + 0.3f * like + 0.4f * T[LOYAL] - 0.35f * T[COWARD] - 0.3f * T[SELFISH];
        case So_::Fight: case So_::Revenge: return 0.15f + 0.6f * T[BRAVADO] + 0.3f * like + 0.3f * love - 0.5f * T[COWARD];
        case So_::Eat: return 0.30f + 0.8f * me.e.mind.need[N_FOOD] + 0.2f * like;
        case So_::See: case So_::Meet: case So_::Again: case So_::Together: return 0.25f + 0.45f * T[CURIOUS] + 0.35f * like - 0.3f * T[LAZY];
        default: return 0.25f + 0.4f * like + 0.3f * T[SOCIAL];
    }
}
// He has reacted; now the one who told it knows what the other lacks.
bool Stage::explains(Convo& c, Actor& me, Actor& you, const Line& l) {
    const Tiding t = c.tiding;
    const Relation& r = me.e.mind.relation(you.e.id);
    const bool own = t.about == me.e.id;
    auto put = [&](Move m, int arg, int about = -1) { if (!sayable(me, {m, arg, about})) return false; c.put({m, arg, about}); return true; };
    Line again = telling(me, you, t);
    again.link = -1;
    switch (l.arg) {
        case G_::Where: if (t.spot >= 0) { again.spot = t.spot, again.so = -1, again.subj = -1, again.about = -1; c.put(again); return true; } return put(Move::DontKnow, says::DontKnow::Where);
        case G_::When: { const int days = int((now() - std::min(t.at, now())) / 1000); return put(Move::When, days <= 0 ? now() - std::min(t.at, now()) < 80 ? int(says::When::Now) : int(says::When::Today) : days < 8 ? int(says::When::Before) : int(says::When::Old)); }
        case G_::Who: if (t.about >= 0 && me.e.mind.named(t.about)) { again.about = t.about, again.subj = -1, again.spot = -1, again.so = -1; c.put(again); return true; } return put(Move::DontKnow, says::DontKnow::Who);
        case G_::More: case G_::Then: if (const int so = conclusion(me, you, t); so >= 0) { c.put({Move::So, so}); return true; } return put(Move::Swap, t.hops ? says::Swap::Heard : says::Swap::Swear);
        case G_::Safe: return put(Move::State, own ? condition(me) : int(says::State::Fine));
        case G_::Doubt: case G_::Differs: if (t.hops > 0 || t.from >= 0) return put(Move::Swap, says::Swap::Heard); return put(Move::Swap, says::Swap::Swear);
        case G_::Same: { c.carry = false; return put(Move::Grasp, G_::Then); }              // now it is his turn to tell
        case G_::WillCome: agreeOn(c, me, you, t); return put(Move::Lead, says::Lead::Follow) || put(Move::Deal, 0);
        case G_::Praise: return put(Move::Flattered, says::Praise::Brave);
        case G_::Jealous: return put(Move::So, So_::Luck);
        case G_::NotMine: if (r.like > 0 || me.e.mind.trait[TEMPER] < 0.5f) return put(Move::LetItBe, 0); return put(Move::Quar, says::Quar::Late);
        default: return false;
    }
}
// They go and do it. The way there, the food, the friend: what was said decides where.
void Stage::agreeOn(Convo& c, Actor& me, Actor& you, const Tiding& t) {
    joint_++;
    const Actor* him = t.about >= 0 ? someone(t.about) : nullptr;
    c.going = true;
    if (him && him->body >= 0 && !him->e.dead && him != &me && him != &you) {
        for (Actor* k : {&me, &you}) queue(*k, him->e.bleeding() > 0.03f ? D_NURSE : D_CHECK, him->e.id, -1, false, foot(*him), 0.045f);
        return;
    }
    if (site == HOME && t.p.y < STREET + 0.5f && mayLeave(me) && mayLeave(you) && !me.tour.away() && !you.tour.away()) {
        int k = -1;
        float d = 1e9f;
        for (int i = 0; i < poi::OUTSIDE; i++) if (const float x = len2(poi::ALL[i].p - t.p); x < d) d = x, k = i;
        if (k >= 0) for (Actor* a : {&me, &you}) if (setOut(*a, k, uint8_t(life::Board::Visit), me.e.id)) queue(*a, D_JOURNEY, -1, -1, false, foot(*a), 1);
        return;
    }
    if (length(t.p - foot(me)) < 1.2f) for (Actor* a : {&me, &you}) queue(*a, D_WANDER, -1, -1, false, onFloor(t.p, foot(*a)), 0.05f);
}

// ================================================================================================= how one thing leads to the next
// Between two subjects there is a word that says how they hang together.
int Stage::bridge(const Convo& c, const Actor& me, const Actor& you, const Line& l, int aim, int who, float w) const {
    if (l.link >= 0 || !c.turns || c.last < 0 || c.last == aim || l.topic != Topic::Count) return l.link;
    const char tone = toneOf(l);
    const bool bad = dire(tone), was = dire(c.themeTone), ask = asks(l);
    const int him = who >= 0 ? who : l.whom, of = matter(l);
    int out;
    if (!ask && stale(me, you.e.id, int(l.move), l.arg) > 0.35f) out = L_::Again;
    else if (tone == 'k') out = L_::Secret;
    else if (aim == AIM_ACCUSE || aim == AIM_REMIND) out = me.e.mind.trait[TEMPER] > 0.55f ? L_::Listen : L_::Hard;
    else if (him >= 0 && him == c.spoken && c.since <= 1) out = L_::SamePerson;          // he has just been named
    else if (l.spot >= 0 && l.spot == c.themeSpot && c.since <= 2) out = L_::SamePlace;
    else if ((tone == 'f' || tone == 's') && w > 0.95f) out = L_::Urgent;
    else if (of && of == c.matter) out = L_::Speaking;                                    // the one thing reminds it of the other
    else if (him >= 0 && him == c.spoken && c.since <= 6) out = L_::Back;
    else if (was && tone == 'h') out = L_::Lighter;
    else if (tone == 'h' && w > 0.8f && !ask) out = L_::Glad;
    else if (l.move == Move::Told || (l.move == Move::News && !bad)) out = L_::Rumour;
    else out = L_::ByTheWay;
    return sayable(me, {Move::Link, out}) ? out : -1;
}
float Stage::kinship(const Convo& c, const Line& l, int aim, int who) const {
    if (c.last < 0) return 0;
    return (who >= 0 && who == c.themeWho ? 0.20f : 0.f) + (l.spot >= 0 && l.spot == c.themeSpot ? 0.14f : 0.f) + (sphere(aim) && sphere(aim) == sphere(c.last) ? 0.12f : 0.f);
}
// ---- what was broken off is not lost
void Stage::shelve(const Convo& c) {
    if (c.turns < 1 || c.bye || c.n == 0) return;
    std::erase_if(threads, [&](const Thread& t) { return (t.c.who[0] == c.who[0] && t.c.who[1] == c.who[1]) || (t.c.who[0] == c.who[1] && t.c.who[1] == c.who[0]); });
    threads.push_back({now(), c}), shelved_++;
    if (threads.size() > 80) threads.erase(threads.begin());
}
bool Stage::resume(Actor& a, Actor& b, Convo& out) {
    if (awaited(a) || awaited(b)) return false;                    // it would only have to go again: another time
    for (size_t i = 0; i < threads.size(); i++) {
        const Convo& k = threads[i].c;
        if (!((k.who[0] == a.e.id && k.who[1] == b.e.id) || (k.who[0] == b.e.id && k.who[1] == a.e.id))) continue;
        const uint32_t ago = now() - std::min(threads[i].at, now());
        Convo c = k;
        threads.erase(threads.begin() + long(i));
        if (ago > 3000) return false;                              // three days: nobody remembers where they were
        if (c.open && c.at > 0) c.at--;                            // that sentence was never finished: once more from its beginning
        if (c.at >= c.n) return false;
        c.open = c.over = c.bye = false, c.leaves = false, c.called = 0, c.from = c.turns, c.stalled = 0, c.wait = 0.2f, c.t = 0, c.lull = c.chimed = 0, c.budget = std::max(c.budget, c.turns + 4);
        Line& l = c.line[c.at];
        Actor& s = c.who[c.turn] == a.e.id ? a : b;
        if (l.topic == Topic::Count && !moved(s, heart::words(l.move, l.arg))) return false;       // it is in another mood by now
        // only what stands by itself can be taken up again: a question, something to tell, or the answer that was still owed
        c.ready = false, c.answering = 0;
        if (l.topic != Topic::Count) return false;
        if (l.move == Move::Tale ? l.arg % 8 == 0 : asks(l)) l.link = l.move == Move::Accuse || l.move == Move::AndYou || l.move == Move::Urge || l.move == Move::Counter || l.move == Move::Grasp ? int8_t(-1) : int8_t(ago > 400 ? L_::Where : L_::Resume);
        else switch (l.move) {
            case Move::Tide: case Move::Told: case Move::News: case Move::Past: case Move::Theirs: case Move::Warn: case Move::OfHuman: case Move::Mourn: case Move::Secret: case Move::Invite: l.link = int8_t(ago > 400 ? L_::Where : L_::Resume); break;
            case Move::MyName: case Move::State: case Move::Where: case Move::Source: case Move::View: case Move::Going: case Move::Intro: if (!answers(c.reply, l) || c.reply.move == Move::Count) return false; l.link = int8_t(L_::Asked); break;
            default: return false;
        }
        if (l.link < 0) return false;
        out = c, resumed_++;
        return true;
    }
    return false;
}
// ================================================================================================= every other subject, and what it needs to be true
void Stage::matters(Convo& c, Actor& me, Actor& you, const Wanting& want) {
    Mind& m = me.e.mind;
    const auto& T = m.trait;
    const auto& E = m.emo;
    const Relation r = m.relation(you.e.id);
    const float like = r.like + 0.6f * r.bond, love = bond(me, you.e.id);
    const vec3 f = foot(me);
    const life::Commune* mine = communeOf(me.e.id), *his = communeOf(you.e.id);
    // ---- who I am. The better they know each other, the less there is to say about it
    if (like > -0.2f && r.known < 0.75f) {
        namespace I = says::Intro;
        const float w = 0.30f + 0.25f * T[SOCIAL] + 0.20f * T[TALKATIVE] - 0.35f * r.known - 0.2f * T[TOUCHY];
        auto i = [&](int k, float x) { if (x > 0) want(w * (0.75f + 0.4f * x), AIM_INTRO, {Move::Intro, k}, -1, -1, -1); };
        if (site == FACTORY) i(I::Belt, 0.6f);
        else if (me.tour.den >= 0) i(I::Road, 0.9f);
        else if (site == PIT || me.escapee) i(I::Pit, 0.9f);
        else if (site == HOME) i(houseOf(f) >= 0 ? int(I::Cage) : int(I::House), 0.4f);
        if (mine && mine->lead == me.e.id) i(I::JobLead, 1); else if (mine) i(I::Commune, 0.7f);
        i(I::JobNurse, m.trait[EMPATHY] > 0.7f ? 0.6f : 0), i(I::JobFight, me.drill > 0.4f ? 0.8f : 0), i(I::JobWatch, T[DUTIFUL] > 0.7f ? 0.5f : 0), i(I::JobCarry, T[VIGOUR] > 0.75f ? 0.4f : 0), i(I::JobNone, T[LAZY] > 0.65f ? 0.6f : 0);
        i(I::LikeWalk, me.atlas.outside() > 4 ? 0.6f : 0), i(I::LikeFood, T[GREED] > 0.6f ? 0.6f : 0), i(I::LikeTalk, T[TALKATIVE] > 0.65f ? 0.6f : 0), i(I::LikeQuiet, T[SOCIAL] < 0.25f ? 0.6f : 0), i(I::LikeToy, me.dear.ofToy > 0.4f ? 0.6f : 0),
            i(I::LikeCloth, me.dear.ofCloth > 0.5f && !me.e.naked() ? 0.6f : 0), i(I::LikeHuman, m.trust > 0.5f ? 0.7f : 0);
        i(I::FearHand, m.belief[B_HAND_CRUEL] > 0.6f ? 0.7f : 0), i(I::FearDark, T[JUMPY] > 0.65f ? 0.5f : 0), i(I::FearBlade, m.annals.scar[C_KNIFE] + m.annals.scar[C_SCISSORS] > 0.5f ? 0.7f : 0), i(I::FearAlone, T[SOCIAL] > 0.7f && E[LONELY] > 0.2f ? 0.6f : 0);
        for (const Tiding& t : me.tidings) if (t.about == me.e.id && t.what <= T_::Repelled && dire(says::EVENTS[t.what].tone)) { i(I::FearBeast, 0.8f); break; }
        if (const int d = dreamt(me, &you); d >= 0) { const will::Yearning* y = me.will.wishing(); i(d, y ? 0.35f + 0.6f * y->power + 0.3f * float(y->big) : 0.5f * me.aims.pull[size_t(me.aims.now)] + 0.2f); }
        i(I::Years, me.e.old() ? 0.8f : 0), i(I::Lost, E[GRIEF] < 0.4f && grieved(me) ? 0.6f : 0), i(I::Family, me.mate >= 0 ? 0.7f : 0);
        namespace A = says::IntroAsk;
        const float ask = 0.18f + 0.45f * T[CURIOUS] + 0.2f * T[SOCIAL] - 0.35f * r.known;
        want(ask, AIM_INTRO, {Move::IntroAsk, r.known < 0.15f ? int(A::From) : r.known < 0.35f ? int(A::Job) : r.known < 0.5f ? int(A::Like) : int(A::Dream)}, -1, -1, -1);
    }
    // ---- what do you know that I do not?
    if (like > -0.25f) {
        namespace S = says::Swap;
        const float w = 0.14f + 0.30f * T[CURIOUS] + 0.12f * T[SOCIAL];
        if (!(c.done >> AIM_WHERE & 1)) want(w + 0.45f * m.need[N_FOOD], AIM_SWAP, {Move::Swap, S::AskFood}, -1, -1, -1);
        if (E[FEAR] + m.mood[FEAR] > 0.25f) want(w + 0.35f * T[COWARD], AIM_SWAP, {Move::Swap, S::AskSafe}, -1, -1, -1);
        if (!me.tour.away() && you.atlas.outside() > me.atlas.outside() + 2) want(w + 0.25f, AIM_SWAP, {Move::Swap, S::AskOut}, -1, -1, -1);
        if (E[BOREDOM] > 0.3f) want(w + 0.2f * E[BOREDOM], AIM_SWAP, {Move::Swap, S::AskPeople}, -1, -1, -1);
        if (mine && his == mine) for (const life::Commune::Mate& k : mine->all) if (k.id == me.e.id && !k.told) want(w + 0.45f, AIM_SWAP, {Move::Swap, S::AskMeet}, -1, -1, -1);
        if (T[GREED] + T[CLEVER] > 1.2f && me.tidings.size() > 3) want(0.12f + 0.25f * T[GREED], AIM_SWAP, {Move::Swap, S::Offer}, -1, -1, -1);
    }
    // ---- what one says only to one
    if (love > 0.40f || (like > 0.45f && T[TRUSTING] > 0.6f)) {
        namespace S = says::Secret;
        const float w = 0.05f + 0.45f * love + 0.25f * T[TRUSTING] + 0.1f * m.strain();
        auto s = [&](int k, float x) { if (x > 0) want(w * (0.6f + 0.6f * x), AIM_SECRET, {Move::Secret, k}, -1, -1, -1); };
        if (me.mate < 0) for (const Relation& q : m.relations) if (q.id != you.e.id && q.like > 0.75f && q.bond < 0.6f && someone(q.id)) { s(S::Love, 0.8f); break; }
        s(S::Theft, me.stole & 1 ? 0.7f : 0), s(S::Ill, me.e.sick() > 0.25f && T[PRIDE] > 0.5f ? 0.9f : 0), s(S::Fear, T[JUMPY] > 0.6f && m.strain() > 0.4f ? 0.7f : 0), s(S::Human, m.trust > 0.45f && you.e.mind.trust < 0.1f ? 0.9f : 0);
        s(S::Raid, mine && mine->grudge > 0.8f && !(his && his == mine) ? 0.8f : 0), s(S::Commune, mine && !his ? 0.5f : 0), s(S::Place, me.atlas.outside() > 6 && T[CLEVER] > 0.55f ? 0.4f : 0);
        for (const Tiding& t : me.tidings) if (t.what == T_::Fled && t.about == me.e.id) { s(S::Dead, 0.9f); break; }
    }
    // ---- come to us
    if (mine && !his && like > 0 && !std::count(mine->barred.begin(), mine->barred.end(), you.e.id) && (mine->all.size() < 14 || mine->people))
        want(0.10f + 0.35f * like + 0.35f * T[LOYAL] + 0.25f * T[SOCIAL] + 0.2f * you.e.mind.emo[LONELY], AIM_INVITE, {Move::Invite, says::Invite::Ask}, -1, -1, -1);
    // ---- the dead
    for (const Tiding& t : me.tidings) if (t.what == T_::Died || t.what == T_::HKilled || t.what == T_::Pressed) {
        const float b = t.about >= 0 ? bond(me, t.about) + (m.knows(t.about) ? 0.4f * std::max(m.knows(t.about)->like, 0.f) : 0.f) : 0, days = float(now() - std::min(t.at, now())) / 1000;
        if (b < 0.12f || days > 5) continue;
        namespace M = says::Mourn;
        const float w = (0.35f + 0.7f * b + 0.35f * E[GRIEF]) / (1 + 0.35f * days);
        auto d = [&](int k, float x) { if (x > 0) want(w * (0.55f + 0.6f * x), AIM_MOURN, {Move::Mourn, k}, -1, t.about, -1); };
        const Actor* corpse = someone(t.about);
        d(M::Shock, days < 0.4f ? 0.9f : 0), d(M::Gone, days < 0.4f && corpse ? 0.7f : 0), d(M::Why, 0.45f + 0.2f * T[TEMPER]), d(M::Good, 0.5f), d(M::Talked, days > 0.3f ? 0.5f * T[SOCIAL] + 0.2f : 0), d(M::Blame, 0.7f * T[EMPATHY] * (1 - T[SELFISH]));
        d(M::Human, t.what == T_::HKilled ? 0.95f : 0), d(M::Beast, t.beast ? 0.9f : 0), d(M::Rite, corpse && corpse->e.dead && T[EMPATHY] > 0.35f ? 0.75f : 0), d(M::Keep, me.keep.how == life::Keep::Lives && me.keep.who == t.about ? 1.f : 0), d(M::Token, me.keep.how == life::Keep::Token ? 0.95f : 0);
        d(M::Empty, E[DESPAIR] > 0.4f ? 0.8f : 0), d(M::Live, days > 0.6f ? 0.8f * T[RESILIENT] : 0), d(M::Miss, days > 0.4f ? 0.6f : 0), d(M::Dream, days > 0.9f ? 0.35f + 0.3f * T[DRAMA] : 0), d(M::Seat, days > 0.5f ? 0.45f : 0);
        break;
    }
    // ---- a head that is not its own just now
    {
        namespace O = says::Odd;
        const float low = std::max(E[DESPAIR], 0.8f * sat(m.strain() - 0.6f)), hot = sat(1.4f * (me.e.sick() - 0.35f)), mad = me.e.demented ? 0.9f : sat(m.strain() - 1.4f);
        auto o = [&](int k, float x, float lean_) { if (x > 0.25f) want(0.25f + 0.75f * x * (0.75f + 0.35f * m.why.lean(uint32_t(k * 91 + 5) + uint32_t(lean_ * 10))), AIM_ODD, {Move::Odd, k}, -1, -1, -1); };
        for (int k : {O::Heavy, O::NoUse, O::Grey, O::Far, O::Blank, O::Nobody, O::Burden, O::Taste, O::Smile}) o(k, low, 0);
        o(O::Sleepless, m.need[N_REST] > 0.6f ? std::max(low, 0.6f) : 0, 0);
        for (int k : {O::Hot, O::Cold, O::Walls, O::Crawl, O::Faces, O::Float}) o(k, hot, 1);
        for (int k : {O::King, O::Voices, O::Eyes, O::Yesterday, O::NotMe, O::Belt, O::Fly, O::Laugh, O::Small, O::Back}) o(k, mad, 2);
        o(O::Dead, mad > 0.3f && grieved(me) ? mad + 0.1f : 0, 2);
    }
    // ---- what stands between us
    {
        namespace Q = says::Quar;
        const float hot = 0.25f + 0.45f * T[TEMPER] + 0.4f * E[ANGER] - 0.4f * love - 0.4f * r.fear * T[COWARD];
        auto q = [&](int k, float x) { if (x > 0) want(hot * (0.5f + 0.8f * x), AIM_QUARREL, {Move::Quar, k}, -1, -1, -1); };
        if (me.turf.on && you.e.id != me.mate && flat_(me.turf.at - foot(you)) < 0.045f && like < 0.35f) q(Q::Turf, 0.9f);
        if (const Thing* t = you.item >= 0 ? thing(you.item) : nullptr; t && t->id == me.dear.toy) q(Q::Toy, 1.3f);
        if (me.foe == you.e.id || r.hurt > 0.3f) q(Q::Push, r.tHurt < 20 ? 1.f : 0);
        if (his && his->lead == you.e.id && T[DOMINANT] > 0.65f) q(Q::Decide, 0.8f);
        if (mine && mine == his && T[DUTIFUL] > 0.6f && you.e.mind.trait[LAZY] > 0.75f) q(Q::Lazy, 0.6f);
        if (mine && mine == his && m.trust < -0.25f && you.e.mind.trust > 0.45f) q(Q::Human, 0.9f);
        for (const Tiding& t : me.tidings) if (t.about == you.e.id && t.belief > 0.4f && (t.what == T_::Betrayed || t.what == T_::Fled) && now() - std::min(t.at, now()) < 2500) { q(t.what == T_::Fled ? int(Q::Late) : int(Q::Traitor), 1.1f); break; }
        if (m.need[N_FOOD] > 0.5f && you.purse.x > 0.8f && me.purse.x < 0.1f && mine && mine == his) q(Q::Share, 0.7f);
        if (me.mate >= 0 && you.will.busy && you.will.now.deed == D_COURT && you.will.now.who == me.mate) q(Q::Near, 1.4f);
    }
    // ---- the human, among themselves. The same reasons as when it speaks to him (speak.cpp)
    {
        namespace H = says::OfHuman;
        namespace W = says::HuWhy;
        const auto why_ = reasons(me);
        const float w = 0.16f + 0.18f * T[TALKATIVE] + 0.12f * T[SOCIAL] + (length(eye - shoulder(me)) > 0.8f ? 0.06f : -0.05f);
        auto h = [&](int k, float x) { if (x > 0.12f) want(w + 0.55f * x, AIM_HUMAN, {Move::OfHuman, k}, -1, -1, -1); };
        auto R = [&](int k) { return why_[size_t(k)]; };
        h(H::Feeds, R(W::Fed)), h(H::Cleans, R(W::Cleaned)), h(H::Warm, 0.8f * R(W::Stroked)), h(H::Kind, 0.8f * R(W::GentleHand)), h(H::Saved, 0.8f * R(W::Saved)), h(H::Cruel, std::max(R(W::HandHurts), R(W::Torn))), h(H::Kills, R(W::Witness)), h(H::Tags, R(W::Tagged)),
            h(H::Locks, R(W::Locked)), h(H::Filth, R(W::Filth)), h(H::Need, 0.6f * R(W::Company)), h(H::Belt, 0.7f * R(W::Ship)), h(H::Steps, 0.7f * m.dread()), h(H::Trick, m.trust < -0.1f && m.belief[B_HAND_KIND] > 0.35f ? 0.5f : 0), h(H::Weak, mine && mine->grudge > 0.5f ? 0.6f : 0);
        const float idle = 0.5f * R(W::Question) + 0.25f * R(W::Thinking);
        for (int k : {H::Board, H::Huge, H::Hears, H::WhyKeep, H::Heart, H::Sleeps, H::Watches, H::Moody}) h(k, idle * (0.7f + 0.6f * m.why.lean(uint32_t(k) * 17 + 900)));
        h(H::Lonely, m.trust > 0.35f ? 0.5f * T[EMPATHY] : 0);
    }
    (void)c;
}
// Questions that the table cannot answer, because the answer is what it knows.
bool Stage::informs(Convo& c, Actor& me, Actor& you, const Line& l) {
    if (l.move == Move::IntroAsk) {
        namespace A = says::IntroAsk;
        namespace I = says::Intro;
        const Mind& m = me.e.mind;
        const auto& T = m.trait;
        if (T[TOUCHY] > 0.75f && bond(me, you.e.id) < 0.2f && sayable(me, {Move::WontTell, 0})) { c.put({Move::WontTell, says::WontTell::Ask}); return true; }
        const life::Commune* k = communeOf(me.e.id);
        int x = I::JobNone;
        switch (l.arg) {
            case A::From: x = site == FACTORY ? int(I::Belt) : me.tour.den >= 0 ? int(I::Road) : site == PIT || me.escapee ? int(I::Pit) : houseOf(foot(me)) >= 0 ? int(I::Cage) : int(I::House); break;
            case A::Job: x = k && k->lead == me.e.id ? int(I::JobLead) : me.drill > 0.4f ? int(I::JobFight) : T[EMPATHY] > 0.65f ? int(I::JobNurse) : T[DUTIFUL] > 0.6f ? int(I::JobWatch) : T[VIGOUR] > 0.7f ? int(I::JobCarry) : int(I::JobNone); break;
            case A::Like: x = m.trust > 0.5f ? int(I::LikeHuman) : me.dear.ofToy > 0.4f ? int(I::LikeToy) : T[GREED] > 0.55f ? int(I::LikeFood) : T[TALKATIVE] > 0.55f ? int(I::LikeTalk) : T[CURIOUS] > 0.5f ? int(I::LikeWalk) : int(I::LikeQuiet); break;
            case A::Fear: x = m.belief[B_HAND_CRUEL] > 0.5f ? int(I::FearHand) : m.annals.scar[C_KNIFE] > 0.3f ? int(I::FearBlade) : T[JUMPY] > 0.5f ? int(I::FearDark) : T[SOCIAL] > 0.6f ? int(I::FearAlone) : int(I::FearBeast); break;
            case A::Dream: x = std::max(dreamt(me, &you), int(I::DreamPeace)); break;
            case A::How: x = T[EMPATHY] > 0.5f ? int(I::Lost) : int(I::Years); break;
            case A::Commune: x = I::Commune; break;
            default: x = me.mate >= 0 ? int(I::Family) : int(I::FearAlone);
        }
        if (!sayable(me, {Move::Intro, x})) return false;
        c.put({Move::Intro, x});
        return true;
    }
    if (l.move != Move::Swap) return false;
    namespace S = says::Swap;
    if (l.arg == S::Fair || l.arg == S::Pay || l.arg == S::More) {         // so he wants to hear it
        const Tiding* best = nullptr;
        for (const Tiding& t : me.tidings) if (t.about != you.e.id && std::find(t.told.begin(), t.told.end(), you.e.id) == t.told.end() && (!best || t.weight > best->weight)) best = &t;
        if (!best) return sayable(me, {Move::Swap, S::Nothing}) ? c.put({Move::Swap, S::Nothing}), true : false;
        c.put(telling(me, you, *best));
        return true;
    }
    if (l.arg < S::AskOut || l.arg > S::AskFood) return false;
    auto fits = [&](const Tiding& t) {
        const char tone = says::EVENTS[t.what].tone;
        switch (l.arg) {
            case S::AskOut: return t.spot >= int(Spot::Road) && t.spot <= int(Spot::Drain);
            case S::AskPeople: return t.about >= 0 && t.about != me.e.id && t.about != you.e.id;
            case S::AskMeet: return t.what == T_::Gathering || t.what == T_::NewLead;
            case S::AskSafe: return t.spot >= 0 && (tone == 'f' || tone == 'e' || tone == 's');
            default: return t.what == T_::CrumbFound || t.what == T_::ServerFull || t.what == T_::AteWell;
        }
    };
    const Tiding* best = nullptr;
    for (const Tiding& t : me.tidings) if (t.about != you.e.id && fits(t) && std::find(t.told.begin(), t.told.end(), you.e.id) == t.told.end() && (!best || t.weight * t.belief > best->weight * best->belief)) best = &t;
    if (best && me.e.mind.trait[GREED] > 0.8f && bond(me, you.e.id) < 0.2f && !(c.quizzed >> 30 & 1) && sayable(me, {Move::Swap, S::Price})) { c.quizzed |= 1u << 30, c.put({Move::Swap, S::Price}); return true; }
    if (best) { c.put(telling(me, you, *best)), c.done |= 1u << AIM_TIDE; return true; }
    if (l.arg == S::AskMeet) if (life::Commune* k = communeOf(me.e.id)) for (const life::Commune::Mate& q : k->all) if (q.id == me.e.id && q.told) { if (life::Commune::Mate* z = k->mate(you.e.id)) z->told = true, toldOf_++; c.put({Move::Count, 0, -1, Topic::CommWhen}); return true; }
    return false;
}
// What is said also changes the one who hears it: a little of the speaker's nature stays with him, more if he looks up to him.
void Stage::colours(Actor& by, Actor& to, char tone) {
    Mind& q = to.e.mind;
    const Relation& r = q.relation(by.e.id);
    const float k = 0.0022f * sat(0.25f + 0.6f * r.respect + 0.5f * r.like + 0.4f * r.bond) * (1.2f - q.trait[STUBBORN]);
    auto bend = [&](Trait t, float to_) { const float d = k * (to_ - q.trait[t]); q.trait[t] = clampf(q.trait[t] + d, 0.02f, 0.98f), swayed_ += std::fabs(d); };
    switch (tone) {
        case 'h': bend(OPTIMIST, 1), bend(HUMOUR, 0.9f); break;
        case 's': bend(OPTIMIST, 0.1f), bend(EMPATHY, 0.9f); break;
        case 'a': bend(TEMPER, 0.95f), bend(GRUDGE, 0.9f); break;
        case 'f': bend(JUMPY, 0.9f), bend(COWARD, 0.8f); break;
        case 'd': bend(TRUSTING, 0.1f); break;
        case 'c': bend(EMPATHY, 1), bend(TRUSTING, 0.9f); break;
        case 'p': bend(BRAVADO, 0.9f), bend(LOYAL, 0.95f); break;
        case 'k': bend(DECEIT, 0.8f); break;
        case 'q': bend(CURIOUS, 0.95f); break;
        default: break;
    }
}
// How words out of the table work on the one they are said to.
void Stage::lands(Convo* c, Actor& by, Actor& to, const Line& l, Fx& fx) {
    const says::Word* w = word(l.move, l.arg);
    if (!w) return;
    Mind &m = by.e.mind, &q = to.e.mind;
    Relation& r = q.relation(by.e.id);
    const vec3 s = shoulder(by);
    colours(by, to, w->tone);
    switch (l.move) {
        case Move::Intro: r.known = sat(r.known + 0.10f), r.like = std::min(1.f, r.like + 0.02f); break;
        case Move::IntroBack: if (w->tone == 'd') r.like = std::max(-1.f, r.like - 0.03f); else closer(by, to, 0.02f), q.add(JOY, 0.06f); break;
        case Move::Secret: tide(to, T_::HeardSecret, by.e.id, to.body >= 0 ? foot(to) : to.tour.at, 0.6f), closer(by, to, 0.05f), q.relation(by.e.id).trust.prove(Trust::Shared, 6), m.ease(3); break;
        case Move::SecretBack: if (l.arg == says::SecretBack::Swear) { if (c) pledge(by, to, Pact::Secret, 900, 0, to.e.id, c->last); closer(by, to, 0.03f); } else if (w->tone == 'c') closer(by, to, 0.04f), q.ease(3); break;
        case Move::Invite: if (l.arg == says::Invite::Reject) feel(to, S_PARTED, 0.4f, by.e.id, s); break;
        case Move::InviteBack: if (l.arg == says::InviteBack::Swear || l.arg == says::InviteBack::Yes) by.seekT = 0, by.seeks = communeOf(to.e.id) ? communeOf(to.e.id)->id : -1; break;
        case Move::Mourn: q.add(SADNESS, 0.12f * q.trait[EMPATHY]), m.ease(3), m.emo[GRIEF] *= 0.97f, closer(by, to, 0.02f); break;
        case Move::MournBack:
            if (w->tone == 'c' || w->tone == 's') q.emo[GRIEF] *= 0.86f, q.emo[LONELY] *= 0.8f, q.ease(8), closer(by, to, 0.05f), feel(to, S_CONSOLED, 0.6f, by.e.id, s);
            else if (l.arg == says::MournBack::Revenge) q.add(ANGER, 0.2f), stir(to, 0.10f), stir(by, 0.10f);
            break;
        case Move::Odd: m.ease(4), q.add(FEAR, 0.10f * q.trait[COWARD]); break;
        case Move::OddBack: if (w->tone == 'c' || w->tone == 'h') q.ease(7), q.emo[LONELY] *= 0.85f, q.emo[DESPAIR] *= 0.94f, closer(by, to, 0.04f); else r.like = std::max(-1.f, r.like - 0.05f); break;
        case Move::Quar: feel(to, S_ACCUSED, 0.45f, by.e.id, s), q.vexed(by.e.id, 0.12f * (0.4f + q.trait[TEMPER])); if (c) c->sour = true; break;
        case Move::QuarBack:
            makesUp(c, by, to, l.arg, fx);
            break;
        case Move::OfHuman: {
            const float faith = sat(0.35f + 0.45f * r.like + 0.35f * r.bond), k = 0.025f * faith * (w->tone == 'h' ? 1.f : w->tone == 'a' || w->tone == 'f' || w->tone == 'd' ? -1.f : 0.f);
            q.trust = clampf(q.trust + k, -1, 1);
            break;
        }
        case Move::OfHumanBack: if (l.arg == says::OfHumanBack::Hate || l.arg == says::OfHumanBack::Leave) stir(to, 0.05f), stir(by, 0.05f); if (l.arg == says::OfHumanBack::Defend) q.trust = std::min(1.f, q.trust + 0.015f); break;
        case Move::Grasp: if (c && l.arg == G_::WontTell) pledge(by, to, Pact::Secret, 900, 0, to.e.id, AIM_TIDE); if (l.arg == G_::Safe || l.arg == G_::Glad || l.arg == G_::Praise || l.arg == G_::Believe) closer(by, to, 0.03f), q.add(JOY, 0.08f); break;
        case Move::Lead: r.respect = sat(r.respect + 0.004f), q.emo[FEAR] *= 0.96f; break;
        default: break;
    }
}
void Stage::makesUp(Convo* c, Actor& by, Actor& to, int arg, Fx& fx) {
    namespace B = says::QuarBack;
    Relation &r = to.e.mind.relation(by.e.id), &z = by.e.mind.relation(to.e.id);
    switch (arg) {
        case B::Sorry: to.e.mind.emo[ANGER] *= 0.6f, r.like = std::min(1.f, r.like + 0.05f); if (c) c->sour = false; break;
        case B::Half: case B::Fine: case B::Enough: case B::All: for (Actor* a : {&by, &to}) a->e.mind.emo[ANGER] *= 0.7f; closer(by, to, 0.02f), peaces_++; if (c) c->sour = false; break;
        case B::Come: case B::Fight: by.e.mind.vexed(to.e.id, 0.15f), to.e.mind.vexed(by.e.id, 0.15f); if (c) c->sour = true; break;
        case B::Grudge: case B::Leave: r.like = std::max(-1.f, r.like - 0.04f), z.like = std::max(-1.f, z.like - 0.04f); break;
        default: to.e.mind.vexed(by.e.id, 0.06f); break;
    }
    (void)fx;
}
bool Stage::grieved(const Actor& a) const {
    for (const Tiding& t : a.tidings) if ((t.what == T_::Died || t.what == T_::HKilled) && t.about >= 0 && a.e.mind.knows(t.about) && a.e.mind.knows(t.about)->like > 0.1f) return true;
    return false;
}
void Stage::stir(Actor& a, float k) { if (life::Commune* c = communeOf(a.e.id)) c->grudge = std::min(3.f, c->grudge + k * (0.4f + 0.6f * sat(0.4f - a.e.mind.trust))); }

// ================================================================================================= putting a sentence together
// Which of the five ways of speaking it uses: its own, as far as there are words for it; all the parts of a sentence in the same one.
int Stage::manner(const Actor& a, int id) const {
    float w[audio::PERSONAS];
    a.e.mind.persona(w);
    if (!bank || !bank->ready()) return int(std::max_element(w, w + audio::PERSONAS) - w);
    int best = -1;
    for (int c : bank->all(audio::TALK, id)) { const audio::Clip& k = (*bank)[c]; if (!k.by(a.e.look.voiceOf())) continue; if (k.who < audio::PERSONAS && (best < 0 || w[k.who] > w[best])) best = k.who; }
    return best < 0 ? 0 : best;
}
int Stage::piece(const Actor& a, Move m, int arg, int way_, bool after) {
    if (!bank || !bank->ready() || arg < 0) return -1;
    int best = -1;
    float top = -1;
    for (int c : bank->all(audio::TALK, says::BASE[int(m)] + arg)) {
        const audio::Clip& k = (*bank)[c];
        if (!k.by(a.e.look.voiceOf()) || (k.need && !holds(a, Claim(k.need)))) continue;
        float w = k.who == way_ ? 3.f : k.who == 0 ? 1.f : 0.f;
        w *= 1 - 0.9f * worn(a, bank->text(c));
        if (after && k.odd) w *= 0.05f;                            // "by the way, hey, ..."
        for (size_t i = heard_.size(); i-- > 0;) if (heard_[i] == c) { w *= heard_.size() - i < 60 ? 0.3f : 0.7f; break; }       // the one that has not been heard for longest
        if (w > top) top = w, best = c;
    }
    if (best >= 0) { heard_.push_back(best); if (heard_.size() > 600) heard_.erase(heard_.begin()); }
    return best;
}
// Says it in one breath. False: it has no words for the heart of it.
bool Stage::pronounce(Actor& a, const Line& l, float gain, Fx& fx, const Actor* to, Convo* c) {
    const int id = says::BASE[int(l.move)] + l.arg, way_ = manner(a, id);
    if (!bank || !bank->ready()) { a.speaking = 1.5f + (l.link >= 0 ? 0.7f : 0.f) + (l.spot >= 0 ? 0.6f : 0.f) + (l.about >= 0 || l.subj >= 0 ? 0.5f : 0.f) + (l.so >= 0 ? 1.4f : 0.f); return true; }
    const int core = piece(a, l.move, l.arg, way_, l.link >= 0 || l.about >= 0 || l.subj >= 0 || l.spot >= 0);
    if (core < 0) return false;
    int told = 0;
    if (std::string own = compose(a, to, c, l, way_, told); !own.empty() && (!takes || recorded(a, own))) {                // out of what it knows, not out of the script
        if (c) c->asked |= (told & 2 ? 1 : 0) | (told & 4 ? 2 : 0), c->facts |= told & 1 && l.move != Move::Tide && l.move != Move::Told ? 1 : 0;
        if (c && (l.move == Move::Tide || l.move == Move::Told || l.move == Move::Echo)) c->quizzed |= (told & 1 ? 1u << G_::Where : 0u) | (told & 2 ? 1u << G_::When : 0u);
        utter(a, std::move(own), core, gain, fx);
        parts_++, composed_++;
        return true;
    }
    // Everything that is to be said in one breath, as far as that has been recorded: with the name inside the sentence, or before it, and then with less and less.
    std::string s;
    int n = 0;
    const int link = l.link >= 0 ? piece(a, Move::Link, l.link, way_) : -1, at = l.spot >= 0 && l.spot < int(says::ARGS[int(Move::At)]) ? piece(a, Move::At, l.spot, way_) : -1,
              so = l.so >= 0 ? piece(a, Move::So, l.so, way_) : -1, who = l.about < 0 && l.subj >= 0 ? piece(a, Move::Who, l.subj, way_) : -1;
    const std::string whom = l.about >= 0 ? calls(a, l.about) : words(who);
    const auto build = [&](bool inside, bool linked, bool placed, bool follows, bool named_) {
        s.clear(), n = 0;
        const auto add = [&](std::string x) { if (x.empty()) return; if (!s.empty() && !s.ends_with("、") && !s.ends_with("。") && !s.ends_with("…") && !s.ends_with("！") && !s.ends_with("？")) s += "、"; s += x, n++; };
        if (linked) add(words(link));
        if (!s.empty() && words(core).starts_with(s)) s.clear();                                             // the sentence begins so of its own accord
        std::string heart = words(core);
        const bool in = inside && l.about >= 0 && phrase::name(heart, whom);                                 // where "that one" stands in the sentence
        if (named_ && !in) add(whom);
        if (placed) add(words(at));
        add(std::move(heart));
        if (follows) add(words(so));
        return !takes || recorded(a, s) != nullptr;
    };
    if (!build(true, true, true, true, true))
        for (int k = 0; k < 16 && !build(false, !(k & 1), !(k & 2), !(k & 4), !(k & 8)); k++) {}
    utter(a, std::move(s), core, gain, fx);
    parts_ += n > 1;
    return true;
}
// Said to somebody outside a conversation: on the way, in danger, in a fight. He answers, if there is an answer; so orders are obeyed or not.
bool Stage::speaks(Actor& a, Line l, int to, float force, Fx& fx) {
    if (a.e.dead || !hasFloor(a, force > 0.75f ? 2 : 1) || !moved(a, heart::words(l.move, l.arg)) || !mouth(a, to, force, 1)) return false;
    a.said = Topic::Count, a.sound = Voice::None, a.rank = force > 0.75f ? 2 : 1, a.breath = 0;
    if (!pronounce(a, l, 0.40f + 0.65f * force, fx, to >= 0 ? find(to) : nullptr)) return false;
    remembers(a, to, l);
    if (const says::Word* w = word(l.move, l.arg)) {
        const Actor* o = to >= 0 ? find(to) : nullptr;
        toneFace(a, w->tone, o ? restToWorld(*o, {0, 55, 8}) : a.regard, a.speaking);
    }
    uttered[size_t(l.move)]++;
    if (Actor* o = to >= 0 ? find(to) : nullptr) {
        if (onLine) onLine(a, *o, l);
        lands(nullptr, a, *o, l, fx);
        if (Line x; !o->e.dead && !o->e.mind.out() && o->e.organs.hears() > 0.25f && worded(*o, a, l, x)) replies_.push_back({a.speaking + 0.25f, o->e.id, a.e.id, x, 3});
    }
    return true;
}
void Stage::repartee(float dt, Fx& fx) {
    for (size_t i = 0; i < replies_.size();) {
        Repartee& r = replies_[i];
        if ((r.t -= dt) > 0) { i++; continue; }
        Actor *a = find(r.who), *o = find(r.to);
        if (a && r.alone > 0 && !a->e.dead && --r.tries >= 0) {
            if (a->speaking > 0.1f || a->e.mind.out() || !hasFloor(*a, r.alone > 0.6f ? 2 : 1)) { r.t = 0.5f; i++; continue; }
            const Repartee k = r;
            replies_.erase(replies_.begin() + long(i));
            saying(*a, k.l.move, k.l.arg, k.alone, fx, k.to);
            return;
        }
        if (!a || !o || a->e.dead || --r.tries < 0) { replies_.erase(replies_.begin() + long(i)); continue; }
        const Repartee k = r;
        if (!speaks(*a, k.l, o->e.id, 0.55f, fx)) { r.t = 0.8f; i++; continue; }
        replies_.erase(replies_.begin() + long(i));
        return;
    }
}
// Every word is noted, by the one who says it and by the one who hears it.
void Stage::remembers(Actor& a, int to, const Line& l) {
    if (l.topic != Topic::Count) return;
    const uint32_t key = uint32_t(int(l.move) * 4096 + l.arg);
    auto note = [&](std::vector<Actor::Voiced>& log, int with) { log.push_back({key, with, now(), l.move == Move::Tide || l.move == Move::Told ? l.whom : l.about}); if (log.size() > 3000) log.erase(log.begin(), log.begin() + 500); };
    note(a.voiced, to);
    if (Actor* o = to >= 0 ? find(to) : nullptr) note(o->heardLog, a.e.id);
    kinds_.insert(uint64_t(key) << 24 | uint64_t(uint8_t(l.link + 1)) << 18 | uint64_t(uint8_t(l.spot + 1) & 63) << 12 | uint64_t(uint8_t(l.so + 1) & 63) << 6 | uint64_t(l.about >= 0 ? 7 : l.subj + 1));
}
