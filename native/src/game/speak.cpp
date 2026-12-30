// Talking to him. An eraser that has something on its mind about the human, and has him before its eyes, turns to him and says so in
// three breaths: how it turns to him, what has happened, what it would like of him. The reason is never made up: every one of the
// fifty-five is looked up in what it has lived through, in what its body feels and in what can be seen around it, and the one that
// weighs most and has not just been said is the one it speaks of. Then it waits to see what he does about it.
#include "game/stage.h"

using namespace mind;
namespace Why = says::HuWhy;
namespace Wish = says::HuWish;

namespace {
constexpr int REASONS = int(sizeof says::HU_FEELING);
constexpr uint8_t OWN = 1, SAW = 2;
float flat(vec3 d) { return std::hypot(d.x, d.z); }
}  // namespace

// How true each of them is right now, 0 not at all.
std::array<float, 55> Stage::reasons(const Actor& a) const {
    static_assert(REASONS == 55);
    std::array<float, 55> r{};
    const Mind& m = a.e.mind;
    const auto& T = m.trait;
    const uint32_t t = now();
    const auto& log = m.annals.log;
    // the deepest trace of any of these in the last `days`; him: only what he did himself
    auto lived = [&](std::initializer_list<Stim> s, float days, bool him = false, uint8_t src = OWN) {
        float best = 0;
        const uint32_t span = uint32_t(days * 1000);
        for (size_t i = log.size(), n = 0; i-- > 0 && n < 600; n++) {
            const Trace& k = log[i];
            if (t - k.at > span || (him && k.who != -1) || !((k.src == Trace::Own ? OWN : k.src == Trace::Saw ? SAW : 0) & src)) continue;
            for (Stim x : s) if (k.what == x) best = std::max(best, (0.35f + 0.65f * float(k.weight) / 255) * (1 - 0.7f * float(t - k.at) / float(span)));
        }
        return best;
    };
    auto cared = [&](Care c, float secs) { const size_t i = size_t(c); return a.sated[i] > 0.05f && lived_ - a.satedAt[i] < secs ? 1 - float(lived_ - a.satedAt[i]) / secs : 0.f; };
    const vec3 f = foot(a);
    const float dread = m.dread();
    int mates = 0;
    for (const Relation& q : m.relations) mates += q.trust.tie >= Tie::Mate;
    int near = 0;
    for (auto& o : actors) near += o.get() != &a && !o->e.dead && !o->hidden && flat(foot(*o) - f) < 0.07f;
    // ---- glad
    r[Why::Fed] = 0.9f * cared(Care::Feed, 150);
    r[Why::Warm] = stove > 0.3f && length(f - stoveP) < 0.30f && m.phys[WARMTH] > 0.45f ? 0.6f : 0;
    r[Why::Played] = 0.7f * lived({S_PLAYED}, 0.3f);
    r[Why::Cleaned] = std::max(0.8f * lived({S_CLEANED_PLACE}, 0.4f), 0.6f * cared(Care::Wipe, 90)) * (m.squalor < 30 ? 1.f : 0.f);
    r[Why::Dressed] = a.e.naked() ? 0 : 0.9f * cared(Care::Dress, 200);
    r[Why::Freed] = a.tour.away() || (site == HOME && houseOf(f) < 0 && !onTable(f)) ? 0.7f : 0;
    r[Why::HomeAgain] = site == HOME ? 0.9f * lived({S_HOME, S_PROMISE}, 0.5f) : 0;
    r[Why::Friend] = mates ? 0.7f * lived({S_FAMILY, S_COMPANY, S_HUGGED}, 0.5f) : 0;
    r[Why::Stroked] = 0.8f * cared(Care::Stroke, 60) * (m.trust > 0 ? 1.f : 0.f);
    r[Why::Toy] = a.dear.toy >= 0 && !(a.dear.gone & 2) ? 0.45f * a.dear.ofToy : 0;
    r[Why::House] = site == HOME && houseOf(f) >= 0 && a.turf.on && m.squalor < 25 && m.trust > 0 ? 0.4f : 0;
    r[Why::Won] = 0.8f * lived({S_WON_FIGHT, S_FLY_KILLED}, 0.15f);
    // ---- fond of him
    const float fond = sat(m.trust);
    r[Why::Years] = day - a.e.joined > 20 && m.hand.tie >= Tie::Friend ? 0.5f * fond : 0;
    r[Why::Trusting] = m.hand.tie >= Tie::Friend && dread < 0.15f ? 0.6f * fond : 0;
    r[Why::Saved] = m.hand.proofs & Trust::Saved ? 0.75f * fond : 0;
    r[Why::GentleHand] = std::max(0.7f * cared(Care::Gentle, 120), m.grip > 0.75f ? 0.4f * fond : 0.f);
    r[Why::Company] = m.hand.tie >= Tie::Mate && m.emo[FEAR] < 0.2f ? 0.45f * fond : 0;
    // ---- sad
    r[Why::Lonely] = std::max(m.need[N_COMPANY] - 0.55f, m.emo[LONELY] - 0.35f) * 1.6f * (near ? 0.4f : 1.f);
    r[Why::FriendGone] = 1.1f * lived({S_FRIEND_DEAD}, 3, false, OWN | SAW);
    r[Why::Starving] = m.starved() > 0.5f ? 0.5f + 0.5f * sat(m.starved() - 0.5f) : 0;
    r[Why::Freezing] = m.phys[WARMTH] < 0.36f ? 0.5f + 1.2f * (0.36f - m.phys[WARMTH]) : 0;
    r[Why::Dirty] = m.squalor > 45 ? 0.4f + 0.4f * sat(m.squalor / 200) * (0.5f + T[CLEAN]) : 0;
    r[Why::LostPart] = a.e.volume < 0.9f || a.e.hands() < 2 ? 0.45f + 0.4f * sat(1 - a.e.volume) : 0;
    r[Why::LostDear] = a.dear.gone & 3 ? 0.9f * (a.dear.gone & 1 ? a.dear.ofCloth : a.dear.ofToy) : 0;
    r[Why::Blind] = a.e.sees() == 0 ? 0.9f : 0;
    r[Why::Ignored] = a.unheard >= 2 ? 0.35f + 0.1f * float(std::min<int>(a.unheard, 5)) : 0;
    r[Why::Bare] = a.e.naked() ? 0.4f + 0.5f * T[SHAMEFUL] : 0;
    // ---- afraid of him, or of what is about
    r[Why::HandHurts] = dread > 0.35f && m.belief[B_HAND_CRUEL] > 0.35f ? 0.5f + 0.5f * dread : 0;
    r[Why::Blades] = lived({S_SCISSORS_NEAR, S_KNIFE_NEAR, S_CUT, S_KNIFE_CUT, S_SEE_CUT}, 1, true, OWN | SAW);
    r[Why::Basin] = site == FACTORY ? std::max(0.8f * lived({S_CHUTE_NEAR}, 0.4f), 0.5f * m.belief[B_PIT] * sat(m.belief[B_DEATH] + 0.3f)) : 0;
    r[Why::Darkness] = dark > 0.5f || lived({S_BLACKOUT}, 0.2f) > 0 ? 0.6f : 0;
    r[Why::Beast] = 1.1f * lived({S_FLY_PECK, S_FLY_NEAR}, 0.3f) * (a.e.mind.emo[FEAR] > 0.15f ? 1.f : 0.f);
    r[Why::Plague] = a.e.sick() > 0.15f ? 0.5f + 0.5f * a.e.sick() : 0;
    r[Why::Witness] = 1.2f * lived({S_SEE_DEATH, S_SEE_TORN, S_SEE_THROWN}, 2, true, SAW | OWN);
    // ---- uneasy
    r[Why::Tomorrow] = sat(0.15f + 0.5f * T[JUMPY] * sat(1 - fond) + 0.25f * sat(m.strain()));
    r[Why::Ship] = site == FACTORY && a.passed ? 0.6f : site == FACTORY ? 0.35f : 0;
    r[Why::Strain] = m.strain() > 0.5f ? 0.3f + 0.5f * sat(m.strain() - 0.5f) : 0;
    r[Why::Crowd] = near >= 5 ? 0.35f + 0.06f * float(near) : 0;
    r[Why::Noise] = site != HOME ? 0.8f * lived({S_NOISE, S_PRESS_NEAR}, 0.2f, false, OWN | SAW) : 0;
    r[Why::Aging] = a.e.old() ? 0.5f : 0;
    // ---- angry with him: only for what he did
    r[Why::Torn] = 1.2f * lived({S_TEAR, S_CUT, S_KNIFE_CUT, S_SHOT, S_PINNED}, 1.5f, true);
    r[Why::Stripped] = a.e.naked() ? 1.2f * lived({S_SLEEVE_OFF}, 2, true) : 0;
    r[Why::FriendHurt] = 1.1f * lived({S_SEE_TORN, S_SEE_CUT}, 1, true, SAW | OWN) * (mates || m.trait[EMPATHY] > 0.5f ? 1.f : 0.3f);
    r[Why::Stolen] = a.dear.gone && a.dear.thief == -1 ? 1.1f : lived({S_GIFT_TAKEN, S_MIKAN_LOST}, 0.4f, true);
    r[Why::Filth] = site == HOME && m.squalor > 80 ? 0.4f + 0.4f * T[TEMPER] : 0;
    r[Why::Tagged] = a.tour.gps ? 0.55f : 0;
    r[Why::Locked] = site == HOME && houseOf(f) >= 0 && !mayLeave(a) ? 0.25f + 0.45f * T[CURIOUS] * sat(1.1f - fond) : 0;
    r[Why::Thrown] = 1.1f * lived({S_THROWN, S_SHAKE}, 0.6f, true);
    // ---- nothing in particular
    const float idle = sat(0.6f - m.arousal()) * (0.3f + 0.4f * T[TALKATIVE] + 0.3f * T[CURIOUS]);
    r[Why::Thinking] = 0.7f * idle, r[Why::Weather] = site == HOME ? 0.6f * idle : 0, r[Why::Question] = 0.8f * idle * (0.5f + 0.5f * T[CURIOUS]);
    r[Why::Evening] = site == HOME && (clockOf > 17.5f || clockOf < 4) ? 0.7f * idle : 0;
    // ---- sorry
    const float soft = 0.4f + 0.6f * fond;
    r[Why::Stole] = a.stole & 1 ? 0.6f * soft : 0;
    r[Why::Ran] = a.stole & 2 && !a.tour.away() ? 0.6f * soft : 0;
    r[Why::Fought] = lived_ - a.fought < 60 ? 0.6f * soft * (1 - T[TEMPER]) : 0;
    return r;
}
// Where he is, if it can tell: his hand, else his face.
bool Stage::hears(const Actor& a, vec3& at) const {
    if (hand_.there && length(hand_.p - shoulder(a)) < 0.45f) { at = hand_.p; return true; }
    at = eye;
    return length(eye - shoulder(a)) < 1.1f;                 // whoever is blind goes by the breathing
}
void Stage::address(float dt, Fx& fx) {
    addressT_ = std::max(0.f, addressT_ - dt);
    Actor* who = nullptr;
    int what = -1;
    float best = 0;
    for (auto& p : actors) {
        Actor& a = *p;
        Mind& m = a.e.mind;
        // ---- has he heard?
        if (a.hopeT > 0 && (a.hopeT -= dt) <= 0) { a.unheard = uint8_t(std::min(a.unheard + 1, 20)), m.add(SADNESS, 0.05f), m.add(LONELY, 0.05f), a.wishes = -1; }
        if (a.e.dead || a.hidden || a.talking >= 0 || a.speaking > 0 || a.nextClip >= 0 || a.hopeT > 0 || m.out() || a.agony.stage > 1 || a.dying > 0 || a.pinned || a.tour.away()) continue;
        // what is not said piles up; whoever likes to talk gets there sooner
        a.sayT += dt * (0.25f + 0.55f * m.trait[TALKATIVE] + 0.35f * m.trait[SOCIAL]) * (a.held ? 3.f : 1.f);
        if (addressT_ > 0 || a.sayT < 14) continue;
        vec3 at;
        if (!hears(a, at)) { a.sayT = 12; continue; }
        a.sayT = 9;                                          // looks again in a while
        const auto r = reasons(a);
        for (int i = 0; i < REASONS; i++) {
            if (r[size_t(i)] <= 0.05f) continue;
            const uint32_t since = a.toldHim[size_t(i)] ? now() - a.toldHim[size_t(i)] : 100000;
            const int k = says::HU_FEELING[i];
            const float w = r[size_t(i)] * sat(float(since) / (k == 6 ? 900.f : 400.f)) * (0.85f + 0.3f * m.why.lean(uint32_t(i) + 700));       // each has its own heart
            if (w > best && moved0(a, k)) best = w, who = &a, what = i;
        }
    }
    if (!who || best < 0.16f || !hasFloor(*who, 1)) return;
    speakTo(*who, what, fx);
}
// Which feelings such a sentence can come from.
heart::Mask Stage::keyOf(int k) {
    using F = heart::Feel;
    static const heart::Mask M[] = {heart::of(F::Glad, F::Proud, F::Playful, F::Eager), heart::of(F::Tender, F::Glad, F::Calm), heart::of(F::Grief, F::Tired, F::Pain, F::Worried), heart::of(F::Afraid, F::Pain),
                                    heart::of(F::Worried, F::Curious, F::Tired), heart::of(F::Angry, F::Spite), heart::of(F::Calm, F::Curious, F::Tired, F::Glad), heart::of(F::Sorry, F::Ashamed, F::Tender)};
    return M[k];
}
bool Stage::moved0(const Actor& a, int k) const {
    const heart::Heart& h = a.heart;
    if (h.allows(keyOf(k))) return true;
    for (int i = 0; i < heart::FEELS; i++)
        if (keyOf(k) & heart::one(heart::Feel(i)) && !heart::clash(heart::Feel(i), h.feel) && h.score[size_t(i)] >= 0.70f * h.power - 0.05f) return true;
    return false;
}
bool Stage::speakTo(Actor& a, int what, Fx& fx) {
    Mind& m = a.e.mind;
    const int k = says::HU_FEELING[what];
    vec3 at;
    if (!hears(a, at) || !moved(a, keyOf(k))) return false;
    // ---- what it wants of him: of the two wishes that go with the feeling the one that fits the reason and its nature
    const auto& T = m.trait;
    auto wish = [&]() -> int {
        switch (k) {
            case 0: return T[POLITE] + 0.4f * m.trust > 0.75f || what == Why::Dressed || what == Why::HomeAgain ? Wish::GladThanks : Wish::GladMore;
            case 1: return m.hand.tie >= Tie::Best || what == Why::Saved ? Wish::LoveYou : Wish::LoveStay;
            case 2: return what == Why::Lonely || what == Why::FriendGone || what == Why::Blind || (what == Why::Ignored && T[SOCIAL] > 0.4f) ? Wish::SadHold : Wish::SadHelp;
            case 3: return what == Why::HandHurts || what == Why::Blades || what == Why::Basin || what == Why::Witness ? Wish::FearStop : Wish::FearHide;
            case 4: return what == Why::Tomorrow || what == Why::Ship ? Wish::AnxTell : Wish::AnxNear;
            case 5: return T[PRIDE] > 0.55f || what == Why::Locked || what == Why::Filth ? Wish::AngryAnswer : Wish::AngryStop;
            case 6: return what == Why::Question ? Wish::CalmAsk : Wish::CalmTalk;
            default: return T[PRIDE] < 0.5f ? Wish::SorryForgive : Wish::SorryPromise;
        }
    };
    const int w = wish();
    const int c0 = fresh(a, audio::TALK, says::BASE[int(Move::HuCall)] + k), c1 = fresh(a, audio::TALK, says::BASE[int(Move::HuWhy)] + what), c2 = fresh(a, audio::TALK, says::BASE[int(Move::HuWish)] + w);
    if (bank && bank->ready() && (c1 < 0 || c0 < 0)) return false;
    const float force = k == 5 ? 0.62f : k == 3 ? 0.5f : k == 2 ? 0.34f : 0.40f, g = 0.40f + 0.65f * force;
    a.said = Topic::Count, a.sound = Voice::None, a.rank = 1, a.breath = 0;
    if (c0 >= 0) voice(a, c0, g, fx), a.nextGain = g, a.follows(std::array<int, 2>{c1, c2}.data(), 2);
    else a.speaking = 4;
    a.addr = int8_t(k), a.wishes = int8_t(w), a.toldHim[size_t(what)] = std::max(now(), 1u), a.sayT = 0, addressT_ = m.why.range(7, 13);
    a.hopeT = k == 0 || k == 6 ? 0 : 25;                      // a thank-you wants nothing back
    if (what == Why::Ran) a.stole &= uint8_t(~2);
    if (what == Why::Stole) a.stole &= uint8_t(~1);
    if (what == Why::Ignored) a.unheard = 0;
    addressed_[size_t(k)]++, reasonsTold_[size_t(what)]++;
    // ---- face and hands say the same
    using enum Mien;
    static const std::initializer_list<Mien> FACE[] = {{Beam, Smile, Laugh}, {Tender, Smile, Bashful}, {Sad, Weeping, Forlorn}, {Dread, Begging, Cower}, {Uneasy, Nervous, Thinking}, {Furious, Glare, Indignant}, {Curious, Thinking, Calm}, {Bashful, Sad, Mortified}};
    static const std::initializer_list<Act> HANDS[] = {{Act::WaveBoth, Act::Cheer, Act::ArmsWide}, {Act::HandOnChest, Act::HeartArms, Act::Reach}, {Act::Reach, Act::WipeTears, Act::HugSelf}, {Act::PalmsOut, Act::Beg, Act::Shield},
                                                       {Act::WringHands, Act::RubArm, Act::HugSelf}, {Act::ShakeFist, Act::Point, Act::HandsHips}, {Act::TalkHands, Act::ChinRub, Act::Beckon}, {Act::Bow, Act::Clasp, Act::HandsBehind}};
    a.regard = at, a.regardT = 7, a.wear = anyOf(a, FACE[k]), a.wearT = 7;
    if (a.e.hands() && !a.held) act(a, fitting(a, HANDS[k]), at, 1.15f, 3.2f);
    m.ease(1.5f);                                             // it is off its chest
    m.emo[LONELY] *= 0.9f, m.need[N_COMPANY] = std::max(0.f, m.need[N_COMPANY] - 0.05f);
    return true;
}
// He does something for it while it still waits: so he has understood.
void Stage::heardBy(Actor& a, Care c, Fx& fx) {
    if (a.hopeT <= 0 || a.wishes < 0) return;
    const bool near = c == Care::Stroke || c == Care::Gentle;
    const int k = a.wishes / 2;
    const bool right = k == 3 ? near : a.wishes == Wish::SadHelp ? !near || a.toldHim[Why::Ignored] == now() : true;
    if (!right) return;
    Mind& m = a.e.mind;
    a.hopeT = 0, a.unheard = 0, a.wishes = -1, answeredHim_++;
    m.trust = clampf(m.trust + 0.03f * (1 - std::max(m.trust, 0.f)), -1, 1), m.add(JOY, 0.2f), m.add(RELIEF, 0.25f), m.ease(6);
    m.belief[B_HAND_KIND] = sat(m.belief[B_HAND_KIND] + 0.05f);
    (void)fx;
}
