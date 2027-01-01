// What they say, when they say it and how loud: a sentence always belongs to what its speaker is doing and feeling, it breaks
// off the moment that changes, and a room full of them is quiet most of the time.
#include "game/stage.h"

using namespace mind;
using will::Stance;

static constexpr uint16_t one(Stance s) { return uint16_t(1u << int(s)); }
template <class... S>
static constexpr uint16_t bits(S... s) { return uint16_t((one(s) | ...)); }
static constexpr uint16_t ANY = 0xffff;

// Which attitudes a line can come out of.
static uint16_t tone(Topic t) {
    using enum Stance;
    constexpr uint16_t EASY = bits(Calm, Joyful, Proud, Warm, Busy, Count), SOFT = bits(Calm, Warm, Sad, Busy, Joyful, Count), HARD = bits(Hostile, Proud, Busy, Count, Calm), LOW = bits(Sad, Numb, Hurt, Ashamed, Scared, Pleading, Count),
                       ALARM = bits(Scared, Hurt, Pleading, Sad, Hostile, Warm, Count, Ashamed), KIND = bits(Warm, Calm, Sad, Busy, Scared, Count);
    if (t >= Topic::BoxCheer && t <= Topic::BoxLid) return 0xFFFF;
    switch (t) {
        case Topic::Quarrel: case Topic::QuarrelBack: case Topic::Provoke: case Topic::TearYou: case Topic::RipYou: case Topic::PinYou: return HARD | bits(Sad, Hurt, Scared);
        case Topic::BackDown: case Topic::CoolOff: return 0xFFFF;
        case Topic::Pinned2: case Topic::Halved: return ALARM;
        case Topic::Greet: case Topic::GreetBack: case Topic::Chat: case Topic::ChatBack: case Topic::Rumour: case Topic::RumourBack: case Topic::Play: case Topic::Bored: case Topic::Lick: case Topic::Sleepy: case Topic::Hum: case Topic::Stroll:
        case Topic::Nap: case Topic::Woken: case Topic::Explore: case Topic::Look: case Topic::Queue: case Topic::Lore: case Topic::WrongLore: case Topic::Craft: case Topic::Invent: case Topic::Spider: case Topic::Boss: case Topic::Meet: case Topic::Climb: case Topic::PeeNeed: case Topic::PeeDone: case Topic::CupJoy: case Topic::PodJoy: case Topic::BaleJoy: case Topic::MikanJoy: case Topic::MikanFull: case Topic::Family:
            return EASY;
        case Topic::Insult: case Topic::InsultBack: case Topic::Fight: case Topic::Bully: case Topic::Threaten: case Topic::Rent: case Topic::RentBack: case Topic::RoomTake: case Topic::Mine: case Topic::Guard: case Topic::StripRob: case Topic::EyeGouge:
        case Topic::Humiliate: case Topic::Cruel: case Topic::CaughtThief: case Topic::Revenge: case Topic::Vow: case Topic::TurfWarn: case Topic::Thief: case Topic::ThiefBack: case Topic::Rebel: case Topic::BoxWar: case Topic::FlySwat: case Topic::GunOut: case Topic::Hate: case Topic::HoldHim: case Topic::HaulOff: case Topic::BaleMine: case Topic::BaleSteal:
            return HARD | bits(Sad);
        case Topic::Win: case Topic::Boast: case Topic::Gang: case Topic::Command: case Topic::Turf: case Topic::Armed: case Topic::Loot: case Topic::Demand: case Topic::GiftArmed: case Topic::Feeder: case Topic::Price: case Topic::Reload:
            return bits(Proud, Hostile, Joyful, Calm, Busy, Count);
        case Topic::Plead: case Topic::Bullied: case Topic::StripBack: case Topic::GaveUp: case Topic::LeadAsk: case Topic::Contrary: case Topic::BoxWish: case Topic::Faint: case Topic::Lose:
            return LOW | bits(Calm, Joyful);
        case Topic::BoxJoy: case Topic::Passed: case Topic::GiftJoy: case Topic::Freed: case Topic::Appeal: case Topic::BoxClimb: case Topic::BoxIn: case Topic::KnowKind: case Topic::Trust: case Topic::Together: case Topic::Coat: case Topic::Dressed: case Topic::CellEat:
            return bits(Joyful, Proud, Warm, Calm, Pleading, Busy, Count);
        case Topic::Help: case Topic::HelpBack: case Topic::Comfort: case Topic::Console: case Topic::ConsoleBack: case Topic::Friend: case Topic::Hug: case Topic::Bandage: case Topic::BandageBack: case Topic::Teach: case Topic::TeachBack: case Topic::Sorry: case Topic::SorryBack:
        case Topic::Mediate: case Topic::MediateBack: case Topic::Forgive: case Topic::Rescue: case Topic::PullFree: case Topic::Treated: case Topic::Calm: case Topic::Loan:
            return KIND | bits(Hurt, Pleading, Joyful, Proud, Ashamed);
        case Topic::Panic: case Topic::PanicBig: case Topic::Run: case Topic::Flee: case Topic::WarnHand: case Topic::WarnGun: case Topic::HandNear: case Topic::KnowCruel: case Topic::VirusFear: case Topic::Vacuum: case Topic::Retreat: case Topic::Dark:
            return ALARM;
        case Topic::GriefNo: case Topic::GriefCry: case Topic::GriefNumb: case Topic::GriefTalk: case Topic::CheckAlive: case Topic::DragBody: case Topic::Keepsake: case Topic::AllAlone: case Topic::Alone: case Topic::Memento: case Topic::LastWords: case Topic::LastReply:
            return bits(Sad, Numb, Hurt, Warm, Scared, Hostile, Count, Pleading, Ashamed);
        case Topic::Naked: case Topic::Shy: case Topic::ShameLong:
            return bits(Ashamed, Scared, Pleading, Hostile, Hurt, Sad, Count, Calm);
        case Topic::Hurt: case Topic::Torn: case Topic::Stabbed: case Topic::Shot: case Topic::EyeLost: case Topic::Pinned: case Topic::Thrown: case Topic::Fallen: case Topic::PartLost: case Topic::Fever: case Topic::Infected: case Topic::Blind: case Topic::CheckWound: case Topic::LickWound: case Topic::Panting:
            return bits(Hurt, Scared, Sad, Pleading, Hostile, Numb, Ashamed, Calm, Warm, Busy, Count);
        case Topic::Stroked: case Topic::Wiped:
            return SOFT | bits(Ashamed, Hurt, Proud);
        case Topic::Mutter: case Topic::Filth: case Topic::Cleaning: case Topic::Plot: case Topic::Eat: case Topic::BadFood: case Topic::Fly:
            return SOFT | bits(Proud, Hurt, Ashamed, Hostile);
        default: return ANY;
    }
}
bool Stage::fits(Topic t, Stance s) { return t == Topic::Count || (tone(t) & one(s)); }
static bool fits(Voice v, Stance s) {
    using enum Stance;
    switch (v) {
        case Voice::Laugh: case Voice::Happy: case Voice::Boast: return bits(Calm, Joyful, Proud, Warm, Hostile, Busy, Count) & one(s);
        case Voice::Taunt: return bits(Hostile, Proud, Joyful, Calm, Count) & one(s);
        case Voice::Hum: return bits(Calm, Joyful, Proud, Warm, Busy, Count) & one(s);
        case Voice::Angry: return bits(Hostile, Proud, Hurt, Calm, Busy, Warm, Sad, Count) & one(s);
        case Voice::Sob: case Voice::Whimper: case Voice::Plead: case Voice::Beg: return bits(Scared, Hurt, Sad, Numb, Ashamed, Pleading, Warm, Count, Calm) & one(s);
        case Voice::Sigh: return bits(Calm, Sad, Numb, Hurt, Busy, Warm, Ashamed, Count) & one(s);
        case Voice::Shy: return bits(Ashamed, Warm, Calm, Joyful, Pleading, Scared, Count) & one(s);
        default: return true;
    }
}
Voice Stage::wordless(Stance s) {
    switch (s) {
        case Stance::Hostile: return Voice::Angry;
        case Stance::Scared: return Voice::Whimper;
        case Stance::Hurt: return Voice::Moan;
        case Stance::Sad: return Voice::Sob;
        case Stance::Joyful: case Stance::Warm: return Voice::Happy;
        case Stance::Proud: return Voice::Laugh;
        case Stance::Numb: case Stance::Calm: return Voice::Sigh;
        case Stance::Ashamed: return Voice::Shy;
        case Stance::Pleading: return Voice::Beg;
        case Stance::Busy: return Voice::Effort;
        default: return Voice::None;
    }
}
// What is going on in it, seen from outside.
Stance Stage::stance(const Actor& a) const {
    const Mind& m = a.e.mind;
    if (a.e.dead || m.phys[AWAKE] < 0.25f) return Stance::Numb;
    if (a.dying > 0 || m.ordeal.rules() || m.ordeal.tier() >= 3) return Stance::Hurt;
    const Stance d = a.will.busy ? will::stanceOf(a.will.now.deed) : Stance::Count;
    if (m.emo[PANIC] > 0.6f && d != Stance::Hostile) return Stance::Scared;
    if (d != Stance::Count) return d;
    struct K { float v; Stance s; };
    const K k[] = {{std::max(m.emo[FEAR], m.emo[PANIC]), Stance::Scared}, {std::max(m.emo[RAGE], m.emo[ANGER]), Stance::Hostile}, {m.painTotal(), Stance::Hurt}, {std::max(m.emo[GRIEF], m.emo[SADNESS]), Stance::Sad},
                   {m.emo[JOY], Stance::Joyful}, {m.emo[SWAGGER], Stance::Proud}, {m.emo[SHAME], Stance::Ashamed}, {m.emo[DESPAIR], Stance::Numb}};
    float top = 0.30f;
    Stance s = Stance::Count;
    for (const K& x : k) if (x.v > top) top = x.v, s = x.s;
    return s;
}
// "…he hits people", "…he takes things": what one says about somebody after his number.
Topic Stage::aboutWhat(Stim s) {
    switch (s) {
        case S_ROBBED: case S_BURGLED: case S_GIFT_TAKEN: return Topic::AboutThief;
        case S_PUNCHED: case S_PUSHED: case S_MOCKED: case S_SEE_FIGHT: return Topic::AboutBrute;
        case S_STABBED: case S_SHOT: case S_EYE_LOST: case S_HUMILIATED: case S_SLEEVE_OFF: return Topic::AboutCruel;
        case S_SEE_DEATH: case S_FRIEND_DEAD: return Topic::AboutKiller;
        case S_HELPED: case S_NURSED: case S_RESCUED: case S_HUGGED: case S_COMFORTED: case S_CONSOLED: case S_DRESSED_WOUND: case S_FORGIVEN: return Topic::AboutKind;
        case S_GANG: return Topic::AboutLeader;
        case S_NAKED: case S_SEE_NAKED: return Topic::AboutShame;
        case S_BOXED: case S_PASSED: case S_SEE_CHOSEN: case S_LIFT_ACCEPT: return Topic::AboutBoxer;
        case S_BETRAYED: case S_ACCUSED: return Topic::AboutTraitor;
        case S_PAID: return Topic::AboutRich;
        case S_ARMED: case S_GOT_BLADE: case S_GUN_DRAWN: case S_AIMED: return Topic::AboutArmed;
        case S_SICK: case S_VIRUS: case S_SEE_BLOOD: case S_SEE_CUT: case S_SEE_TORN: return Topic::AboutHurt;
        case S_SEALED: case S_ESCAPED: return Topic::AboutGone;
        case S_ATE_SELF: return Topic::AboutMad;
        default: return Topic::Count;
    }
}

