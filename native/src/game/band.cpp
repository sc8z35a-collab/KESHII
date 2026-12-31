// Groups of every sort, who leads them and what they do together; and what they do when one of them is in trouble.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace R_ = says::Rally;
namespace O_ = says::Order;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

namespace {
enum Who : uint8_t { Lead, Deputy, Subject, Rest, Row, All };          // Row: one after the other
struct Beat {
    float at; Who who;
    Act act[3];
    float urge, sec, bend;             // bend: forward
    int say = -1;                      // says::Rally
    Mien wear = Mien::Calm;
    float hop = 0;
    uint8_t deed = 0;                  // something that really happens, see Stage::crewDeed
};
enum : uint8_t { NONE, FEED, HUDDLE, CALM, BLESS, OFFER, EXTORT, SWEAR, VOTE, CROWN, PRAISE, DARE, BANISH, INVITE, MARCH, SIT };
struct Script { Crew::Doing doing; float ring; float least; std::vector<Beat> beats; };       // ring: how far from the middle they stand

const std::vector<Script>& scripts() {
    using D = Crew::Doing;
    static const std::vector<Script> S = {
        {D::Trek, 0.05f, 2, {
            {0.0f, Lead, {Act::Beckon, Act::Point, Act::ArmsWide}, 1.2f, 1.6f, 0.05f, R_::HerdCall, Mien::Proud},
            {1.4f, Rest, {Act::FistPump, Act::Salute, Act::Wave}, 1.1f, 1.2f, 0.05f, R_::HerdYes, Mien::Smile, 0.1f},
            {1.0f, All, {Act::March, Act::SwingArms, Act::HandsBehind}, 1.0f, 1.0f, 0, -1, Mien::Calm, 0, MARCH},
            {9.0f, Lead, {Act::ArmOverBrow, Act::Telescope, Act::HandsHips}, 1.1f, 2.0f, 0.1f, -1, Mien::Curious}}},
        {D::Rest, 0.055f, 2, {
            {0.0f, Lead, {Act::Stretch, Act::WipeBrow, Act::PalmsOut}, 1.0f, 1.8f, 0, R_::HerdRest, Mien::Relieved},
            {1.4f, Rest, {Act::Stretch, Act::YawnCover, Act::HandsKnees}, 1.0f, 2.0f, 0.1f, -1, Mien::Relieved, 0, SIT},
            {6.0f, Deputy, {Act::ArmOverBrow, Act::Telescope, Act::Salute}, 1.1f, 2.0f, 0.05f, R_::Guard, Mien::Wary},
            {5.0f, Lead, {Act::ThumbUp, Act::Clap, Act::Stretch}, 1.0f, 1.4f, 0, -1, Mien::Smile}}},
        {D::Meal, 0.048f, 2, {
            {0.0f, Lead, {Act::Beckon, Act::ArmsWide, Act::Clap}, 1.2f, 1.6f, 0.08f, R_::FamilyMeal, Mien::Tender},
            {1.6f, Row, {Act::Eat, Act::Eat, Act::Offer}, 1.1f, 2.6f, 0.2f, -1, Mien::Beam, 0, FEED},
            {3.0f, All, {Act::BellyDrum, Act::Pat, Act::HandsLap}, 0.9f, 1.8f, 0, -1, Mien::Relieved}}},
        {D::Night, 0.036f, 2, {
            {0.0f, Lead, {Act::Beckon, Act::YawnCover, Act::ArmsWide}, 1.0f, 2.0f, 0, R_::FamilyNight, Mien::Tender},
            {1.8f, All, {Act::Hug, Act::Cradle, Act::Cling}, 0.9f, 4.0f, 0.1f, -1, Mien::Sleepy, 0, HUDDLE}}},
        {D::Scold, 0.050f, 3, {
            {0.0f, Lead, {Act::HandsHips, Act::FingerWag, Act::PalmsOut}, 1.3f, 2.0f, 0.14f, R_::FamilyScold, Mien::Indignant, 0, CALM},
            {1.8f, Subject, {Act::Bow, Act::WringHands, Act::Shrug}, 1.0f, 2.2f, 0.2f, -1, Mien::Bashful},
            {1.6f, Lead, {Act::Pat, Act::StrokeHead, Act::Hug}, 1.0f, 2.0f, 0.1f, R_::FamilyLove, Mien::Tender}}},
        {D::Embrace, 0.040f, 2, {
            {0.0f, Lead, {Act::Hug, Act::HeartArms, Act::HoldHand}, 1.1f, 2.4f, 0.12f, R_::FamilyLove, Mien::Tender, 0, HUDDLE},
            {1.4f, Subject, {Act::Hug, Act::WipeTears, Act::HandOnChest}, 1.1f, 2.6f, 0.08f, -1, Mien::Relieved},
            {0.8f, Rest, {Act::Hug, Act::Pat, Act::Clap}, 1.0f, 2.0f, 0.12f, -1, Mien::Tender}}},
        {D::Sermon, 0.070f, 3, {
            {0.0f, Lead, {Act::ArmsToHeaven, Act::Bless, Act::Conduct}, 1.3f, 2.6f, -0.12f, R_::FaithPreach, Mien::High},
            {2.4f, Rest, {Act::Supplicate, Act::Bow, Act::Clasp}, 1.1f, 2.6f, 0.25f, R_::FaithYes, Mien::Hopeful},
            {2.2f, Lead, {Act::Point, Act::ArmsToHeaven, Act::FistPump}, 1.3f, 2.2f, 0.05f, R_::FaithPreach, Mien::High, 0.1f},
            {2.2f, All, {Act::Clasp, Act::Supplicate, Act::Grovel}, 1.1f, 3.4f, 0.35f, R_::FaithPray, Mien::Hopeful, 0, BLESS},
            {2.6f, Rest, {Act::ArmsToHeaven, Act::Supplicate, Act::ArmsToHeaven}, 1.2f, 1.8f, -0.1f, R_::FaithYes, Mien::High, 0.12f}}},
        {D::Offering, 0.055f, 2, {
            {0.0f, Lead, {Act::Bless, Act::Beckon, Act::Clasp}, 1.0f, 2.0f, 0.15f, R_::FaithPray, Mien::Hopeful},
            {1.8f, Row, {Act::Offer, Act::Offer, Act::Bow}, 1.1f, 1.8f, 0.35f, -1, Mien::Hopeful, 0, OFFER},
            {1.4f, All, {Act::Clasp, Act::Bow, Act::Grovel}, 1.0f, 2.4f, 0.3f, R_::FaithPray, Mien::Hopeful, 0, BLESS}}},
        {D::Ecstasy, 0.060f, 3, {
            {0.0f, Lead, {Act::Dance, Act::ArmsToHeaven, Act::Sway}, 1.3f, 2.6f, 0, R_::FaithYes, Mien::High, 0.25f},
            {0.8f, All, {Act::Dance, Act::Sway, Act::ArmsToHeaven}, 1.3f, 2.4f, 0, R_::FaithYes, Mien::High, 0.3f},
            {1.8f, All, {Act::Sway, Act::Dance, Act::Clap}, 1.3f, 2.2f, 0, -1, Mien::High, 0.35f},
            {1.8f, All, {Act::ArmsToHeaven, Act::Dance, Act::Grovel}, 1.4f, 2.6f, -0.1f, R_::FaithYes, Mien::High, 0.3f, BLESS}}},
        {D::Parade, 0.045f, 2, {
            {0.0f, Lead, {Act::CrackFists, Act::HandsHips, Act::ChestThump}, 1.2f, 1.6f, -0.12f, R_::YankeeBoast, Mien::Smug},
            {1.4f, Rest, {Act::ShadowBox, Act::CrackFists, Act::ShakeFist}, 1.2f, 1.4f, -0.08f, R_::YankeeYes, Mien::Scornful, 0.1f},
            {0.8f, All, {Act::March, Act::HandsBehind, Act::Crossed}, 1.0f, 1.0f, -0.1f, -1, Mien::Scornful, 0, MARCH},
            {8.0f, Lead, {Act::Crossed, Act::HandsHips, Act::Flex}, 1.1f, 1.8f, -0.12f, R_::YankeeBoast, Mien::Proud}}},
        {D::Shakedown, 0.045f, 2, {
            {0.0f, Lead, {Act::CrackFists, Act::Point, Act::Beckon}, 1.3f, 1.8f, 0.16f, R_::YankeeThreat, Mien::Glare},
            {1.0f, Rest, {Act::Crossed, Act::CrackFists, Act::HandsHips}, 1.1f, 3.0f, 0.05f, -1, Mien::Sneer},
            {1.4f, Lead, {Act::MoneyRub, Act::Grip, Act::MoneyRub}, 1.2f, 1.8f, 0.2f, R_::YankeeBoast, Mien::Greedy, 0, EXTORT},
            {2.0f, Rest, {Act::PointLaugh, Act::ThumbDown, Act::SlowClap}, 1.1f, 1.8f, 0, R_::YankeeYes, Mien::Gloat}}},
        {D::Oath, 0.042f, 2, {
            {0.0f, Lead, {Act::Fists, Act::ShakeFist, Act::ShadowBox}, 1.2f, 2.0f, 0.15f, R_::YankeeOath, Mien::Roar},
            {1.8f, Row, {Act::Punch, Act::HighFive, Act::FistPump}, 1.2f, 1.2f, 0.18f, R_::YankeeYes, Mien::Roar, 0, SWEAR},
            {0.8f, All, {Act::FistPump, Act::WaveBoth, Act::Cheer}, 1.4f, 1.4f, -0.05f, R_::YankeeYes, Mien::Roar, 0.3f}}},
        {D::Elect, 0.060f, 3, {
            {0.0f, Lead, {Act::TalkHands, Act::ChinRub, Act::ArmsWide}, 1.1f, 2.2f, 0.05f, R_::Elect, Mien::Thinking},
            {1.8f, Row, {Act::Point, Act::ThumbUp, Act::ChinRub}, 1.2f, 1.6f, 0.08f, -1, Mien::Thinking, 0, VOTE},
            {1.2f, Subject, {Act::HandOnChest, Act::ArmsWide, Act::HandsHips}, 1.2f, 2.2f, 0, R_::Accept, Mien::Proud, 0, CROWN},
            {1.6f, Rest, {Act::Clap, Act::Bow, Act::Salute}, 1.2f, 1.8f, 0.05f, R_::HerdYes, Mien::Smile, 0.12f}}},
        {D::Council, 0.058f, 2, {
            {0.0f, Lead, {Act::TalkHands, Act::Steeple, Act::Point}, 1.1f, 2.2f, 0.05f, R_::HerdCall, Mien::Thinking},
            {2.0f, Rest, {Act::Listen, Act::ChinRub, Act::Crossed}, 1.0f, 3.0f, 0.05f, -1, Mien::Thinking},
            {1.6f, Deputy, {Act::TalkHands, Act::Shrug, Act::FingerWag}, 1.1f, 2.0f, 0.06f, R_::Guard, Mien::Thinking},
            {1.8f, All, {Act::ThumbUp, Act::HandOnChest, Act::FistPump}, 1.1f, 1.4f, 0, R_::HerdYes, Mien::Smile}}},
        {D::Honour, 0.055f, 2, {
            {0.0f, Lead, {Act::ArmsWide, Act::Point, Act::Beckon}, 1.2f, 2.2f, 0.05f, R_::Honour, Mien::Beam, 0, PRAISE},
            {1.6f, Rest, {Act::Clap, Act::Cheer, Act::ThumbUp}, 1.2f, 2.0f, 0.05f, R_::HerdYes, Mien::Smile, 0.1f},
            {1.0f, Subject, {Act::HandOnChest, Act::WipeTears, Act::Flex}, 1.2f, 2.2f, 0, -1, Mien::Bashful, 0.12f}}},
        {D::Challenge, 0.065f, 2, {
            {0.0f, Subject, {Act::Point, Act::ChestThump, Act::CrackFists}, 1.3f, 2.0f, 0.12f, R_::Challenge, Mien::Glare},
            {1.8f, Lead, {Act::Crossed, Act::ShakeFist, Act::HandsHips}, 1.2f, 1.8f, 0.05f, -1, Mien::Furious},
            {0.6f, Rest, {Act::CoverMouth, Act::Peer, Act::PalmsOut}, 1.1f, 2.0f, 0, -1, Mien::Shocked},
            {1.4f, Subject, {Act::Fists, Act::Push, Act::Fists}, 1.4f, 1.6f, 0.16f, -1, Mien::Roar, 0.1f, DARE}}},
        {D::Expel, 0.055f, 2, {
            {0.0f, Lead, {Act::Point, Act::ShooAway, Act::Point}, 1.3f, 2.2f, 0.12f, R_::Expel, Mien::Glare},
            {1.6f, Subject, {Act::Beg, Act::HeadInHands, Act::Crossed}, 1.2f, 2.0f, 0.1f, -1, Mien::Forlorn, 0, BANISH},
            {0.8f, Rest, {Act::Crossed, Act::Shrug, Act::ShooAway}, 1.0f, 2.0f, 0, -1, Mien::Resigned}}},
        {D::Recruit, 0.050f, 2, {
            {0.0f, Lead, {Act::Beckon, Act::Wave, Act::ArmsWide}, 1.1f, 2.0f, 0.08f, R_::Invite, Mien::Smile},
            {1.8f, Subject, {Act::ChinRub, Act::HandOnChest, Act::Shrug}, 1.0f, 1.8f, 0, -1, Mien::Thinking, 0, INVITE}}},
        {D::Defend, 0.050f, 2, {
            {0.0f, Lead, {Act::Point, Act::Fists, Act::ShakeFist}, 1.4f, 1.6f, 0.15f, R_::YankeeOath, Mien::Roar},
            {0.8f, Rest, {Act::Fists, Act::FistPump, Act::CrackFists}, 1.3f, 1.6f, 0.12f, R_::YankeeYes, Mien::Furious, 0.1f, DARE}}},
    };
    return S;
}
}  // namespace

