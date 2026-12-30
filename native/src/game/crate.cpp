// What a carton full of them does together: somebody starts something, and the others fall in, each in his own way and when it is his turn.
#include "game/stage.h"

using namespace mind;
namespace B_ = says::Box;

namespace {
enum Who : uint8_t { Lead, Second, Third, Rest, Turn, All };       // Turn: one after the other, along the row
struct Beat {
    float at;                      // seconds after the last one
    Who who;
    Act act[3];
    float urge, sec;
    vec3 lean;                     // z: forward .. as Order::lean
    int8_t move = -1, arg = 0;     // 0: Move::Box, 1: Move::BoxBack
    float hop = 0;
    Mien wear = Mien::Calm;
    Snd snd = Snd::Count;
};
struct Play { Ringing kind; int least; bool loops; std::vector<Beat> beats; };
constexpr float F = 0.16f;

// Each is a little scene. The gestures given are what one of them may do there; who he is decides which.
const std::vector<Play>& plays() {
    static const std::vector<Play> P = {
        {Ringing::Huddle, 3, false, {
            {0.0f, Lead, {Act::Beckon, Act::ArmsWide, Act::Beckon}, 1.2f, 1.4f, {F, 0, 0}, 0, B_::Excited, 0, Mien::Beam},
            {1.5f, All, {Act::HoldHand, Act::Hug, Act::HoldHand}, 1.1f, 2.6f, {0.26f, 0, 0}, -1, 0, 0, Mien::Hopeful, Snd::Cloth},
            {1.2f, Lead, {Act::FistPump, Act::FistPump, Act::ChestThump}, 1.3f, 0.9f, {0.2f, 0, 0}, 0, B_::Song, 0.12f, Mien::Roar},
            {1.1f, Rest, {Act::FistPump, Act::Cheer, Act::ShakeFist}, 1.3f, 1.0f, {0, 0, 0}, 1, B_::Song, 0.26f, Mien::Roar, Snd::Card},
            {1.0f, Lead, {Act::FistPump, Act::Cheer, Act::FistPump}, 1.4f, 0.8f, {0.1f, 0, 0}, -1, 0, 0.18f, Mien::Beam},
            {0.5f, All, {Act::Cheer, Act::FistPump, Act::ArmsToHeaven}, 1.4f, 1.6f, {-0.1f, 0, 0}, -1, 0, 0.36f, Mien::Beam, Snd::HandClap}}},
        {Ringing::Roll, 3, false, {
            {0.0f, Lead, {Act::CountFingers, Act::Point, Act::HandsHips}, 1.1f, 1.8f, {0.1f, 0, 0}, 0, B_::Count, 0, Mien::Thinking},
            {1.6f, Turn, {Act::Salute, Act::Wave, Act::ThumbUp}, 1.2f, 1.0f, {F, 0, 0}, 1, B_::Count, 0.08f, Mien::Smile},
            {1.0f, Lead, {Act::ThumbUp, Act::Clap, Act::HandOnChest}, 1.1f, 1.6f, {0, 0, 0}, -1, 0, 0, Mien::Relieved}}},
        {Ringing::Song, 2, true, {
            {0.0f, Lead, {Act::Sway, Act::Clap, Act::ArmsWide}, 1.2f, 2.2f, {0, 0.14f, 0}, 0, B_::Song, 0, Mien::Beam, Snd::HandClap},
            {1.3f, Rest, {Act::Clap, Act::Sway, Act::Sway}, 1.1f, 2.2f, {0, -0.14f, 0}, 1, B_::Song, 0, Mien::Smile, Snd::HandClap},
            {1.1f, All, {Act::Sway, Act::Clap, Act::Dance}, 1.1f, 1.4f, {0, 0.16f, 0}, -1, 0, 0.08f, Mien::Laugh, Snd::HandClap},
            {0.9f, All, {Act::Sway, Act::Clap, Act::Dance}, 1.1f, 1.4f, {0, -0.16f, 0}, -1, 0, 0.08f, Mien::Laugh, Snd::HandClap}}},
        {Ringing::Wave, 4, true, {
            {0.0f, Lead, {Act::Beckon, Act::ArmsToHeaven, Act::FistPump}, 1.2f, 1.0f, {0, 0, 0}, 0, B_::Excited, 0, Mien::Beam},
            {0.9f, Turn, {Act::ArmsToHeaven, Act::Cheer, Act::ArmsToHeaven}, 1.4f, 0.7f, {-0.08f, 0, 0}, -1, 0, 0.22f, Mien::Laugh, Snd::Cloth},
            {0.5f, All, {Act::Clap, Act::Cheer, Act::HoldSides}, 1.1f, 1.4f, {0, 0, 0}, -1, 0, 0, Mien::Laugh, Snd::HandClap}}},
        {Ringing::Story, 2, false, {
            {0.0f, Second, {Act::Beckon, Act::YawnCover, Act::ChinRub}, 1.0f, 1.8f, {0.1f, 0, 0}, 0, B_::Story, 0, Mien::Curious},
            {1.9f, Lead, {Act::TalkHands, Act::ChinRub, Act::ArmsWide}, 1.0f, 2.6f, {0.1f, 0, 0}, 1, B_::Story, 0, Mien::Thinking},
            {0.6f, Rest, {Act::Listen, Act::HandsLap, Act::Listen}, 0.9f, 5.0f, {F, 0, 0}, -1, 0, 0, Mien::Curious},
            {2.4f, Lead, {Act::TalkHands, Act::ArmsWide, Act::Point}, 1.2f, 2.4f, {0.12f, 0, 0}, 9, 0, 0, Mien::Curious},           // 9: what has really happened to it
            {2.6f, Rest, {Act::CoverMouth, Act::HeadInHands, Act::HandOnChest}, 1.1f, 1.4f, {-0.08f, 0, 0}, 8, 0, 0, Mien::Shocked},
            {1.4f, Lead, {Act::Shrug, Act::HandOnChest, Act::HandsHips}, 1.1f, 1.8f, {0, 0, 0}, -1, 0, 0, Mien::Smile},
            {0.9f, Rest, {Act::Clap, Act::Pat, Act::SlowClap}, 1.0f, 1.4f, {0.08f, 0, 0}, -1, 0, 0, Mien::Tender, Snd::HandClap}}},
        {Ringing::PassOn, 3, false, {
            {0.0f, Lead, {Act::CoverMouth, Act::Beckon, Act::CoverMouth}, 1.1f, 1.6f, {0.05f, 0.24f, 0}, 0, B_::Hush, 0, Mien::Scheming},
            {1.5f, Turn, {Act::Listen, Act::CoverMouth, Act::Listen}, 1.1f, 1.5f, {0.05f, 0.24f, 0}, 7, 0, 0, Mien::Curious},            // 7: hands on what it has just heard
            {1.2f, All, {Act::HoldSides, Act::CoverMouth, Act::PointLaugh}, 1.2f, 1.8f, {0.1f, 0, 0}, -1, 0, 0.08f, Mien::Laugh}}},
        {Ringing::Hands, 2, false, {
            {0.0f, Lead, {Act::HoldHand, Act::HugSelf, Act::HoldHand}, 1.0f, 2.0f, {0, 0.1f, 0}, 0, B_::Dark, 0, Mien::Uneasy},
            {1.4f, Second, {Act::HoldHand, Act::Pat, Act::HoldHand}, 1.1f, 3.4f, {0, -0.12f, 0}, 1, B_::Dark, 0, Mien::Tender},
            {1.2f, Third, {Act::Reach, Act::HoldHand, Act::HoldHand}, 1.0f, 2.4f, {0, 0.12f, 0}, 0, B_::Hands, 0, Mien::Hopeful},
            {1.2f, Turn, {Act::HoldHand, Act::HoldHand, Act::HoldHand}, 1.0f, 3.6f, {0.05f, 0.08f, 0}, 1, B_::Hands, 0, Mien::Relieved, Snd::Pat},
            {1.2f, All, {Act::HoldHand, Act::HoldHand, Act::Clasp}, 1.0f, 3.0f, {-0.05f, 0, 0}, -1, 0, 0, Mien::Relieved}}},
        {Ringing::Comfort, 2, false, {
            {0.0f, Second, {Act::HeadInHands, Act::HugSelf, Act::WringHands}, 1.1f, 2.6f, {0.18f, 0, 0}, 0, B_::Worry, 0, Mien::Uneasy},
            {1.6f, Lead, {Act::Pat, Act::StrokeHead, Act::Pat}, 1.1f, 2.4f, {0, 0.16f, 0}, 1, B_::Worry, 0, Mien::Tender, Snd::Pat},
            {1.0f, Rest, {Act::Listen, Act::Pat, Act::HandOnChest}, 0.9f, 2.0f, {0.1f, 0, 0}, -1, 0, 0, Mien::Tender},
            {1.5f, Second, {Act::WipeTears, Act::HandOnChest, Act::Hug}, 1.0f, 2.2f, {0.05f, 0, 0}, 0, B_::Thanks, 0, Mien::Relieved},
            {1.4f, Lead, {Act::HandsBehind, Act::Shrug, Act::Hug}, 1.0f, 1.6f, {0, 0, 0}, 1, B_::Thanks, 0, Mien::Bashful}}},
        {Ringing::Guess, 2, true, {                                                       // stone, scissors, paper
            {0.0f, Lead, {Act::CrackFists, Act::ShakeFist, Act::Fists}, 1.1f, 0.9f, {0.05f, 0.12f, 0}, -1, 0, 0, Mien::Smug},
            {0.5f, Second, {Act::Fists, Act::ShakeFist, Act::CrackFists}, 1.1f, 0.9f, {0.05f, -0.12f, 0}, -1, 0, 0, Mien::Smug},
            {0.8f, Lead, {Act::HighFive, Act::Punch, Act::PalmsOut}, 1.3f, 0.8f, {0.1f, 0.16f, 0}, -1, 0, 0.08f, Mien::Roar, Snd::Whoosh},
            {0.0f, Second, {Act::Punch, Act::PalmsOut, Act::HighFive}, 1.3f, 0.8f, {0.1f, -0.16f, 0}, -1, 0, 0.08f, Mien::Roar},
            {0.9f, Lead, {Act::Cheer, Act::FistPump, Act::HeadInHands}, 1.3f, 1.4f, {0, 0, 0}, 6, 0, 0.2f, Mien::Beam},                   // 6: one of the two has won
            {0.1f, Rest, {Act::Clap, Act::PointLaugh, Act::Cheer}, 1.1f, 1.3f, {0.05f, 0, 0}, -1, 0, 0, Mien::Laugh, Snd::HandClap}}},
        {Ringing::Meet, 2, false, {
            {0.0f, Lead, {Act::Wave, Act::HandOnChest, Act::Salute}, 1.1f, 1.6f, {0.1f, 0.1f, 0}, 0, B_::Friend, 0, Mien::Smile},
            {1.5f, Second, {Act::Wave, Act::HighFive, Act::Shrug}, 1.1f, 1.6f, {0.1f, -0.1f, 0}, 1, B_::Friend, 0, Mien::Smile},
            {1.2f, Lead, {Act::HandOnChest, Act::HandOnChest, Act::ThumbUp}, 1.0f, 1.4f, {0.08f, 0.1f, 0}, 5, 0, 0, Mien::Beam},          // 5: says its name; the others know it from now on
            {1.1f, Turn, {Act::HandOnChest, Act::Salute, Act::Wave}, 1.0f, 1.2f, {F, 0, 0}, 5, 0, 0, Mien::Smile},
            {0.8f, All, {Act::HighFive, Act::Clap, Act::ThumbUp}, 1.1f, 1.2f, {0, 0, 0}, -1, 0, 0, Mien::Beam, Snd::HandClap}}},
        {Ringing::Squabble, 3, false, {
            {0.0f, Lead, {Act::ElbowOut, Act::Push, Act::ElbowOut}, 1.3f, 1.0f, {0, 0.22f, 0}, 0, B_::Tight, 0, Mien::Annoyed, Snd::Cloth},
            {1.0f, Second, {Act::Push, Act::ElbowOut, Act::PalmsOut}, 1.3f, 1.0f, {0, -0.22f, 0}, 1, B_::Tight, 0, Mien::Annoyed, Snd::Cloth},
            {1.2f, Lead, {Act::ShakeFist, Act::Push, Act::Fists}, 1.4f, 1.2f, {0.08f, 0.24f, 0}, 0, B_::Quarrel, 0.1f, Mien::Furious, Snd::Card},
            {1.2f, Second, {Act::Akanbe, Act::ShakeFist, Act::Push}, 1.4f, 1.2f, {0.08f, -0.24f, 0}, 1, B_::Quarrel, 0.1f, Mien::Furious, Snd::Card},
            {0.7f, Rest, {Act::Facepalm, Act::CoverEars, Act::PointLaugh}, 1.0f, 1.8f, {-0.05f, 0, 0}, -1, 0, 0, Mien::Uneasy},
            {0.8f, Third, {Act::PalmsOut, Act::ArmsWide, Act::PushAway}, 1.3f, 1.8f, {0.1f, 0, 0}, 0, B_::Hush, 0, Mien::Indignant},
            {1.5f, Second, {Act::Shrug, Act::RubArm, Act::Crossed}, 0.9f, 1.8f, {-0.08f, 0, 0}, 1, B_::Hush, 0, Mien::Bashful},
            {0.5f, Lead, {Act::Crossed, Act::Shrug, Act::HandsBehind}, 0.9f, 2.0f, {-0.08f, -0.05f, 0}, -1, 0, 0, Mien::Grudge}}},
        {Ringing::Farewell, 2, false, {
            {0.0f, Lead, {Act::Wave, Act::ArmsWide, Act::Wave}, 1.2f, 2.0f, {0.18f, 0, 0}, 0, B_::Farewell, 0.1f, Mien::Forlorn},
            {0.9f, Rest, {Act::Wave, Act::Salute, Act::WipeTears}, 1.2f, 2.4f, {F, 0, 0}, -1, 0, 0.06f, Mien::Forlorn},
            {1.6f, Second, {Act::ArmsWide, Act::Wave, Act::ReachNothing}, 1.2f, 2.0f, {0.2f, 0, 0}, 0, B_::Farewell, 0, Mien::Sad}}},
        {Ringing::Wishes, 2, false, {
            {0.0f, Lead, {Act::Clasp, Act::ChinRub, Act::HandsBehind}, 1.0f, 2.2f, {-0.12f, 0, 0}, 0, B_::Dream, 0, Mien::Hopeful},
            {1.8f, Second, {Act::ArmsWide, Act::Clasp, Act::TalkHands}, 1.0f, 2.2f, {-0.1f, 0, 0}, 1, B_::Dream, 0, Mien::Hopeful},
            {1.7f, Third, {Act::TalkHands, Act::Flex, Act::Clasp}, 1.0f, 2.2f, {-0.05f, 0, 0}, 1, B_::Dream, 0, Mien::Beam},
            {1.4f, All, {Act::Clasp, Act::HandsLap, Act::HandOnChest}, 0.9f, 2.0f, {-0.12f, 0, 0}, -1, 0, 0, Mien::Hopeful}}},
        {Ringing::Hush, 2, false, {
            {0.0f, Lead, {Act::CoverMouth, Act::PalmsOut, Act::Shield}, 1.2f, 1.8f, {-0.2f, 0, 0}, 0, B_::Hush, 0, Mien::HeldBreath},
            {0.4f, Rest, {Act::CoverMouth, Act::HugSelf, Act::Rigid}, 1.2f, 2.6f, {-0.2f, 0, 0}, -1, 0, 0, Mien::HeldBreath},
            {2.4f, Second, {Act::PeekFingers, Act::Peer, Act::Peer}, 1.0f, 1.6f, {F, 0, 0}, 1, B_::Hush, 0, Mien::Wary},
            {1.2f, All, {Act::WipeBrow, Act::Shrug, Act::HandOnChest}, 1.0f, 1.6f, {0, 0, 0}, -1, 0, 0, Mien::Relieved}}},
        {Ringing::Shake, 1, false, {
            {0.0f, All, {Act::Brace, Act::Cling, Act::Prop}, 1.4f, 1.6f, {0, 0, 0}, -1, 0, 0, Mien::Shocked, Snd::Cloth},
            {0.1f, Lead, {Act::Brace, Act::Flail, Act::Cling}, 1.4f, 1.2f, {0, 0, 0}, 0, B_::Shake, 0, Mien::Panic},
            {1.4f, Second, {Act::ArmsWide, Act::Pat, Act::Point}, 1.1f, 1.6f, {0.1f, 0, 0}, 1, B_::Shake, 0, Mien::Wary},
            {1.0f, Turn, {Act::ThumbUp, Act::RubSpot, Act::WipeBrow}, 1.0f, 1.2f, {0, 0, 0}, -1, 0, 0, Mien::Relieved}}},
        {Ringing::Nap, 2, false, {
            {0.0f, Lead, {Act::YawnCover, Act::Stretch, Act::YawnCover}, 1.0f, 2.0f, {-0.08f, 0, 0}, 0, B_::Lean, 0, Mien::Sleepy},
            {1.6f, Second, {Act::Pat, Act::HandsLap, Act::Shrug}, 0.9f, 2.4f, {0, -0.14f, 0}, 1, B_::Lean, 0, Mien::Tender},
            {1.4f, Turn, {Act::YawnCover, Act::Stretch, Act::HandsLap}, 0.9f, 2.2f, {0, 0.1f, 0}, -1, 0, 0, Mien::Sleepy},         // yawning is catching
            {1.4f, All, {Act::HandsLap, Act::HandsLap, Act::SlowDrop}, 0.7f, 4.5f, {0.08f, 0.2f, 0}, -1, 0, 0, Mien::Asleep}}},
        {Ringing::Swap, 2, false, {
            {0.0f, Lead, {Act::Point, Act::Clasp, Act::Beckon}, 1.0f, 1.8f, {0.05f, 0.12f, 0}, 0, B_::Swap, 0, Mien::Begging},
            {1.6f, Second, {Act::PushAway, Act::Shrug, Act::ThumbUp}, 1.0f, 1.6f, {0, -0.1f, 0}, 1, B_::Swap, 0, Mien::Thinking},
            {1.2f, Lead, {Act::Haul, Act::Push, Act::Haul}, 1.3f, 1.4f, {0, 0.26f, 0}, -1, 0, 0.14f, Mien::Teeth, Snd::Cloth},
            {0.1f, Second, {Act::Haul, Act::Brace, Act::Haul}, 1.3f, 1.4f, {0, -0.26f, 0}, -1, 0, 0.14f, Mien::Teeth, Snd::Card},
            {1.3f, All, {Act::Dust, Act::WipeBrow, Act::ThumbUp}, 1.0f, 1.4f, {0, 0, 0}, -1, 0, 0, Mien::Relieved}}},
        {Ringing::Where, 2, false, {
            {0.0f, Lead, {Act::Peer, Act::ArmOverBrow, Act::ChinRub}, 1.0f, 2.0f, {0.2f, 0, 0}, 0, B_::WhereTo, 0.08f, Mien::Curious},
            {1.6f, Second, {Act::Point, Act::Shrug, Act::TalkHands}, 1.0f, 2.0f, {0.12f, 0, 0}, 1, B_::WhereTo, 0, Mien::Thinking},
            {1.4f, Third, {Act::FingerWag, Act::Shrug, Act::TapHead}, 1.1f, 1.8f, {0.08f, 0, 0}, 1, B_::WhereTo, 0, Mien::Scornful},
            {1.0f, Rest, {Act::Peer, Act::ArmOverBrow, Act::Shrug}, 1.0f, 2.0f, {0.22f, 0, 0}, -1, 0, 0.1f, Mien::Curious}}},
    };
    return P;
}
}  // namespace