// ----------------------------------------------------------------------------------------------- a voice
// Without words: a cry, a sob, a laugh. These were recorded.
float Stage::cries(Actor& a, int clip, float gain, Fx& fx) {
    const float can = a.e.speaks();
    if (can < 0.10f) return a.speaking = 0;                         // no throat, no breath: the mouth moves, and nothing comes
    SoundReq r;
    r.clip = clip, r.at = restToWorld(a, {0, 52, 9}), r.gain = gain * (a.held ? 1.1f : 0.85f) * (0.3f + 0.7f * can), r.who = a.e.id, r.rasp = sat(a.e.look.rasp * 0.5f + 0.7f * (1 - can) + 0.40f * a.agony.hoarse + 0.18f * a.agony.strain), r.tremble = sat(0.55f * a.e.mind.show(mind::FEAR) + 0.5f * a.e.mind.show(mind::PANIC) + 0.4f * a.e.mind.phys[mind::TEARS] - 0.12f);
    r.pitch = pitchOf(a) * a.e.mind.why.range(0.98f, 1.02f), r.wall = a.place == AT_BOX && a.hidden ? 2 : wall;
    a.clip = clip, a.words.clear(), a.pitch = r.pitch, a.lasting = (*bank)[clip].sec, a.speaking = a.lasting / r.pitch, a.turnT = 0;
    a.breath = a.speaking + (a.held || a.place == AT_PRESS ? a.e.mind.why.pause(0.5f, 1.5f) : a.e.mind.why.pause(0.15f, 0.6f));
    voicesUp_ += 1;
    fx.sounds.push_back(r);
    return a.speaking;
}
// The room carries only so much talk. Whoever is hurt or shouts is heard; small talk waits its turn, and then there is
// silence again for a while.
static int rankOf(Voice v) {
    switch (v) {
        case Voice::Death: return 4;
        case Voice::Scream: return 3;
        case Voice::Yelp: return 2;
        default: return 0;
    }
}
bool Stage::hasFloor(const Actor& a, int rank) const {
    // its own sentence comes first: nothing but real pain breaks it off, and one scream does not cut another
    if (a.speaking > 0.06f && (rank < 3 || rank <= a.rank || (rank < 4 && a.cutT > 0))) return false;
    if (rank < 3 && a.breath > 0) return false;
    int loud = 0;
    for (auto& k : actors) {
        if (k.get() == &a || k->hidden || k->speaking <= 0.10f) continue;
        // whoever talks at the other end of the room is in nobody's way, unless there are too many of them to follow anything
        if (rank < 3 && k->body >= 0 && a.body >= 0 && !k->held && k->place != AT_PRESS && length(foot(*k) - foot(a)) > (k->e.id == focus ? 0.095f : 0.065f) && ++loud < 6) continue;
        const bool star = k->held || k->e.id == focus || k->place == AT_PRESS;               // everybody listens to that one
        if (rank == 2 && uproar > 0 && !star && k->body >= 0 && a.body >= 0 && ++loud < 3) continue;      // something is after them: nobody waits for his turn
        if (rank < (star ? 4 : 3) && !(rank == 2 && k->rank != 1 && !star)) return false;
    }
    return true;
}
bool Stage::mayTalk(Actor& a, Topic t, float force) {
    const bool mine = a.held || a.e.id == focus;
    if (force > 0.8f) return true;
    if (voicesUp_ > (mine ? 6.0f : 5.4f)) return false;
    if (t != Topic::Count && lately_[size_t(t)] > 0 && !mine && force < 0.65f) return false;
    if (a.held) return true;
    const bool small = force < 0.42f;
    if (small) {
        if (a.mute > 0 || quiet_ > 0 || chatter_ < (mine ? 0.5f : 1.f) || voicesUp_ > 4.2f) return false;
        chatter_ -= mine ? 0.5f : 1.f, quiet_ = a.e.mind.why.pause(0.2f, 0.7f), a.mute = mine ? a.e.mind.why.pause(1.6f, 3.6f) : a.e.mind.why.pause(1.8f, 4.5f);
    } else if (a.mute > 0 && force < 0.6f && !mine) return false;
    else a.mute = std::max(a.mute, mine ? 0.9f : 1.6f);
    return true;
}
// Who only screams has nothing to tell. One place has breath for about seven wordless sounds a minute, somebody by himself for one in twelve seconds;
// what really tears it, and whatever the hand does to it, comes through all the same. The rest goes into words, or shows in the face.
bool Stage::mayCry(const Actor& a, Voice v, float force) const {
    if (v == Voice::Chew || v == Voice::Death || a.e.dead || a.dying > 0) return true;
    const float since = float(lived_) - a.cried;
    if (a.held || a.agony.byHand > 0 || a.place == AT_PRESS) return since > 2.5f;
    if (force > 0.95f && v == Voice::Scream) return since > 6 && cryAt_ < lived_ + 45;
    return since > 12 && cryAt_ < lived_ + 9;
}
float Stage::cry(Actor& a, Voice v, float force, Fx& fx) {
    if (v == Voice::None) return 0;
    if (!a.e.dead && !moved(a, heart::cry(v))) { v = heart::voice(a.heart.feel); if (v == Voice::None) return 0; }
    if (!mayCry(a, v, force)) return 0;
    if (v == Voice::Chew) { fx.play(Snd::Crunch, restToWorld(a, {0, 50, 8}), 0.12f + 0.2f * force, 1.5f); return 0; }
    if (!hasFloor(a, rankOf(v))) return 0;
    if (a.speaking > 0.06f) a.cutT = 5;            // not again so soon
    a.rank = rankOf(v);
    int c = bank && bank->ready() ? bank->pick(audio::CRY, int(v), a.e.look.voiceOf(), nullptr, rng, a.clip) : -1;
    a.said = Topic::Count, a.sound = v;
    overhears(a, v, force);
    a.cried = float(lived_), cryAt_ = std::max(cryAt_, lived_) + 8.5f;
    if (c >= 0) return cries(a, c, 0.30f + 0.75f * std::min(force, 1.1f), fx);
    // no wordless recording: it finds words after all
    static const std::pair<Voice, Topic> WORDS[] = {{Voice::Plead, Topic::Plead}, {Voice::Beg, Topic::Plead}, {Voice::Shy, Topic::Shy}, {Voice::Mutter, Topic::Mutter}, {Voice::Hum, Topic::Hum}, {Voice::Boast, Topic::Boast}, {Voice::Effort, Topic::Effort}};
    for (auto& [k, t] : WORDS) if (k == v) return say(a, t, force, fx);
    return a.speaking = 0.6f;
}
void Stage::expect(Actor& a, int to, Topic t, int clip, float after, float force) {
    const int odd = clip >= 0 && bank && bank->ready() ? (*bank)[clip].odd : 0;
    const heart::Hearer h = heart::sense(t, odd).to;
    if (h != heart::Hearer::One && h != heart::Hearer::Foe && h != heart::Hearer::All) return;
    spokenTo_++;
    answers_.push_back({after + a.e.mind.why.pause(0.10f, 0.45f), to, a.e.id, t, clampf(force, 0.15f, 0.8f), 0, odd});
}
float Stage::say(Actor& a, Topic t, float force, Fx& fx, int to, int rank) {
    if (t == Topic::Count || !hasFloor(a, rank) || !truth(a, t, to) || !moved(a, heart::words(t)) || !mouth(a, to, force, rank)) return 0;
    const int c = fresh(a, audio::SPOKEN, int(t), to);
    if (c < 0 && bank && bank->ready()) {                       // nothing it could honestly say about that, or it has said all of it already
        for (int i : bank->all(audio::SPOKEN, int(t))) if (force > 0.45f && (*bank)[i].by(a.e.look.voiceOf()) && worn(a, bank->text(i)) > 0.25f) return cry(a, heart::voice(a.heart.feel), force * 0.8f, fx);      // so there is only the sound
        return 0;
    }
    a.rank = rank;
    a.said = t, a.sound = Voice::None, lately_[size_t(t)] = a.e.mind.why.range(14, 34), std::rotate(a.spoke.begin(), a.spoke.end() - 1, a.spoke.end()), a.spoke[0] = {t, lived_};
    if (c >= 0) utter(a, words(c), c, 0.40f + 0.65f * std::min(force, 1.1f), fx);
    else a.speaking = 1.2f;
    // whoever is spoken to may have something to say to that
    if (to >= 0 && to != a.e.id && a.talking < 0) expect(a, to, t, c, a.speaking, force);
    return a.speaking;
}
// The name of the one it is about, which is its number.
std::string Stage::calls(const Actor& a, int name) const {
    if (!bank || !bank->ready() || name < 0 || (name != a.e.id && !a.e.mind.named(name))) return {};       // one cannot call somebody whose number one has never heard
    const std::vector<int>& all = bank->all(audio::NAME, nameIndex(name));
    return all.empty() ? std::string() : words(all.front());
}
float Stage::call(Actor& a, int name, Topic rest, float force, Fx& fx, int to) {
    if (!hasFloor(a, 1) || !truth(a, rest, name) || !moved(a, heart::words(rest)) || !mouth(a, to, force, 1)) return 0;
    a.rank = 1;
    const std::string n = calls(a, name);
    if (n.empty()) return say(a, rest, force, fx, to);
    if (to >= 0 && to != name) if (Actor* q = find(to)) q->e.mind.relation(name).named = true;
    const int c = rest == Topic::Count ? -1 : fresh(a, audio::SPOKEN, int(rest), name);
    a.said = rest, a.sound = Voice::None;
    std::string text = c >= 0 ? n + "、" + words(c) : n + (force > 0.6f ? "！" : "。");
    if (takes && takes->ready() && c < 0 && !recorded(a, text)) {                   // that number nobody has called out so that one could make it out: then quietly, or not at all
        text = n + (force > 0.6f ? "。" : "！");
        if (!recorded(a, text)) return rest == Topic::Count ? 0 : say(a, rest, force, fx, to);
    }
    utter(a, std::move(text), c, 0.40f + 0.65f * std::min(force, 1.1f), fx);
    if (rest == Topic::Count) return a.speaking;
    lately_[size_t(rest)] = a.e.mind.why.range(14, 34);
    if (to >= 0 && to != a.e.id && a.talking < 0) expect(a, to, rest, c, a.speaking, force);
    return a.speaking;
}
void Stage::hush(Actor& a, Fx& fx) {
    if (a.speaking > 0) fx.hush(a.e.id);
    a.speaking = 0, a.said = Topic::Count, a.sound = Voice::None;
}
// Word and deed: a sentence that no longer belongs here is not finished.
void Stage::speech(Actor& a, float dt, Fx& fx) {
    a.mute = std::max(0.f, a.mute - dt), a.refusedT = std::max(0.f, a.refusedT - dt), a.excused &= a.refusedT > 0, a.breath = std::max(0.f, a.breath - dt), a.cutT = std::max(0.f, a.cutT - dt);
    if (a.addr >= 0 && a.speaking <= 0.02f) a.addr = -1;
    if (a.speaking <= 0.15f || a.e.dead) { a.turnT = 0; return; }
    if (a.said == Topic::Count && a.sound == Voice::None) return;  // part of a conversation, which looks after itself
    const Stance s = stance(a);
    const bool wrong = a.said != Topic::Count ? !fits(a.said, s) : !::fits(a.sound, s);
    if (!wrong) { a.turnT = 0; return; }
    // it finishes what it is saying, unless something quite different has hold of it and there is a lot left to say
    if (a.held || a.place == AT_PRESS || a.speaking < 0.7f || (a.turnT += dt) < 0.5f) return;
    a.turnT = 0;
    const bool words = a.said != Topic::Count;
    hush(a, fx);
    if (words && s != Stance::Count && s != Stance::Calm && s != Stance::Busy) cry(a, wordless(s), 0.45f, fx);
}