// ------------------------------------------------------------------------------------------------- who belongs to whom
Crew* Stage::crewOf(const Actor& a) {
    if (a.gang < 0) return nullptr;
    for (Crew& c : crews) if (c.lead == a.gang) return &c;
    return nullptr;
}
std::vector<Actor*> Stage::members(const Crew& c) {
    std::vector<Actor*> v;
    for (auto& a : actors) if (a->gang == c.lead && !a->e.dead) v.push_back(a.get());
    std::stable_sort(v.begin(), v.end(), [&](Actor* x, Actor* y) { return (x->e.id == c.lead ? 9 : int(x->crewRank)) + x->merit * 0.01f > (y->e.id == c.lead ? 9 : int(y->crewRank)) + y->merit * 0.01f; });
    return v;
}
// What sort of a group it becomes lies with the one at its head, and with what they are to each other.
Crew::Kind Stage::crewKind(const Actor& lead) {
    const Mind& m = lead.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    float kin = 0, n = 0;
    for (auto& o : actors) if (o.get() != &lead && o->gang == lead.e.id && !o->e.dead) if (const Relation* r = m.knows(o->e.id)) kin += r->kin || r->trust.tie >= Tie::Family ? 1.f : 0.5f * r->bond, n++;
    const std::array<float, Crew::KINDS> v{0.42f + 0.12f * T(SOCIAL) + 0.02f * n, 0.45f * T(EMPATHY) + 0.25f * T(LOYAL) + 0.8f * (n > 0 ? kin / n : 0) + (lead.e.old() ? 0.2f : 0.f),
                                           0.75f * T(SUPERSTITIOUS) + 0.20f * T(TALKATIVE) + 0.15f * T(DRAMA), 0.35f * T(DOMINANT) + 0.35f * T(TEMPER) + 0.35f * T(BRAVADO) - 0.15f * T(POLITE)};
    return Crew::Kind(std::max_element(v.begin(), v.end()) - v.begin());
}
void Stage::enthrone(Crew& c, Actor& next) {
    const int was = c.lead;
    if (was == next.e.id) return;
    for (auto& a : actors) if (a->gang == was) a->gang = next.e.id;
    next.gang = next.e.id, next.crewRank = 3, c.lead = next.e.id;
    if (Actor* o = find(was); o && !o->e.dead) o->crewRank = 1;
    crowns_++;
    feel(next, S_RALLIED, 1), next.e.mind.add(SWAGGER, 0.3f), next.e.mind.add(JOY, 0.2f);
    for (auto& a : actors) if (a->gang == c.lead && a.get() != &next) { Relation& r = a->e.mind.relation(next.e.id); r.respect = sat(r.respect + 0.15f); }
}
// Keeps the books: old ties (Actor::gang) and groups are the same thing.
void Stage::rollCall() {
    for (size_t i = 0; i < crews.size();) {
        Crew& c = crews[i];
        std::vector<Actor*> in = members(c);
        Actor* lead = find(c.lead);
        if (in.size() < 2) { for (Actor* a : in) a->gang = -1, a->crewRank = 0; crews[i] = crews.back(), crews.pop_back(); continue; }
        if (!lead || lead->e.dead) {                               // it has lost its head: whoever stands next takes over, or they choose
            Actor* next = in[0];
            const int was = c.lead;
            for (Actor* a : in) a->e.mind.add(SADNESS, 0.15f);
            enthrone(c, *next);
            for (auto& a : actors) if (a->gang == was) a->gang = c.lead;
            c.unity *= 0.7f;
            if (in.size() >= 3 && !line()) crewOpen(c, Crew::Elect, in[0]->e.id);
        }
        i++;
    }
    for (auto& a : actors) {
        if (a->gang != a->e.id || a->e.dead || crewOf(*a) || crews.size() >= 6) continue;
        int n = 0;
        for (auto& o : actors) n += o->gang == a->e.id && !o->e.dead;
        if (n < 2) continue;
        Crew c;
        c.lead = a->e.id, c.home = foot(*a), c.born = lived_, a->crewRank = 3;
        c.kind = a->crewKind_ < Crew::KINDS ? Crew::Kind(a->crewKind_) : crewKind(*a);
        for (auto& o : actors) if (o->gang == a->e.id) o->crewKind_ = uint8_t(c.kind), o->crewRank = std::max<uint8_t>(o->crewRank, 1);
        crews.push_back(c), founded_[c.kind]++;
    }
    for (auto& a : actors) if (a->gang < 0) a->crewRank = 0, a->crewKind_ = 255; else if (Crew* c = crewOf(*a)) { a->crewKind_ = uint8_t(c->kind); if (!a->crewRank) a->crewRank = 1; }
}
// What nobody is called away from: somebody else depends on it, or it means everything to it.
bool Stage::engaging(Deed d) {
    switch (d) {
        case D_FEND: case D_RAID: case D_SAVE:
        case D_FLEE: case D_NURSE: case D_FREE: case D_PEE: case D_COUNCIL: case D_JOURNEY: case D_KEEP: case D_BEGHOME: case D_RECLAIM: case D_DEFEND: case D_ATTEND: case D_SHIELD: case D_DRAG: case D_DRESS: case D_LICKWOUND: case D_CONSOLE: case D_TEACH: case D_COURT: return true;
        default: return false;
    }
}
// It is talking, but nothing would be lost if they went on another time.
bool Stage::canWait(const Actor& a) const {
    if (a.talking < 0) return true;
    for (const Convo& c : convos_) if (!c.over && (c.who[0] == a.e.id || c.who[1] == a.e.id)) return c.turns >= 2 && a.speaking <= 0.05f;
    return true;
}
// Is this one free for something in company?
bool Stage::spare(const Actor& a) const {
    if (a.e.dead || a.held || a.hidden || a.air || a.squash > 0 || a.pinned || a.dying > 0 || a.guide.kind != Guide::None || a.place == AT_BOX || a.place == AT_PRESS || a.place == AT_GATE || a.place == AT_BELT) return false;
    if (a.e.mind.out() || a.e.mind.ordeal.rules() || a.e.mind.phys[AWAKE] < 0.3f || a.e.sick() > 0.7f || !canWait(a)) return false;
    return !a.will.busy || !(stanceOf(a.will.now.deed) == Stance::Hostile || engaging(a.will.now.deed));
}
// In an emergency it drops whatever it was about, even a quarrel or a chat.
bool Stage::rouses(const Actor& a) const {
    if (a.e.dead || a.held || a.hidden || a.air || a.squash > 0 || a.pinned || a.dying > 0 || a.guide.kind != Guide::None || a.place == AT_BOX || a.place == AT_PRESS || a.place == AT_GATE || a.place == AT_BELT) return false;
    return !a.e.mind.out() && !a.e.mind.ordeal.rules() && a.e.mind.phys[AWAKE] > 0.25f && a.e.sick() < 0.8f && !(a.will.busy && (a.will.now.deed == D_FREE || a.will.now.deed == D_NURSE));
}
void Stage::crewOpen(Crew& c, Crew::Doing d, int subject) {
    Actor* lead = find(c.lead);
    if (!lead || !spare(*lead)) return;
    const Script* s = nullptr;
    for (const Script& k : scripts()) if (k.doing == d) s = &k;
    if (!s) return;
    c.cast.clear();
    for (Actor* a : members(c)) if (spare(*a) && way(foot(*a), foot(*lead)) < 1.4f && a->e.id != c.lead) {
        // it is called; whether it leaves what it is at depends on what that is, and on what he is to it
        const Mind& q = a->e.mind;
        const Relation* r = q.knows(c.lead);
        const float word = sat(0.45f + 0.35f * (r ? r->respect : 0.f) + 0.25f * (r ? r->fear : 0.f) + 0.25f * q.trait[LOYAL] - 0.25f * q.trait[STUBBORN]);
        if (heeds(*a, D_GO, -1, foot(*lead), word)) c.cast.push_back(a->e.id);
    }
    if (float(c.cast.size()) + 1 < s->least) return;
    c.doing = d, c.beat = -1, c.t = 0, c.subject = subject;
    c.lately = {uint8_t(d), c.lately[0], c.lately[1], c.lately[2]};
    c.centre = c.settled && flat(c.home - foot(*lead)) < 0.5f && storeyOf(c.home) == storeyOf(foot(*lead)) ? c.home : foot(*lead);
    if (d == Crew::Shakedown || d == Crew::Recruit || d == Crew::Scold || d == Crew::Defend) if (const Actor* o = find(subject)) c.centre = foot(*o);
    if (d == Crew::Trek || d == Crew::Parade) c.centre = foot(*lead);
    doings_[d]++;
    // everybody comes and stands in a ring, the higher ones closer to the head of it
    const int n = int(c.cast.size()) + 1;
    auto call = [&](Actor& a, int i) {
        const float phi = 0.6f + 6.283f * float(i) / float(n);
        const vec3 p = c.centre + vec3{std::sin(phi), 0, std::cos(phi)} * (s->ring + 0.006f * float(std::max(0, n - 5)));
        a.will.interrupt();
        if (flat(foot(a) - p) > 0.03f) queue(a, D_WANDER, -1, -1, true, p, 0.026f);
        a.think = 0;
    };
    call(*lead, 0);
    for (int i = 0; i < int(c.cast.size()); i++) if (Actor* a = find(c.cast[size_t(i)])) call(*a, i + 1);
}
// What happens in truth when they do that.
void Stage::crewDeed(Crew& c, Actor& a, int deed, int index, Fx& fx) {
    Actor* lead = find(c.lead);
    Actor* sub = find(c.subject);
    Mind& m = a.e.mind;
    if (!lead) return;
    const vec3 s = shoulder(a);
    switch (deed) {
        case FEED: {                                               // the head of the family gives of what there is; he himself eats last
            float got = &a == lead ? 0.f : pay(*lead, a, std::min(0.5f, worth(lead->purse, 3) / float(std::max<size_t>(c.cast.size(), 1))));
            if (got <= 0) for (Crumbs& k : crumbs) if (k.ml > 0.05f && flat(k.p - foot(a)) < 0.12f) { got = std::min(k.ml, 0.2f), bite(a, k, fx); break; }
            if (got > 0) meals_++, a.e.mind.need[N_FOOD] = std::max(0.f, m.need[N_FOOD] - 0.25f), eatenWhite[a.e.id] += 0.12f, feel(a, S_HELPED, 0.6f, decent(*lead, a.e.id, true) ? c.lead : -1, shoulder(*lead)), fx.play(Snd::Munch, s, 0.18f, rng.range(0.9f, 1.2f));
            closer(a, *lead, 0.03f);
            break;
        }
        case HUDDLE:
            for (int id : c.cast) if (Actor* o = find(id); o && o != &a && length(shoulder(*o) - s) < 0.08f) closer(a, *o, 0.015f);
            m.add(RELIEF, 0.15f), m.emo[LONELY] *= 0.4f, m.emo[SADNESS] *= 0.8f, m.phys[CORTISOL] *= 0.92f;
            if (c.doing == Crew::Night && dark > 0.3f) queue(a, D_SLEEP);
            break;
        case CALM:                                                 // the quarrel between two of them ends here
            if (sub) if (Actor* o = victimOf(*sub) ? victimOf(*sub) : sub->lastFoe >= 0 ? find(sub->lastFoe) : nullptr; o && o->gang == c.lead) truce(*sub, *o, 120), sub->will.drop(), o->will.drop(), scolded_++;
            break;
        case BLESS:
            m.add(HOPE, 0.25f), m.add(JOY, 0.12f), m.emo[FEAR] *= 0.5f, m.phys[CORTISOL] *= 0.85f;
            m.belief[B_HAND_KIND] = sat(m.belief[B_HAND_KIND] + 0.02f), m.trait[SUPERSTITIOUS] = sat(m.trait[SUPERSTITIOUS] + 0.004f);
            m.relation(c.lead).respect = sat(m.relation(c.lead).respect + 0.03f);
            break;
        case OFFER: {                                              // a crumb for the hand that watches over them; it lies in the middle and belongs to nobody
            const float give = std::min(0.10f, std::max(a.purse.x, a.purse.y));
            if (give < 0.02f) { m.add(SHAME, 0.05f); break; }
            const bool black = a.purse.x < a.purse.y;
            (black ? a.purse.y : a.purse.x) -= give, offered_++;
            crumbs.push_back({c.centre + vec3{a.e.mind.why.range(-0.01f, 0.01f), 0.001f, a.e.mind.why.range(-0.01f, 0.01f)}, give, black, 0, -1});
            fx.play(Snd::SetDown, c.centre, 0.12f, 1.4f), m.add(HOPE, 0.1f);
            break;
        }
        case EXTORT: {
            if (!sub || sub->e.dead) break;
            const float nerve = chance(*sub, *lead) + 0.4f * sub->e.mind.trait[BRAVADO] + 0.3f * sub->e.mind.trait[STUBBORN] - 0.12f * float(c.cast.size());
            feel(*sub, S_MOCKED, 0.8f, c.lead, shoulder(*lead));
            if (nerve < 0.55f && worth(sub->purse, 3) > 0.05f) {
                pay(*sub, *lead, 0.5f * worth(sub->purse, 3)), act(*sub, Act::Beg, eyesOf(*lead), 1.2f, 2), feel(*sub, S_ROBBED, 0.6f, c.lead, shoulder(*lead)), extorted_++;
                for (int id : c.cast) if (Actor* k = find(id)) pay(*lead, *k, 0.1f * worth(lead->purse, 3));                // the share of those who stood by
            } else if (nerve > 0.75f) sub->think = 0, queue(*sub, a.e.mind.why.due(0.6f) ? D_SHOVE : D_GLARE, c.lead, -1, true, foot(*lead), 0.04f);
            else queue(*sub, D_FLEE, c.lead, -1, true, refuge(*sub, shoulder(*lead)), 0.03f);
            break;
        }
        case SWEAR:
            for (int id : c.cast) if (Actor* o = find(id); o && o != &a) { pledge(a, *o, Pact::Help, 900); o->e.mind.relation(a.e.id).trust.gain(1.5f); }
            pledge(a, *lead, Pact::Help, 900), pledge(*lead, a, Pact::Help, 900), oaths_++, c.unity = sat(c.unity + 0.08f);
            fx.play(Snd::HandClap, s, 0.25f, 0.8f);
            break;
        case VOTE: {                                               // for whom it thinks the most of; the ambitious think of themselves
            float best = -1;
            int pick = a.e.id;
            for (int k = -1; k < int(c.cast.size()); k++) {
                const Actor* o = find(k < 0 ? c.lead : c.cast[size_t(k)]);
                if (!o) continue;
                const Relation* r = m.knows(o->e.id);
                const float x = o == &a ? 0.35f + 0.5f * m.trait[DOMINANT] + 0.3f * m.trait[VAIN] - 0.4f * m.trait[COWARD] : (r ? 0.5f * r->respect + 0.4f * r->like + 0.4f * r->bond : 0.f) + 0.25f * might(*o) + 0.2f * o->e.mind.trait[DOMINANT] + 0.02f * o->merit;
                if (x > best) best = x, pick = o->e.id;
            }
            votes_.push_back({c.lead, pick});
            if (const Actor* o = find(pick)) a.regard = eyesOf(*o), a.regardT = 1.6f, act(a, pick == a.e.id ? Act::HandOnChest : Act::Point, eyesOf(*o), 1.2f, 1.5f);
            // when the last one has spoken, it is decided
            int top = 0;
            for (auto& [crew, who] : votes_) if (crew == c.lead) { int n = 0; for (auto& [d, w] : votes_) n += d == crew && w == who; if (n > top) top = n, c.subject = who; }
            (void)index;
            break;
        }
        case CROWN:
            std::erase_if(votes_, [&](auto& v) { return v.first == c.lead; });
            enthrone(c, a), c.unity = sat(c.unity + 0.12f);
            break;
        case PRAISE:
            if (!sub) break;
            sub->crewRank = std::min<uint8_t>(uint8_t(sub->crewRank + 1), 2), sub->merit *= 0.5f, honoured_++;
            feel(*sub, S_RALLIED, 1, c.lead, shoulder(*lead)), pay(*lead, *sub, 0.15f);
            for (int id : c.cast) if (Actor* o = find(id); o && o != sub) { Relation& r = o->e.mind.relation(sub->e.id); r.respect = sat(r.respect + 0.12f), r.like = clampf(r.like + 0.04f - 0.12f * o->e.mind.trait[JEALOUS], -1, 1); if (o->e.mind.trait[JEALOUS] > 0.65f) o->e.mind.add(ENVY, 0.3f), o->wear = Mien::Jealous, o->wearT = 3; }
            break;
        case DARE: {
            if (!sub || sub->e.dead) break;
            if (c.doing == Crew::Defend) { if (&a != sub) queue(a, chance(a, *sub) > 0.35f ? D_THREAT : D_GLARE, sub->e.id, -1, true, foot(*sub), 0.045f); break; }
            // does he stand his ground? What the others think of the two of them weighs as much as the fists
            float side = 0;
            for (int id : c.cast) if (const Actor* o = find(id); o && o != sub) { const Relation *x = o->e.mind.knows(sub->e.id), *y = o->e.mind.knows(c.lead); side += (x ? x->respect + 0.5f * x->like : 0.f) - (y ? y->respect + 0.5f * y->like : 0.f); }
            const float p = sat(0.5f * chance(*sub, *lead) + 0.25f + 0.18f * side + 0.2f * (sub->e.mind.trait[DOMINANT] - lead->e.mind.trait[STUBBORN]));
            if (a.e.mind.why.due(p)) { saying(*lead, Move::Rally, R_::Yield, 0.45f, fx, sub->e.id), act(*lead, Act::Shrug, eyesOf(*sub), 1.1f, 2), lead->wear = Mien::Resigned, lead->wearT = 3, lead->e.mind.add(SHAME, 0.3f), enthrone(c, *sub); }
            else if (strikes(*lead, *sub)) queue(*lead, D_FIGHT, sub->e.id, -1, true, foot(*sub), 0.034f), sub->merit = 0;
            else saying(*sub, Move::Rally, R_::Yield, 0.4f, fx, c.lead), sub->e.mind.add(SHAME, 0.3f), act(*sub, Act::HandsBehind, eyesOf(*lead), 1, 2), sub->merit = 0;
            break;
        }
        case BANISH:
            if (sub && sub != lead) sub->gang = -1, sub->crewRank = 0, sub->merit = 0, feel(*sub, S_PARTED, 0.8f, c.lead, shoulder(*lead)), expelled_++, queue(*sub, D_STROLL, -1, -1, true, refuge(*sub, c.centre), 0.03f);
            break;
        case INVITE: {
            if (!sub) break;
            const Mind& q = sub->e.mind;
            const Relation* r = q.knows(c.lead);
            const std::array<float, Crew::KINDS> fit{q.trait[SOCIAL], 0.5f * q.trait[EMPATHY] + 0.5f * q.emo[LONELY] + 0.3f * q.trait[LOYAL], q.trait[SUPERSTITIOUS] + 0.3f * q.emo[FEAR], 0.5f * q.trait[BRAVADO] + 0.5f * q.trait[TEMPER] + 0.2f * q.trait[COWARD]};
            const float yes = 0.15f + 0.6f * fit[c.kind] + 0.5f * (r ? r->like + 0.4f * r->respect : 0.f) + 0.25f * q.social - 0.35f * q.trait[DOMINANT];
            if (a.e.mind.why.due(yes)) sub->gang = c.lead, sub->crewRank = 1, saying(*sub, Move::Rally, R_::Join, 0.5f, fx, c.lead), feel(*sub, S_GANG, 1, c.lead, shoulder(*lead)), act(*sub, Act::FistPump, eyesOf(*lead), 1.1f, 1.4f), joined_++, warm(*sub, *lead, 0.08f);
            else saying(*sub, Move::Rally, R_::Refuse, 0.4f, fx, c.lead), act(*sub, Act::ShooAway, eyesOf(*lead), 1.1f, 1.5f), lead->e.mind.relation(sub->e.id).like -= 0.04f;
            break;
        }
        case MARCH: {                                              // in file, the head in front, each in the steps of the one before
            if (&a == lead) {
                c.home = c.settled ? c.home : foot(a);
                const vec3 to = c.kind == Crew::Yankee || !c.settled ? spot(a, 0.16f, 0.40f) : spot(a, 0.10f, 0.28f);
                c.centre = to;
                queue(a, D_WANDER, -1, -1, true, to, 0.03f);
                if (c.kind == Crew::Yankee) a.a.wiggle = 0.5f;
            } else {
                const vec3 d = normalize(foot(*lead) - c.centre + vec3{1e-3f, 0, 0}), n{d.z, 0, -d.x};
                queue(a, D_WANDER, -1, -1, true, c.centre + d * (0.034f * float(index / 2 + 1)) + n * (index % 2 ? 0.020f : -0.020f), 0.03f);
            }
            marches_++;
            break;
        }
        case SIT: queue(a, D_REST), m.phys[FATIGUE] *= 0.9f; break;
        default: break;
    }
}
// What is this group in the mood for?
void Stage::crewThink(Crew& c, Fx& fx) {
    Actor* lead = find(c.lead);
    if (!lead || !spare(*lead) || line()) { c.wait = 3; return; }
    std::vector<Actor*> in = members(c);
    const Mind& m = lead->e.mind;
    float hungry = 0, sad = 0, tired = 0, scared = 0, n = float(in.size());
    Actor *low = nullptr, *best = nullptr, *rebel = nullptr, *rowdy = nullptr, *out = nullptr, *prey = nullptr, *traitor = nullptr;
    for (Actor* a : in) {
        const Mind& q = a->e.mind;
        hungry += q.need[N_FOOD] / n, tired += q.phys[FATIGUE] / n, scared += q.show(FEAR) / n, sad += std::max(q.show(SADNESS), q.show(LONELY)) / n;
        if (a == lead || !spare(*a)) { if (a != lead && a->will.busy && a->will.now.deed == D_FIGHT) if (Actor* v = victimOf(*a); v && v->gang == c.lead) rowdy = a; continue; }
        if (std::max(q.show(SADNESS), std::max(q.show(LONELY), q.phys[TEARS])) > 0.45f) low = a;
        if (a->merit > 2 && a->crewRank < 2 && (!best || a->merit > best->merit)) best = a;
        const Relation* r = q.knows(c.lead);
        if (q.trait[DOMINANT] > 0.62f && (r ? r->respect + 0.6f * r->like : 0.f) < 0.25f + 0.3f * (1 - c.unity) && lived_ - c.born > 40) rebel = a;
        if (const Relation* t = m.knows(a->e.id); t && t->like < -0.45f) traitor = a;
    }
    for (auto& a : actors) if (a->gang != c.lead && spare(*a) && a->e.id != c.lead && way(foot(*a), foot(*lead)) < 0.6f) {
        const Relation* r = m.knows(a->e.id);
        if (a->gang < 0 && (!r || r->like > -0.1f) && (!out || a->e.mind.why.due(0.4f))) out = a.get();
        if ((!r || r->like < 0.25f) && worth(a->purse, 3) > 0.1f && (!prey || a->e.mind.why.due(0.4f))) prey = a.get();
    }
    std::array<float, Crew::DOINGS> v;
    v.fill(-1);
    const bool night = dark > 0.35f;
    v[Crew::Honour] = best ? 0.7f + 0.1f * best->merit : -1, v[Crew::Challenge] = rebel ? 0.65f + 0.4f * rebel->e.mind.trait[DOMINANT] : -1, v[Crew::Expel] = traitor && n > 2 ? 0.8f : -1;
    v[Crew::Recruit] = out && n < 9 ? 0.45f + 0.35f * m.trait[SOCIAL] : -1, v[Crew::Scold] = rowdy ? 1.2f : -1, v[Crew::Council] = 0.25f + 0.2f * m.trait[TALKATIVE] + 0.3f * scared;
    switch (c.kind) {
        case Crew::Herd: v[Crew::Trek] = 0.5f + 0.3f * m.trait[CURIOUS] - 0.5f * tired - (night ? 0.4f : 0.f), v[Crew::Rest] = 0.2f + 0.9f * tired + (night ? 0.3f : 0.f), v[Crew::Meal] = 0.9f * hungry; break;
        case Crew::Family: v[Crew::Meal] = 0.35f + 1.0f * hungry, v[Crew::Night] = night ? 0.9f : 0.5f * tired, v[Crew::Embrace] = low ? 0.9f : 0.3f + 0.4f * sad, v[Crew::Rest] = 0.4f * tired; break;
        case Crew::Faith: v[Crew::Sermon] = 0.6f + 0.4f * scared, v[Crew::Offering] = 0.45f, v[Crew::Ecstasy] = 0.4f + 0.3f * m.emo[JOY] - 0.4f * tired, v[Crew::Embrace] = low ? 0.4f : -1; break;
        case Crew::Yankee: v[Crew::Parade] = 0.6f - 0.4f * tired, v[Crew::Shakedown] = prey ? 0.55f + 0.3f * m.trait[GREED] + 0.2f * m.trait[CRUEL] : -1, v[Crew::Oath] = 0.35f + 0.4f * (1 - c.unity), v[Crew::Rest] = 0.6f * tired; break;
        default: break;
    }
    int pick = -1;
    float top = 0.2f;
    for (int i = 1; i < Crew::DOINGS; i++) if (v[size_t(i)] > 0) {
        const float x = v[size_t(i)] + 0.45f * why.range(0, 1) - (c.lately[0] == i ? 0.9f : c.lately[1] == i ? 0.45f : c.lately[2] == i ? 0.2f : 0.f);
        if (x > top) top = x, pick = i;
    }
    c.wait = why.range(9, 24);
    if (pick < 0) return;
    Actor* sub = pick == Crew::Honour ? best : pick == Crew::Challenge ? rebel : pick == Crew::Expel ? traitor : pick == Crew::Recruit ? out : pick == Crew::Scold ? rowdy : pick == Crew::Shakedown ? prey : pick == Crew::Embrace ? (low ? low : in.size() > 1 ? in[1 + size_t(why.turn(int(in.size()) - 1))] : nullptr) : nullptr;
    crewOpen(c, Crew::Doing(pick), sub ? sub->e.id : -1);
    (void)fx;
}
void Stage::crewing(float dt, Fx& fx) {
    if ((crewT_ += dt) > 1) crewT_ = 0, rollCall(), assemble();
    for (size_t i = 0; i < crewDue_.size();) {
        auto& d = crewDue_[i];
        if ((d.wait -= dt) > 0) { i++; continue; }
        Actor* a = find(d.id);
        if (a && d.late < 9 && excused(*a)) { d.wait = 0.5f, d.late += 0.5f, i++; continue; }     // it is talking to somebody: it finishes that first
        const auto q = d;
        crewDue_[i] = crewDue_.back(), crewDue_.pop_back();
        Crew* c = nullptr;
        for (Crew& k : crews) if (k.lead == q.crew) c = &k;
        if (!a || !c || !spare(*a)) continue;
        aside(*a);
        for (const Script& s : scripts()) if (int(s.doing) == q.doing && q.beat < int(s.beats.size())) {
            const Beat& b = s.beats[size_t(q.beat)];
            const Actor* face = find(q.id == c->lead ? (c->subject >= 0 && c->subject != q.id ? c->subject : c->cast.empty() ? -1 : c->cast[size_t(q.beat) % c->cast.size()]) : c->lead);
            const Mind& m = a->e.mind;
            const vec3 to = face ? eyesOf(*face) : c->centre + vec3{0, 0.05f, 0};
            const int pick = m.trait[SOCIAL] + m.trait[VIGOUR] > 1.1f ? why.turn(2) : why.turn(3);
            const float fire = 0.8f + 0.25f * m.trait[VIGOUR] + 0.15f * m.trait[DRAMA];
            if (a->e.hands()) act(*a, b.act[pick], to, b.urge * fire, b.sec * why.range(0.85f, 1.2f));
            a->order.lean = {b.bend * fire, 0, 0}, a->regard = to, a->regardT = b.sec, a->think = std::max(a->think, b.sec);
            if (b.wear != Mien::Calm) a->wear = b.wear, a->wearT = b.sec + 0.4f;
            if (b.hop > 0 && !a->air) { phys::Body& p = phys.bodies[size_t(a->body)]; p.wake(), kick(*a, vec3{0, b.hop * fire, 0}); }
            if (b.say >= 0 && (b.who == Lead || b.who == Subject || b.who == Deputy || q.index < 2 || why.due(0.35f))) saying(*a, Move::Rally, b.say, 0.5f, fx, face ? face->e.id : -1);
            if (b.deed) crewDeed(*c, *a, b.deed, q.index, fx);
            crewBeats_++;
            break;
        }
    }
    for (size_t ci = 0; ci < crews.size(); ci++) {
        Crew& c = crews[ci];
        if (c.doing == Crew::Nothing) { if ((c.wait -= dt) <= 0) crewThink(c, fx); continue; }
        const Script* s = nullptr;
        for (const Script& k : scripts()) if (k.doing == c.doing) s = &k;
        Actor* lead = find(c.lead);
        c.t += dt;
        auto stop = [&] { c.doing = Crew::Nothing, c.wait = why.range(10, 26), c.beat = -1; };
        if (!s || !lead || lead->e.dead || lead->held) { stop(); continue; }
        if (c.beat < 0) {                                          // not before most of them are there
            int there = 0;
            for (int id : c.cast) if (const Actor* a = find(id)) there += flat(foot(*a) - c.centre) < s->ring + 0.05f;
            if (c.t < 12 && (there * 10 < int(c.cast.size()) * 7 || flat(foot(*lead) - c.centre) > s->ring + 0.05f)) continue;
            c.beat = 0, c.t = 0;
        }
        const Beat& b = s->beats[size_t(c.beat)];
        if (c.t < b.at) continue;
        c.t = 0;
        float took = 0;
        auto cue = [&](int id, float wait, int index) { crewDue_.push_back({wait, id, c.lead, int(c.doing), c.beat, index}); };
        switch (b.who) {
            case Lead: cue(c.lead, 0, 0); break;
            case Deputy: cue(c.cast.empty() ? c.lead : c.cast[0], 0, 0); break;
            case Subject: cue(c.subject >= 0 ? c.subject : c.lead, 0, 0); break;
            case Rest: for (int i = 0; i < int(c.cast.size()); i++) if (c.cast[size_t(i)] != c.subject) cue(c.cast[size_t(i)], why.range(0, 0.4f), i); break;
            case Row: cue(c.lead, 0, 0); for (int i = 0; i < int(c.cast.size()); i++) cue(c.cast[size_t(i)], 0.8f * float(i + 1), i + 1); took = 0.8f * float(c.cast.size()); break;
            case All: cue(c.lead, 0, 0); for (int i = 0; i < int(c.cast.size()); i++) cue(c.cast[size_t(i)], why.range(0.03f, 0.35f), i); break;
        }
        c.t = -took;
        if (++c.beat < int(s->beats.size())) continue;
        c.unity = sat(c.unity + (c.doing == Crew::Challenge || c.doing == Crew::Expel ? -0.1f : 0.03f));
        if (c.doing == Crew::Trek && !c.settled && why.due(0.5f)) c.home = c.centre, c.settled = true;      // here it is good to be
        for (int id : c.cast) if (Actor* a = find(id)) { closer(*a, *lead, 0.012f); a->e.mind.emo[LONELY] *= 0.6f, a->e.mind.need[N_COMPANY] *= 0.6f; }
        stop();
    }
}
// A few who like each other and belong to nobody put their heads together: somebody ought to lead.
void Stage::assemble() {
    if (line() || crews.size() >= 5 || why.range(0, 1) > 0.07f) return;
    for (auto& up : actors) {
        Actor& a = *up;
        if (a.gang >= 0 || !spare(a) || a.e.mind.trait[SOCIAL] + a.e.mind.trait[DOMINANT] + 0.5f * a.e.mind.trait[SUPERSTITIOUS] < 1.0f) continue;
        std::vector<Actor*> with;
        for (auto& o : actors) if (o.get() != &a && o->gang < 0 && spare(*o) && way(foot(a), foot(*o)) < 0.45f)
            if (const Relation *r = a.e.mind.knows(o->e.id), *q = o->e.mind.knows(a.e.id); r && q && r->like + q->like > 0.20f && o->e.mind.trait[DOMINANT] + (o->e.mind.contrary ? 1.f : 0.f) < 1.3f) with.push_back(o.get());
        if (with.size() < 2) continue;
        a.gang = a.e.id, a.crewKind_ = 255;
        for (Actor* o : with) o->gang = a.e.id;
        rollCall();
        if (Crew* c = crewOf(a)) crewOpen(*c, Crew::Elect, a.e.id);
        return;
    }
}
// Every tick, for each of them: his place in the group shows in how he behaves towards the others.
void Stage::belong(Actor& a, float dt, Fx& fx) {
    a.merit = std::max(0.f, a.merit - dt * 0.004f);
    Crew* c = crewOf(a);
    if (!c || !spare(a) || a.will.busy || a.order.left > 0) return;
    Actor* lead = find(c->lead);
    if (!lead || lead == &a || length(shoulder(*lead) - shoulder(a)) > 0.12f || !a.e.mind.why.builds(dt * 0.05f)) return;
    a.regard = eyesOf(*lead), a.regardT = 1.5f;
    act(a, c->kind == Crew::Yankee ? Act::Salute : c->kind == Crew::Faith ? Act::Clasp : c->kind == Crew::Family ? Act::HoldHand : Act::Wave, eyesOf(*lead), 1, 1.4f), a.order.lean = {c->kind == Crew::Yankee || c->kind == Crew::Faith ? 0.3f : 0.1f, 0, 0};
    if (a.e.mind.why.due(0.4f)) saying(a, Move::Rally, c->kind == Crew::Yankee ? R_::YankeeYes : c->kind == Crew::Faith ? R_::FaithYes : R_::HerdYes, 0.35f, fx, lead->e.id);
}