// One of them has an idea. What it is depends on how they are all feeling, and on who he is.
void Stage::ringStart(Fx& fx) {
    std::vector<Actor*> in;
    float joy = 0, fear = 0, sad = 0, tired = 0, cross = 0, bored = 0, strange = 0;
    for (auto& k : actors) if (k->place == mind::AT_BOX && !k->e.dead && !k->e.mind.out() && !k->e.mind.ordeal.rules() && !k->held && !k->air) in.push_back(k.get());
    ring_.wait = why.range(2.0f, 5.0f);
    if (in.size() < 2) return;
    const float n = float(in.size());
    for (Actor* k : in) {
        const Mind& m = k->e.mind;
        joy += std::max(m.emo[JOY], m.emo[HOPE]) / n, fear += std::max(m.show(FEAR), m.show(PANIC)) / n, sad += std::max(m.emo[SADNESS], m.emo[GRIEF]) / n, tired += m.phys[FATIGUE] / n, cross += m.emo[ANGER] / n, bored += m.emo[BOREDOM] / n;
        for (Actor* o : in) if (o != k) strange += (m.knows(o->e.id) && m.named(o->e.id) ? 0.f : 1.f) / (n * (n - 1));
    }
    bool left = false;
    for (auto& k : actors) left |= k->place != mind::AT_BOX && !k->hidden && !k->e.dead;
    // who speaks up: the loud and the bossy, and whom the others look to
    Actor* lead = nullptr;
    float top = -1;
    for (Actor* k : in) {
        const Mind& m = k->e.mind;
        float x = 0.5f * m.trait[DOMINANT] + 0.5f * m.trait[SOCIAL] + 0.3f * m.trait[LOUD] + 0.3f * m.trait[TALKATIVE] + 0.9f * why.range(0, 1) - (k->e.id == ring_.lastLead ? 0.5f : 0.f) - (m.contrary ? 0.6f : 0.f);
        for (Actor* o : in) if (const Relation* r = o == k ? nullptr : o->e.mind.knows(k->e.id)) x += 0.08f * (r->like + r->respect);
        if (x > top) top = x, lead = k;
    }
    const Mind& l = lead->e.mind;
    auto T = [&](Trait t) { return l.trait[t]; };
    std::array<float, size_t(Ringing::Count)> v{};
    auto w = [&](Ringing k) -> float& { return v[size_t(k)]; };
    const float shut = boxLid;
    w(Ringing::Huddle) = 0.8f * joy + 0.4f * T(VIGOUR) + 0.3f * T(BRAVADO) - fear;
    w(Ringing::Roll) = 0.3f * T(DOMINANT) + 0.4f * T(DUTIFUL) + 0.2f * T(OBSESSIVE) + 0.05f * n - 0.1f;
    w(Ringing::Song) = 0.6f * joy + 0.4f * T(HUMOUR) + 0.3f * bored - 0.6f * fear;
    w(Ringing::Wave) = n >= 4 ? 0.6f * joy + 0.4f * T(SOCIAL) + 0.2f * bored - 0.7f * fear : -1;
    w(Ringing::Story) = 0.45f * T(TALKATIVE) + 0.4f * bored + 0.2f + 0.2f * shut - 0.3f * fear;
    w(Ringing::PassOn) = 0.4f * T(DECEIT) + 0.35f * T(TALKATIVE) + 0.25f * T(HUMOUR);
    w(Ringing::Hands) = 0.9f * fear + 0.7f * shut + 0.2f * T(EMPATHY) - 0.1f;
    w(Ringing::Comfort) = 0.9f * sad + 0.6f * fear + 0.5f * T(EMPATHY) - 0.2f;
    w(Ringing::Guess) = 0.5f * bored + 0.35f * T(HUMOUR) + 0.25f * T(IMPULSE) - 0.6f * fear;
    w(Ringing::Meet) = 1.1f * strange + 0.35f * T(SOCIAL) - 0.3f;
    w(Ringing::Squabble) = 0.9f * cross + 0.45f * T(TOUCHY) + 0.06f * n - 0.4f;
    w(Ringing::Farewell) = left ? 0.4f + 0.4f * sad + 0.5f * shut : -1;
    w(Ringing::Wishes) = 0.45f * T(OPTIMIST) + 0.3f * joy + 0.15f;
    w(Ringing::Hush) = threat_ && hand_.there && length(hand_.p - boxAt) < 0.22f ? 2.2f : -1;
    w(Ringing::Shake) = -1;
    w(Ringing::Nap) = 0.9f * tired + 0.3f * T(LAZY) + 0.2f * shut - 0.35f - 0.5f * fear;
    w(Ringing::Swap) = 0.25f * T(CLAUSTRO) + 0.2f * T(SELFISH) + 0.25f * why.range(0, 1);
    w(Ringing::Where) = 0.45f * T(CURIOUS) + 0.25f * fear + 0.1f;
    int best = -1;
    float high = 0.12f;
    for (const Play& p : plays()) if (const size_t i = size_t(p.kind); int(in.size()) >= p.least && v[i] > -0.9f) {
        const float x = v[i] + 0.55f * why.range(0, 1) - (ring_.lately[0] == int(i) ? 1.0f : ring_.lately[1] == int(i) ? 0.6f : ring_.lately[2] == int(i) ? 0.3f : 0.f) + (rings_[i] ? 0.f : 0.25f) - 0.16f * float(std::min(rings_[i], 6));          // they tire of what they have done often
        if (x > high) high = x, best = int(i);
    }
    if (best >= 0) ringOpen(Ringing(best), *lead, fx);
}
void Stage::ringOpen(Ringing kind, Actor& lead, Fx& fx) {
    ring_.kind = int(kind), ring_.beat = 0, ring_.t = 0, ring_.round = 0, ring_.lead = lead.e.id, ring_.lastLead = lead.e.id;
    ring_.lately = {int(kind), ring_.lately[0], ring_.lately[1]};
    ring_.ids.clear(), ring_.due.clear(), ring_.news = -1;
    rings_[size_t(kind)]++;
    std::vector<std::pair<float, Actor*>> row;
    for (auto& k : actors) {
        if (k.get() == &lead || k->place != mind::AT_BOX || k->e.dead || k->e.mind.out() || k->held || k->air) continue;
        const Mind& m = k->e.mind;
        const Relation* r = m.knows(lead.e.id);
        // not everybody wants to join in
        const float will = 0.55f + 0.4f * m.trait[SOCIAL] + 0.4f * (r ? r->like + 0.5f * r->respect : 0.f) - 0.5f * m.trait[TOUCHY] * m.emo[ANGER] - (m.contrary ? 0.8f : 0.f) - 0.3f * m.emo[GRIEF] + 0.3f * (k->e.mind.why.range(0, 1) - 0.5f);
        if (kind == Ringing::Shake || kind == Ringing::Hush || will > 0.42f) row.push_back({dot(foot(*k) - foot(lead), lead.g.r0), k.get()});
        else if (k->idle < 1 && k->e.hands()) {                    // turns its back on it, and shows it
            act(*k, k->e.mind.why.due(0.4f) ? Act::Crossed : k->e.mind.why.due(0.5f) ? Act::CoverEars : Act::ShooAway, eyesOf(lead), 1, 2.2f), k->order.lean = {-0.12f, 0, 0}, k->wear = m.contrary ? Mien::Scornful : Mien::Bored, k->wearT = 2.4f, k->idle = 2.6f;
        }
    }
    std::sort(row.begin(), row.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (auto& [x, k] : row) ring_.ids.push_back(k->e.id);
    // the partner is the one next to him, or the one in need
    if (kind == Ringing::Comfort || kind == Ringing::Hands) {
        float worst = -1;
        size_t at = 0;
        for (size_t i = 0; i < ring_.ids.size(); i++) if (const Actor* k = find(ring_.ids[i])) if (const float x = std::max({k->e.mind.emo[SADNESS], k->e.mind.emo[FEAR], k->e.mind.phys[TEARS]}); x > worst) worst = x, at = i;
        if (!ring_.ids.empty()) std::rotate(ring_.ids.begin(), ring_.ids.begin() + long(at), ring_.ids.end());
    } else if (!row.empty()) {
        size_t at = 0;
        for (size_t i = 0; i < row.size(); i++) if (std::fabs(row[i].first) < std::fabs(row[at].first)) at = i;
        std::swap(ring_.ids[0], ring_.ids[at]);
    }
    (void)fx;
}
// Runs whatever has been begun; call once per tick.
void Stage::ringing(float dt, Fx& fx) {
    if (boxR <= 0 && boxLid <= 0) { ring_.kind = -1; return; }
    // a jolt: somebody lands on them, or the flaps come down
    {
        int in = 0;
        for (auto& k : actors) in += k->place == mind::AT_BOX && !k->e.dead;
        const bool more = in > ring_.count, lid = boxLid > 0.3f && ring_.lid <= 0.3f;
        ring_.count = in, ring_.lid = boxLid;
        if (in >= 2 && ((more && why.due(0.35f)) || lid)) {
            Actor* l = nullptr;
            for (auto& k : actors) if (k->place == mind::AT_BOX && !k->e.dead && !k->e.mind.out() && !k->held && !k->air && (!l || k->e.mind.why.due(0.3f))) l = k.get();
            if (l) ringOpen(more ? (why.due(0.5f) ? Ringing::Shake : Ringing::Meet) : why.due(0.5f) ? Ringing::Hands : Ringing::Farewell, *l, fx);
        }
    }
    for (size_t i = 0; i < ring_.due.size();) {
        auto& d = ring_.due[i];
        if ((d.wait -= dt) > 0) { i++; continue; }
        if (Actor* a = find(d.id); a && a->place == mind::AT_BOX && !a->e.dead && !a->e.mind.out()) ringPlay(*a, d.beat, d.index, fx);
        ring_.due[i] = ring_.due.back(), ring_.due.pop_back();
    }
    if (ring_.kind < 0) {
        if ((ring_.wait -= dt) <= 0) ringStart(fx);
        return;
    }
    const Play* p = nullptr;
    for (const Play& q : plays()) if (int(q.kind) == ring_.kind) p = &q;
    const Actor* lead = find(ring_.lead);
    if (!p || !lead || lead->place != mind::AT_BOX || lead->e.dead) { ring_.kind = -1, ring_.wait = why.range(1, 3), ring_.due.clear(); return; }
    ring_.t += dt;
    const Beat& b = p->beats[size_t(ring_.beat)];
    if (ring_.t < b.at) return;
    ring_.t = 0;
    const int n = int(ring_.ids.size());
    auto cue = [&](int id, float wait, int index) { ring_.due.push_back({wait, id, ring_.beat, index}); };
    float took = 0;
    switch (b.who) {
        case Lead: cue(ring_.lead, 0, 0); break;
        case Second: if (n > 0) cue(ring_.ids[0], 0, 0); break;
        case Third: if (n > 1) cue(ring_.ids[1], 0, 0); else if (n > 0) cue(ring_.ids[0], 0, 0); break;
        case Turn: {
            const float gap = p->kind == Ringing::Wave ? 0.16f : b.move >= 0 ? 0.85f : 0.45f;
            std::vector<int> row;                                                         // along the row, not in the order of its part
            for (auto& k : actors) if (std::find(ring_.ids.begin(), ring_.ids.end(), k->e.id) != ring_.ids.end()) row.push_back(k->e.id);
            std::sort(row.begin(), row.end(), [&](int x, int y) { return find(x)->slot < find(y)->slot; });
            for (int i = 0; i < int(row.size()); i++) cue(row[size_t(i)], gap * float(i), i);
            took = gap * float(std::max<int>(int(row.size()) - 1, 0));
            break;
        }
        case Rest: for (int i = 0; i < n; i++) cue(ring_.ids[size_t(i)], why.range(0, 0.35f), i); break;
        case All: cue(ring_.lead, 0, -1); for (int i = 0; i < n; i++) cue(ring_.ids[size_t(i)], why.range(0.02f, 0.30f), i); break;
    }
    ring_.t = -took;
    if (++ring_.beat < int(p->beats.size())) return;
    ring_.beat = 0;
    if (p->loops && ++ring_.round < 2 + why.turn(3)) return;
    ring_.kind = -1, ring_.wait = why.range(1.5f, 5.5f);
    // having done something together binds
    for (int x : ring_.ids) if (Actor* a = find(x)) if (Actor* l = find(ring_.lead); l && p->kind != Ringing::Squabble) closer(*a, *l, 0.02f), l->e.mind.relation(x).like = clampf(l->e.mind.relation(x).like + 0.02f, -1, 1), a->e.mind.add(JOY, 0.05f), a->e.mind.emo[BOREDOM] *= 0.5f;
}
// What this one does when his cue comes: the same scene looks different with every cast.
void Stage::ringPlay(Actor& a, int beat, int index, Fx& fx) {
    const Play* p = nullptr;
    const int kind = ring_.kind >= 0 ? ring_.kind : ring_.lately[0];
    for (const Play& q : plays()) if (int(q.kind) == kind) p = &q;
    if (!p || beat >= int(p->beats.size())) return;
    const Beat& b = p->beats[size_t(beat)];
    Mind& m = a.e.mind;
    const bool isLead = a.e.id == ring_.lead;
    Actor* other = find(isLead ? (ring_.ids.empty() ? -1 : ring_.ids[size_t(beat) % ring_.ids.size()]) : ring_.lead);
    if (other == &a) other = nullptr;
    const vec3 to = other ? eyesOf(*other) : boxAt + boxUp * 0.12f;
    const float side = other && dot(foot(*other) - foot(a), a.g.r0) < 0 ? -1.f : 1.f;
    ringBeats_++;
    if (!a.hidden) {
        const float fire = 0.75f + 0.3f * m.trait[VIGOUR] + 0.2f * m.trait[BRAVADO] - 0.25f * m.phys[FATIGUE];
        // the shy and the tired do it small, or do the quiet variant
        const int pick = m.trait[SOCIAL] + m.trait[VIGOUR] > 1.1f ? a.e.mind.why.turn(2) : m.trait[COWARD] + m.trait[LAZY] > 1.1f ? 2 : a.e.mind.why.turn(3);
        if (a.e.hands() || b.act[pick] == Act::HandsLap) act(a, b.act[pick], to, b.urge * fire, b.sec * a.e.mind.why.range(0.85f, 1.2f));
        a.order.lean = {b.lean.x * fire, b.lean.y * side * fire, b.lean.z};
        a.regard = to, a.regardT = b.sec, a.wear = b.wear == Mien::Calm ? a.wear : b.wear, a.wearT = b.wear == Mien::Calm ? a.wearT : b.sec;
        a.idle = std::max(a.idle, b.sec + a.e.mind.why.range(0.2f, 1.2f));
        if (b.hop > 0) { phys::Body& q = phys.bodies[size_t(a.body)]; q.wake(), q.v += a.upAxis * (b.hop * fire); }
    }
    if (b.snd != Snd::Count) fx.play(b.snd, shoulder(a), (a.hidden ? 0.06f : 0.16f) * (index > 2 ? 0.6f : 1.f), rng.range(0.9f, 1.25f));
    const bool speaks = b.who == Lead || b.who == Second || b.who == Third || b.who == Turn || index < 2 || a.e.mind.why.due(0.3f);
    switch (b.move) {
        case 0: if (speaks) saying(a, Move::Box, b.arg, 0.5f, fx, other ? other->e.id : -1); break;
        case 1: if (speaks) saying(a, Move::BoxBack, b.arg, 0.45f, fx, other ? other->e.id : -1); break;
        case 5: {                                                  // its name: whoever hears it can call it by that from now on
            saying(a, Move::MyName, 0, 0.4f, fx, other ? other->e.id : -1);
            for (auto& k : actors) if (k.get() != &a && k->place == mind::AT_BOX && !k->e.dead && !k->e.mind.out()) { Relation& r = k->e.mind.relation(a.e.id); if (!r.named) named_++; r.named = true, r.known = sat(r.known + 0.12f); }
            break;
        }
        case 6: {                                                  // drawn: the loser is not always a good one
            Actor* win = a.e.mind.why.due(0.5f) ? &a : other;
            if (!win) break;
            Actor* lose = win == &a ? other : &a;
            win->e.mind.add(JOY, 0.12f), act(*win, a.e.mind.why.due(0.5f) ? Act::FistPump : Act::Cheer, to, 1.3f, 1.4f), win->wear = Mien::Beam, win->wearT = 1.5f;
            if (lose) {
                const bool sore = lose->e.mind.trait[TOUCHY] > 0.62f;
                act(*lose, sore ? Act::PoundGround : a.e.mind.why.due(0.5f) ? Act::HeadInHands : Act::Shrug, eyesOf(*win), 1.2f, 1.4f), lose->wear = sore ? Mien::Annoyed : Mien::Mortified, lose->wearT = 1.6f;
            }
            break;
        }
        case 7: {                                                  // from mouth to mouth: the next in the row gets what this one has just got
            if (ring_.news < 0) ring_.news = ring_.lead;
            Actor* from = find(ring_.news);
            if (from && from != &a) if (Line l; story(*from, a, l)) {
                Convo c;
                c.who[0] = from->e.id, c.who[1] = a.e.id, c.teller = from->e.id, c.facts = 15;
                if (const int i = from->e.mind.annals.recall(now(), -1, -2, 0, from->e.mind.why, 30); i >= 0) c.telling = from->e.mind.annals.log[size_t(i)], handOn(c, *from, a), saying(*from, l.move, l.arg, 0.25f, fx, a.e.id);
            }
            ring_.news = a.e.id;
            break;
        }
        case 8: if (index < 1) cry(a, Voice::Gasp, 0.35f, fx); break;
        case 9: {
            Line l;
            Actor* hear = other ? other : &a;
            if (hear != &a && story(a, *hear, l)) {
                saying(a, l.move, l.arg, 0.5f, fx, hear->e.id);
                Convo c;
                c.who[0] = a.e.id, c.teller = a.e.id, c.facts = 15;
                if (const int i = m.annals.recall(now(), -1, -2, 0, m.why, 34); i >= 0) for (int id : ring_.ids) if (Actor* k = find(id); k && k->place == mind::AT_BOX) c.who[1] = id, c.telling = m.annals.log[size_t(i)], handOn(c, a, *k);
            } else saying(a, Move::BoxBack, B_::Story, 0.5f, fx);
            break;
        }
        default: break;
    }
}