// ------------------------------------------------------------------------------------------------- when one of them is in trouble
float Stage::plight(const Actor& v) const {
    if (v.e.dead || v.hidden || v.place == AT_BOX) return 0;
    float n = 1.6f * v.e.bleeding() + 0.8f * smooth(0.75f, 0.45f, v.e.blood) + (v.e.mind.out() ? 0.5f : 0.f) + 0.16f * float(v.e.mind.ordeal.tier()) + (v.dying > 0 ? 0.6f : 0.f) + (v.pinned && !v.held ? 0.5f : 0.f) + (v.held && threat_ ? 0.45f : 0.f) + 0.3f * v.e.health.peril();
    if (v.e.exposed() < 0.02f && v.e.bleeding() < 0.02f && !v.pinned && !v.held) n *= 0.5f;
    return n;
}
void Stage::muster(float dt, Fx& fx) {
    if ((teamT_ += dt) < 0.25f) return;
    dt = teamT_, teamT_ = 0;
    auto team = [&](int victim) -> Team* { for (Team& t : teams) if (t.victim == victim) return &t; return nullptr; };
    // somebody sees it and takes things in hand
    for (auto& up : actors) {
        Actor& v = *up;
        const float need = plight(v);
        if (need < 0.55f || team(v.e.id) || teams.size() >= 3) continue;
        Actor* boss = nullptr;
        float top = 0.80f - 0.30f * std::min(need, 1.6f);                   // the worse it is, the less it takes for somebody to step forward
        int near = 0;
        for (auto& k : actors) {
            if (k.get() == &v || !rouses(*k) || way(foot(*k), foot(v)) > 0.7f) continue;
            // it sees it, or hears him
            if (!seen(*k, shoulder(v)) && !(way(foot(*k), foot(v)) < 0.45f && (v.speaking > 0 || v.e.mind.painTotal() > 0.35f))) continue;
            near++;
            const Mind& m = k->e.mind;
            const Crew* c = crewOf(*k);
            const Relation* r = m.knows(v.e.id);
            const float x = 0.4f * m.trait[DOMINANT] + 0.35f * m.trait[DUTIFUL] + 0.35f * m.trait[EMPATHY] + 0.3f * m.trait[CLEVER] + 0.5f * k->drill + (c && c->lead == k->e.id ? 0.4f : 0.f) + 0.4f * (r ? r->like + r->bond : 0.f) - 0.9f * m.show(PANIC) - 0.4f * m.trait[COWARD] - 0.3f * m.trait[SELFISH] + 0.35f * k->e.mind.why.range(0, 1);
            if (x > top) top = x, boss = k.get();
        }
        if (!boss || near < 2) continue;
        Team t;
        t.boss = boss->e.id, t.victim = v.e.id, t.need = need;
        teams.push_back(t), musters_++, feel(v, S_HELPED, 0.3f, decent(*boss, v.e.id, true) ? t.boss : -1, shoulder(*boss));
        aside(*boss), boss->will.drop(), boss->wear = Mien::Roar, boss->wearT = 1.5f;
    }
    for (size_t i = 0; i < teams.size();) {
        Team& t = teams[i];
        Actor *boss = find(t.boss), *v = find(t.victim);
        t.t += dt, t.wait -= dt;
        const float need = v ? plight(*v) : 0;
        t.calm = need < 0.22f ? t.calm + dt : 0;
        const bool lost = !v || v->e.dead, lasted = t.t > 50;
        if (!boss || boss->e.dead || boss->held || boss->e.mind.out()) t.over = true;                 // without a head it falls apart
        if (t.over || lost || lasted || t.calm > 1.5f) {
            // what they have been through together stays
            const bool well = !lost && need < 0.6f * t.need;
            int n = 0;
            for (Team::Hand_& h : t.hands) if (h.state == 3 || h.state == 2) if (Actor* a = find(h.id)) {
                if (h.state == 2 && well) tasksDone_[h.task]++;            // stood by until it was over
                n++, a->drill = sat(a->drill + (well ? 0.10f : 0.05f) * (0.5f + a->e.mind.trait[LEARNING])), a->merit += well ? 1.2f : 0.5f, befalls(*a, says::Tide::Drill, 0.4f, 0.3f);
                if (well) a->e.mind.add(JOY, 0.2f), a->e.mind.add(SWAGGER, 0.15f), act(*a, fitting(*a, {Act::HighFive, Act::ThumbUp, Act::WipeBrow}), shoulder(*v), 1.1f, 1.5f), closer(*a, *v, 0.05f), v->e.mind.relation(a->e.id).trust.prove(Trust::Stood, 10);
                if (boss && boss != a) closer(*a, *boss, 0.03f);
            }
            if (boss && !boss->e.dead && n) { boss->drill = sat(boss->drill + 0.08f), boss->merit += 1.5f; for (Team::Hand_& h : t.hands) if (Actor* a = find(h.id)) { Relation& r = a->e.mind.relation(t.boss); r.respect = sat(r.respect + (well ? 0.08f : 0.02f)); } }
            (well ? rescues_ : failed_) += n > 0;
            teams[i] = teams.back(), teams.pop_back();
            continue;
        }
        // ---- what has to be done, the most urgent first
        const vec3 at = foot(*v);
        const bool menace = threat_ && hand_.there && length(hand_.p - shoulder(*v)) < 0.35f;
        int crowd = 0, close = 0;
        for (auto& k : actors) if (k.get() != v && !k->e.dead && flat(foot(*k) - at) < 0.07f) crowd++;
        for (auto& k : actors) if (k.get() != v && !k->e.dead && way(foot(*k), at) < 0.6f) close++;
        bool rags = false;
        for (const Loose& l : loose) rags |= l.keeper < 0 && !l.held && l.body >= 0 && way(phys.bodies[size_t(l.body)].p, at) < 0.9f;
        std::array<float, Team::TASKS> w{};
        const bool reach = !v->held;
        w[Team::Press] = reach && v->e.bleeding() > 0.05f ? 1.3f : 0;
        w[Team::Cloth] = reach && v->e.openWounds() > 0 ? rags ? 1.15f : 0.8f : 0;
        w[Team::Carry] = reach && (v->tied() || (v->e.mind.out() && (menace || filthAt(at) > 0.5f))) ? 1.2f : 0;
        w[Team::Shield] = menace && reach ? 1.1f : 0;
        w[Team::Distract] = menace || v->held ? 1.0f : 0;
        w[Team::Watch] = !menace && !v->held ? 0.55f : 0;
        w[Team::Call] = close < 3 && actors.size() > 4 ? 0.7f : 0;
        w[Team::Back] = crowd > 4 ? 0.6f : 0;
        w[Team::Hand] = reach && !v->e.mind.out() ? 0.45f + 0.4f * v->e.mind.show(FEAR) : 0;
        w[Team::Food] = reach && v->e.mind.need[N_FOOD] > 0.55f && v->e.bleeding() < 0.05f ? 0.6f : 0;
        for (const Team::Hand_& h : t.hands) if (h.state < 3) w[h.task] = 0;
        if (t.wait <= 0 && rouses(*boss) && boss->speaking <= 0.1f && t.hands.size() < 7) {
            int task = -1;
            float top = 0.4f;
            for (int k = 0; k < Team::TASKS; k++) if (w[size_t(k)] > top) top = w[size_t(k)], task = k;
            // the right one for it
            Actor* who = nullptr;
            float fit = -1e9f;
            for (auto& k : actors) {
                if (task < 0 || k.get() == v || k.get() == boss || !rouses(*k) || way(foot(*k), foot(*boss)) > 0.8f) continue;
                if (std::any_of(t.hands.begin(), t.hands.end(), [&](const Team::Hand_& h) { return h.id == k->e.id && (h.state < 3 || t.t - h.t < 6); })) continue;
                const Mind& m = k->e.mind;
                const bool hands = k->e.hands() > 0;
                if (!hands && (task == Team::Press || task == Team::Cloth || task == Team::Carry || task == Team::Food)) continue;
                const float d = flat(foot(*k) - at);
                float x = -1.5f * d + 0.4f * k->drill + 0.2f * k->e.mind.why.range(0, 1);
                if (task == Team::Press || task == Team::Hand) x += 0.5f * m.trait[EMPATHY];
                if (task == Team::Shield || task == Team::Distract) x += 0.7f * m.trait[BRAVADO] - 0.8f * m.trait[COWARD];
                if (task == Team::Carry) x += 0.6f * might(*k);
                if (task == Team::Call || task == Team::Cloth || task == Team::Food) x += 0.4f * m.trait[AGILE] + 0.3f * m.trait[VIGOUR];
                if (task == Team::Watch) x += 0.4f * m.trait[JUMPY] + 0.3f * m.trait[FOCUS];
                if (task == Team::Cloth && !k->e.naked()) x += 0.2f;
                if (x > fit) fit = x, who = k.get();
            }
            if (who && task >= 0) {
                boss->regard = eyesOf(*who), boss->regardT = 1.4f;
                // the sign that goes with it: at him, then what he is to do
                static const Act SIGN[Team::TASKS] = {Act::PressWound, Act::Rip, Act::Haul, Act::ArmOverBrow, Act::Beckon, Act::Shield, Act::Wave, Act::PalmsOut, Act::HoldHand, Act::Eat};
                act(*boss, why.due(0.45f) ? Act::Point : SIGN[task], why.due(0.5f) ? eyesOf(*who) : shoulder(*v), 1.35f, 1.3f), boss->order.lean = {0.14f, 0, 0}, boss->wear = Mien::Roar, boss->wearT = 1.2f;
                saying(*boss, Move::Order, task, 0.7f, fx, who->e.id);
                aside(*who), feel(*who, S_ORDERED, 0.5f, t.boss, shoulder(*boss));
                who->regard = eyesOf(*boss), who->regardT = 1.0f;
                t.hands.push_back({who->e.id, uint8_t(task), 0, t.t}), t.wait = why.range(0.9f, 1.6f) * (1.2f - 0.5f * boss->drill), orders_[task]++;
            } else t.wait = 0.8f;
        }
        // the one in charge does not stand about either
        if (spare(*boss) && !boss->will.busy && boss->order.left <= 0 && t.wait < 0.3f && reach && boss->e.hands()) queue(*boss, v->e.bleeding() > 0.05f ? D_NURSE : D_COMFORT, t.victim, -1, true, at, 0.041f);
        // ---- the others: agree or not, go to it, and say when it is done
        for (Team::Hand_& h : t.hands) {
            Actor* a = find(h.id);
            if (!a || h.state >= 3) continue;
            const float since = t.t - h.t;
            if (a->e.dead || a->held || a->e.mind.out() || a->e.mind.ordeal.rules()) { h.state = 4; continue; }
            Mind& m = a->e.mind;
            if (h.state == 0) {
                if (since < 0.7f) continue;
                const Relation *r = m.knows(t.boss), *q = m.knows(t.victim);
                const float yes = 0.60f + 0.18f * std::min(t.need, 1.6f) + 0.35f * m.trait[DUTIFUL] + 0.3f * m.trait[EMPATHY] + 0.4f * a->drill + 0.35f * (r ? r->respect + 0.5f * r->like : 0.f) + 0.4f * (q ? q->like + q->bond : 0.f) - 0.35f * m.trait[SELFISH] - 0.3f * m.trait[STUBBORN] - (h.task == Team::Shield || h.task == Team::Distract ? 0.5f * m.trait[COWARD] : 0.f) + (a->gang >= 0 && a->gang == boss->gang ? 0.2f : 0.f);
                if (why.range(0, 1) > yes) { h.state = 4, act(*a, fitting(*a, {Act::Shrug, Act::PalmsOut, Act::Rigid}), eyesOf(*boss), 1.1f, 1.4f), refusals_++; m.add(SHAME, 0.05f); continue; }
                act(*a, fitting(*a, {Act::ThumbUp, Act::Salute, Act::FistPump}), eyesOf(*boss), 1.2f, 0.8f), saying(*a, Move::Ack, h.task, 0.5f, fx, t.boss);
                h.state = 1, h.t = t.t;
                continue;
            }
            if (h.state == 1) {
                if (since < 0.8f * (1.2f - 0.6f * a->drill)) continue;
                h.state = 2, h.t = t.t, a->will.drop(), a->think = 0;
                Offer o;
                switch (h.task) {
                    case Team::Press: queue(*a, D_NURSE, t.victim, -1, true, at, 0.041f); break;
                    case Team::Cloth: {
                        const Loose* best = nullptr;
                        float dn = 1e9f;
                        for (const Loose& l : loose) if (l.keeper < 0 && !l.held && l.body >= 0) if (const float d = way(foot(*a), phys.bodies[size_t(l.body)].p); d < dn && d < 1.2f) dn = d, best = &l;
                        if (best) fetchRag(*a, best->id, t.victim); else if (!a->e.naked() || a->rag >= 0) queue(*a, D_DRESS, t.victim, -1, true, at, 0.038f); else h.state = 4;
                        break;
                    }
                    case Team::Carry: queue(*a, v->tied() ? D_FREE : D_DRAG, t.victim, -1, true, at, 0.045f); break;
                    case Team::Watch: { const vec3 d = normalize(foot(*a) - at + vec3{1e-3f, 0, 0}); queue(*a, D_WANDER, -1, -1, true, at + d * 0.10f, 0.025f); break; }
                    case Team::Call: { Actor* far = nullptr; float dn = 0.25f; for (auto& k : actors) if (k.get() != a && spare(*k)) if (const float d = way(foot(*k), at); d > dn && d < 2) dn = d, far = k.get(); if (far) queue(*a, D_WANDER, far->e.id, -1, true, foot(*far), 0.08f); break; }
                    case Team::Shield: queue(*a, D_SHIELD, t.victim, -1, true, at, 0.03f); break;
                    case Team::Distract: queue(*a, D_WANDER, -1, -1, true, onFloor(hand_.there ? hand_.p : eye, foot(*a)), 0.05f); break;
                    case Team::Back: break;
                    case Team::Hand: queue(*a, D_COMFORT, t.victim, -1, true, at, 0.040f); break;
                    default: { const Crumbs* k = nullptr; for (const Crumbs& c : crumbs) if (c.ml > 0.05f && way(foot(*a), c.p) < 1 && (!k || flat(c.p - foot(*a)) < flat(k->p - foot(*a)))) k = &c; if (k) queue(*a, D_WANDER, -1, -1, true, k->p, 0.03f); else if (worth(a->purse, 3) <= 0.05f) h.state = 4; break; }
                }
                continue;
            }
            // at it
            const bool here = flat(foot(*a) - at) < 0.075f;
            switch (h.task) {
                case Team::Watch:
                    if (a->will.busy) break;
                    a->think = 1;
                    if (a->order.left <= 0) { const vec3 out = normalize(foot(*a) - at + vec3{1e-3f, 0, 0}); a->regard = shoulder(*a) + out * 0.4f + vec3{why.range(-0.2f, 0.2f), 0.03f, why.range(-0.2f, 0.2f)}, a->regardT = 1.8f, act(*a, why.due(0.6f) ? Act::Telescope : Act::ArmOverBrow, a->regard, 1.1f, 1.8f); }
                    if (threat_ && hand_.there && length(hand_.p - shoulder(*v)) < 0.45f && a->speaking <= 0) talk(*a, Topic::WarnHand, 0.8f, fx), act(*a, Act::Point, hand_.p, 1.4f, 1.4f), h.state = 3;       // that was the point of it
                    if (since > 25) h.state = 3;
                    break;
                case Team::Call:
                    if (a->will.busy && since < 9) break;
                    cry(*a, Voice::Plead, 0.6f, fx), act(*a, Act::Wave, at, 1.4f, 1.6f);
                    for (auto& k : actors) if (k.get() != a && k.get() != v && spare(*k) && way(foot(*k), foot(*a)) < 0.5f && k->e.mind.trait[EMPATHY] + k->e.mind.trait[CURIOUS] > 0.7f) queue(*k, D_WANDER, -1, -1, true, at + normalize(foot(*k) - at + vec3{1e-3f, 0, 0}) * 0.08f, 0.03f), k->regard = eyesOf(*a), k->regardT = 1, called_++;
                    h.state = 3;
                    break;
                case Team::Distract:                               // hops about right before the hand
                    a->think = 1;
                    if (a->order.left <= 0) { act(*a, fitting(*a, {Act::WaveBoth, Act::Akanbe, Act::ArmsWide, Act::Dance}), hand_.there ? hand_.p : eye, 1.4f, 1.4f); if (!a->air) { phys::Body& b = phys.bodies[size_t(a->body)]; b.wake(), b.v += vec3{0, 0.35f, 0}; } a->regard = hand_.there ? hand_.p : eye, a->regardT = 1.5f; if (why.due(0.4f)) saying(*a, Move::Ack, O_::Distract, 0.7f, fx); }
                    if (since > 8 || !hand_.there) h.state = 3;
                    break;
                case Team::Back:
                    for (auto& k : actors) if (k.get() != a && k.get() != v && k->e.id != t.boss && spare(*k) && !k->will.busy && flat(foot(*k) - at) < 0.08f && std::none_of(t.hands.begin(), t.hands.end(), [&](const Team::Hand_& x) { return x.id == k->e.id; })) queue(*k, D_WANDER, -1, -1, true, at + normalize(foot(*k) - at + vec3{1e-3f, 0, 0}) * 0.13f, 0.03f), k->regard = shoulder(*v), k->regardT = 2;
                    act(*a, Act::PalmsOut, shoulder(*a) + (shoulder(*a) - shoulder(*v)), 1.3f, 1.6f), h.state = 3;
                    break;
                case Team::Food: {
                    if (a->will.busy && since < 12) break;
                    if (worth(a->purse, 3) <= 0.05f) for (Crumbs& c : crumbs) if (c.ml > 0.05f && flat(c.p - foot(*a)) < 0.05f) { const float got = std::min(c.ml, 0.3f); c.ml -= got, (c.black ? a->purse.y : a->purse.x) += got, act(*a, Act::Clutch, c.p, 1.2f, 0.8f); break; }
                    if (!here) { if (worth(a->purse, 3) > 0.02f && !a->will.busy) queue(*a, D_WANDER, -1, -1, true, at, 0.045f); else if (since > 14) h.state = 4; break; }
                    if (decent(*a, v->e.id, true) && pay(*a, *v, 0.3f) > 0) feel(*v, S_HELPED, 0.7f, h.id, shoulder(*a)), v->e.mind.need[N_FOOD] *= 0.5f, act(*v, Act::Eat, shoulder(*v), 1, 2), fx.play(Snd::Munch, shoulder(*v), 0.2f, 1);
                    h.state = 3;
                    break;
                }
                default:
                    if (a->fetch.id >= 0 || (!a->will.busy && since < 0.6f)) break;           // still on its way with the cloth
                    if (!a->will.busy) h.state = here || h.task == Team::Shield ? 3 : 4;
                    else if (since > 16) h.state = 3;
            }
            if (h.state == 3) tasksDone_[h.task]++;
        }
        i++;
    }
}

vec3 Stage::onFloor(vec3 p, vec3 from) const {
    p.y = from.y;
    if (site == HOME && storeyOf(from) >= 0) { const TankPlan& tp = planAt(from); p.x = clampf(p.x, tp.x0 - tp.w / 2 + 0.028f, tp.x0 + tp.w / 2 - 0.028f), p.z = clampf(p.z, -tp.d / 2 + 0.024f, tp.d / 2 - 0.022f); }
    else if (site == HOME) { if (onTable(from)) p.x = clampf(p.x, -0.42f, 0.42f), p.z = clampf(p.z, -0.18f, 0.36f); }
    else if (penned(from)) p = inPen(p);
    else p = vmin(vmax(p, lo + vec3{0.03f, 0, 0.03f}), hi - vec3{0.03f, 0, 0.03f}), p.y = from.y;
    return p;
}
// It is called to something that can wait for a sentence: at its next turn it says that it has to go, and then it goes. False if it is not
// talking to anybody. What else it had begun is put down at once.
bool Stage::excused(Actor& a) {
    Convo* c = a.talking >= 0 ? convoOf(a.e.id) : nullptr;
    if (!c || c->over) return false;
    c->called |= 1 << c->side(a.e.id);
    if (const Deed d = a.will.now.deed; a.will.busy && d != D_CHAT && d != D_GREET && d != D_RUMOUR && d != D_ASK) a.will.interrupt();
    return true;
}
void Stage::aside(Actor& a) { if (a.talking >= 0) if (Convo* c = convoOf(a.e.id)) shelve(*c), part(*c, 0); }      // it is taken up again where it was
