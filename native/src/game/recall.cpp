// What a life has left behind in it, at work: a place, a face or a thing brings something back; that changes its mood, its look,
// what it does with its hands and how it stands to others; and what it remembers it can tell so that the other one knows it too.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace X = says::Past;
namespace E_ = says::PastEnd;
namespace F_ = says::PastFelt;

// Which entry of the list of what happens to others (Move::Theirs, without Seen/Told); -1: nothing to tell.
int Stage::theirsOf(const Trace& t) {
    static const char* const ORDER[] = {"Hit", "Robbed", "Stripped", "Cut", "Torn", "Thrown", "Shot", "Stabbed", "Pushed", "Rescued", "Fed", "Petted", "Died", "Boxed", "Left", "Fell", "Won", "Fled", "Ill", "Healed", "Crushed"};
    static_assert(int(says::ARGS[int(Move::Theirs)]) == 2 * int(std::size(ORDER)));
    enum { Hit, Robbed, Stripped, Cut, Torn, Thrown, Shot, Stabbed, Pushed, Rescued, Fed, Petted, Died, Boxed, Left, Fell, Won, Fled, Ill, Healed, Crushed };
    switch (t.what) {
        case S_PUNCHED: case S_SEE_FIGHT: return Hit;
        case S_ROBBED: case S_BURGLED: return Robbed;
        case S_SLEEVE_OFF: case S_HUMILIATED: case S_SEE_NAKED: return Stripped;
        case S_CUT: case S_KNIFE_CUT: case S_SEE_CUT: return Cut;
        case S_TEAR: case S_SEE_TORN: return Torn;
        case S_THROWN: case S_SEE_THROWN: return Thrown;
        case S_SHOT: return Shot;
        case S_STABBED: case S_EYE_LOST: return Stabbed;
        case S_PUSHED: return Pushed;
        case S_RESCUED: case S_HELPED: return Rescued;
        case S_ATE_WHITE: case S_ATE_BLACK: case S_SEE_FED: return Fed;
        case S_STROKE: return Petted;
        case S_SEE_DEATH: case S_FRIEND_DEAD: case S_SEE_CORPSE: return Died;
        case S_SEE_CHOSEN: case S_BOXED: return Boxed;
        case S_PROMISE: case S_SEE_PROMISE: return Left;
        case S_FALL: return Fell;
        case S_WON_FIGHT: return Won;
        case S_ESCAPED: return Fled;
        case S_VIRUS: case S_SICK: return Ill;
        case S_NURSED: case S_DRESSED_WOUND: return Healed;
        case S_PRESSED: return Crushed;
        default: return -1;
    }
}
int Stage::feltOf(const Trace& t) {
    const Appraisal& a = appraisal(Stim(t.what));
    if (t.valence > 0) return a.social > 0.3f || t.what == S_STROKE || t.what == S_HUGGED || t.what == S_NURSED ? F_::Warm : F_::Happy;
    if (t.what == S_SLEEVE_OFF || t.what == S_HUMILIATED || t.what == S_NAKED || a.shame > 0.5f) return F_::Ashamed;
    if (t.what == S_FRIEND_DEAD || t.what == S_PARTED || t.what == S_NOT_CHOSEN) return t.weight > 230 ? F_::Numb : F_::Sad;
    if (a.insult > 0.45f || t.what == S_ROBBED || t.what == S_BETRAYED || t.what == S_BURGLED) return F_::Angry;
    if (a.hurt > 0.3f && a.hurt >= a.threat * 0.8f) return F_::Hurt;
    return a.threat > 0.25f ? F_::Scared : F_::Sad;
}
// How it ended, as far as it can know: from what came after.
int Stage::endOf(const Actor& a, const Trace& t) const {
    if (t.end != Trace::DARK) return t.end;
    const Mind& m = a.e.mind;
    if (t.src != Trace::Own) {
        const Actor* o = t.whom >= 0 ? find(t.whom) : nullptr;
        if (!o) return t.src == Trace::Saw && t.valence < 0 ? int(E_::Lost) : -1;
        if (!a.e.mind.annals.of(t.whom) && t.src == Trace::Told) return -1;
        if (o->e.dead) return E_::Lost;
        return t.valence > 0 ? int(E_::Proud) : o->e.damage() > 0.1f ? int(E_::Scar) : o->e.bleeding() > 0.02f ? int(E_::Ongoing) : int(E_::Healed);
    }
    if (t.valence > 0) return t.what == S_RESCUED || t.what == S_NURSED || t.what == S_DRESSED_WOUND ? E_::Saved : E_::Proud;
    const Appraisal& ap = appraisal(Stim(t.what));
    for (size_t k = m.annals.log.size(); k-- > 0;) {               // what came after it, with the same one or on the same day
        const Trace& o = m.annals.log[k];
        if (o.at <= t.at) break;
        if (o.src != Trace::Own) continue;
        if (t.who >= 0 && o.what == S_WON_FIGHT && o.who == t.who) return E_::Avenged;
        if (o.day() == t.day() && (o.what == S_RESCUED || o.what == S_DRESSED_WOUND)) return E_::Saved;
        if (o.day() == t.day() && o.what == S_ESCAPED) return E_::Ran;
    }
    if (t.what == S_ROBBED || t.what == S_FRIEND_DEAD || t.what == S_PART_LOST || t.what == S_EYE_LOST) return E_::Lost;
    if (t.who >= 0) if (const Relation* r = m.knows(t.who)) { if (r->like > 0.15f) return E_::Forgave; if (r->like < -0.35f) return E_::Grudge; }
    if (ap.hurt > 0.3f) {
        if (day - t.day() < 1 && (a.e.bleeding() > 0.02f || m.painTotal() > 0.2f)) return E_::Ongoing;
        return a.e.damage() > 0.06f ? E_::Scar : day - t.day() > 1 ? E_::Healed : E_::Learnt;
    }
    return dearestBond(a) < 0.15f ? E_::Alone : E_::Learnt;
}
float Stage::dearestBond(const Actor& a) const { float b = 0; for (const Relation& r : a.e.mind.relations) b = std::max(b, r.bond); return b; }
// What to beware of, after that; -1: nothing.
int Stage::lessonOf(const Trace& t) {
    namespace L = says::Lesson;
    if (t.valence > -20) return -1;
    switch (t.what) {
        case S_CUT: case S_SCISSORS_NEAR: case S_SCISSORS_SEEN: case S_SEE_CUT: return L::Scissors;
        case S_KNIFE_CUT: case S_KNIFE_NEAR: case S_STABBED: case S_EYE_LOST: return L::Knife;
        case S_PRESSED: case S_PRESS_NEAR: return L::Press;
        case S_FLY_PECK: case S_FLY_NEAR: return L::Fly;
        case S_FALL: case S_PUSHED: return L::Heights;
        case S_SHOT: case S_AIMED: case S_BANG: return L::Gun;
        case S_SICK: case S_VIRUS: case S_ATE_JUNK: return L::Food;
        case S_SEE_BLOOD: return L::Blood;
        case S_PUNCHED: case S_SEE_FIGHT: return L::Fight;
        case S_ROBBED: case S_BETRAYED: case S_BURGLED: case S_HUMILIATED: return L::Others;
        case S_TEAR: case S_THROWN: case S_SQUEEZE: case S_SHAKE: case S_SEE_TORN: case S_SEE_THROWN: case S_PINNED: return L::Hand;
        case S_DARK: return L::Dark;
        default: return -1;
    }
}
// What it says of it: its own story in the first person, others' as seen or heard. who: the one named, or -1.
bool Stage::opening(const Actor& me, const Trace& t, Line& l) const {
    if (t.src == Trace::Own && (t.whom == me.e.id || t.whom < 0)) {
        const int id = pastOf({Stim(t.what), t.valence, t.weight, int16_t(t.who), t.day()});
        if (id < 0) return false;
        l = {Move::Past, id, id < X::LostFriend && id % 3 == 0 ? t.who : -1};
        return true;
    }
    const int k = theirsOf(t);
    if (k < 0 || t.whom < 0 || t.whom == me.e.id) return false;
    l = {Move::Theirs, k * 2 + (t.src == Trace::Told), t.whom};
    return true;
}
// Something worth telling at length. Returns the entry, or -1.
int Stage::story(const Actor& me, const Actor& you, Line& l) {
    const Annals& n = me.e.mind.annals;
    for (int k = 0; k < 4; k++) {
        const int near = k == 0 ? int(me.e.mind.spot()) : -1;
        const int i = n.recall(now(), near, k == 1 ? you.e.id : -2, 0, me.e.mind.why, 34 + 40 * me.e.mind.trait[PRIDE]);
        if (i < 0) continue;
        const Trace& t = n.log[size_t(i)];
        if (t.who == you.e.id || t.whom == you.e.id) continue;                  // the other one was there
        if (!opening(me, t, l) || !sayable(me, l)) continue;
        if (l.move == Move::Past && l.about < 0 && l.arg < X::LostFriend && l.arg % 3 == 0) continue;
        bool told = false;
        for (uint32_t h : me.recounted) told |= h == t.at * 31u + t.what;
        if (told) continue;
        return i;
    }
    return -1;
}
// The listener takes in what has been said so far, no more.
void Stage::handOn(Convo& c, Actor& by, Actor& to) {
    Trace t = c.telling;
    t.from = by.e.id, t.recalls = 0;
    if (t.whom < 0 && t.src == Trace::Own) t.whom = by.e.id;
    if (!(c.facts & 1)) t.place = Trace::DARK;
    if (!(c.facts & 2)) t.end = Trace::DARK;
    if (!(c.facts & 8)) t.who = -1;
    const Relation& r = to.e.mind.relation(by.e.id);
    const float faith = sat(0.35f + 0.45f * r.like + 0.35f * r.bond + 0.3f * to.e.mind.trait[TRUSTING]);
    const size_t had = to.e.mind.annals.log.size();
    to.e.mind.annals.learn(t, faith * (0.55f + 0.3f * to.e.mind.trait[MEMORY]), appraisal(Stim(t.what)).cue);
    if (to.e.mind.annals.log.size() > had) handed++;
}

// A warning taken to heart.
void Stage::beware(Actor& a, int of, float faith) {
    namespace L = says::Lesson;
    Mind& m = a.e.mind;
    static const int8_t CUE[] = {C_HAND, C_SCISSORS, C_PRESS, C_KNIFE, C_FLY, C_DARK, -1, -1, C_CRUMB, -1, -1, C_GUN};
    if (const int c = CUE[of]; c >= 0 && c != C_CRUMB) { float& x = m.assoc[size_t(c)][O_PAIN]; x = std::max(x, x + 0.18f * faith * (0.5f + m.trait[LEARNING]) * (1 - x)); }
    if (of == L::Hand) m.belief[B_HAND_CRUEL] = sat(m.belief[B_HAND_CRUEL] + 0.05f * faith);
    lessons++;
}
// The turns of telling. teller: the one whose memory it is.
void Stage::recount(Convo& c, Actor& me, Actor& you, const Line& l, float warm) {
    Mind& m = me.e.mind;
    auto put = [&](Move k, int arg = 0, int about = -1) { c.put({k, arg, about}); };
    const Trace& t = c.telling;
    const bool mine = c.teller == me.e.id, good = t.valence > 0;
    enum { PLACE = 1, END = 2, FELT = 4 };
    auto more = [&] {                                              // the listener wants to know the rest, in no fixed order
        int ask[3], n = 0;
        if (!(c.facts & END)) ask[n++] = 0;
        if (!(c.facts & FELT)) ask[n++] = 1;
        if (!(c.asked & 1)) ask[n++] = 2;
        if (!n || (c.turns > c.budget + 7) || me.e.mind.why.range(0, 1) > 0.66f + 0.30f * m.trait[CURIOUS] + 0.2f * warm + 0.002f * float(t.weight - 128)) return false;
        const int k = ask[me.e.mind.why.turn(n)];
        if (k == 0) put(Move::AskThen); else if (k == 1) put(Move::AskFelt); else put(Move::AskPast, says::AskPast::When), c.asked |= 1;
        return true;
    };
    auto feelFor = [&] {
        if (good) put(warm > -0.05f ? Move::Care : Move::Scorn, says::State::Great);
        else if (t.what == S_FRIEND_DEAD || t.what == S_SEE_DEATH) put(Move::Care, says::State::Grief);
        else put(Move::Aizuchi, says::Aizuchi::Sorrow), c.carry = true;
    };
    switch (l.move) {
        case Move::Past: case Move::Theirs: {
            const int k = m.annals.find(t, 900);
            if (k >= 0 && m.annals.log[size_t(k)].src != Trace::Own && !(m.annals.log[size_t(k)].src == Trace::Told && m.annals.log[size_t(k)].from == you.e.id)) { put(Move::SameHere, m.annals.log[size_t(k)].src == Trace::Saw ? says::SameHere::Saw : says::SameHere::Heard), c.carry = true, c.facts |= END; break; }
            if (l.move == Move::Theirs && t.src == Trace::Told && m.trait[TOUCHY] + 0.3f * me.e.mind.why.normal() > 0.75f) { put(Move::AskSource), c.asked |= 2; break; }
            const int like = m.annals.recall(now(), -1, -2, t.what, m.why, 30);
            if (like >= 0 && m.annals.log[size_t(like)].src == Trace::Own && me.e.mind.why.due(0.45f)) { put(Move::SameHere, says::SameHere::Me); if (me.e.mind.why.due(0.5f)) more(); break; }
            if (me.e.mind.why.due(0.4f)) put(Move::Aizuchi, good ? says::Aizuchi::Listen : says::Aizuchi::Wow);
            if (!more() && !c.n) feelFor();
            break;
        }
        case Move::AskSource: put(Move::Source, says::Source::Heard); break;
        case Move::AskPast: put(Move::When, day - t.day() <= 0 ? me.e.mind.why.due(0.3f) ? says::When::Now : says::When::Today : day - t.day() < 8 ? says::When::Before : says::When::Old); if (!(c.facts & PLACE) && t.place != Trace::DARK && me.e.mind.why.due(0.7f)) put(Move::PastAt, (t.place & 31) % int(says::ARGS[int(Move::PastAt)])); break;
        case Move::AskThen: {
            const int e = endOf(me, t);
            if (e < 0) { put(Move::DontKnow, says::DontKnow::What); break; }
            put(Move::PastEnd, e);
            const int w = lessonOf(t);
            if (w >= 0 && me.e.mind.why.due(0.45f + 0.5f * m.trait[CLEVER])) put(Move::Lesson, w);
            else if (!(c.facts & FELT) && me.e.mind.why.due(0.45f + 0.45f * m.trait[DRAMA])) put(Move::PastFelt, feltOf(t));
            break;
        }
        case Move::AskFelt:
            if (m.trait[PRIDE] > 0.7f && warm < 0.1f && !good) { put(Move::WontTell, says::WontTell::Ask); break; }
            put(Move::PastFelt, feltOf(t));
            if (!(c.facts & PLACE) && t.place != Trace::DARK && me.e.mind.why.due(0.6f)) put(Move::PastAt, (t.place & 31) % int(says::ARGS[int(Move::PastAt)]));
            break;
        case Move::PastAt: case Move::PastFelt: case Move::When: if (mine) {                    // warmed up, it goes on by itself
                if (l.move != Move::PastFelt && !(c.facts & FELT) && me.e.mind.why.due(0.35f + 0.4f * m.trait[DRAMA])) put(Move::PastFelt, feltOf(t));
                else if (const int e = c.facts & END ? -1 : endOf(me, t); e >= 0 && me.e.mind.why.due(0.5f + 0.3f * m.trait[SOCIAL])) put(Move::PastEnd, e);
                else c.carry = true;
                break;
            }
            if (me.e.mind.why.due(0.35f)) put(Move::Aizuchi, good ? says::Aizuchi::Listen : says::Aizuchi::Sorrow);
            if (!more() && !c.n) feelFor();
            break;
        case Move::PastEnd: if (!((l.arg == says::PastEnd::Grudge || me.e.mind.why.due(0.45f)) && more())) feelFor(); break;
        case Move::Lesson: put(Move::Taught); break;
        case Move::Taught: put(Move::Aizuchi, says::Aizuchi::Yes), c.carry = true; break;
        case Move::SameHere:
            if (l.arg == says::SameHere::Me) { put(Move::Aizuchi, good ? says::Aizuchi::Yes : says::Aizuchi::Sorrow); if (mine && !(c.facts & END)) { if (const int e = endOf(me, t); e >= 0) put(Move::PastEnd, e); } else c.carry = true; }
            else put(Move::Aizuchi, says::Aizuchi::Yes), c.carry = true;
            break;
        default: put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true;
    }
    (void)you;
}

// ------------------------------------------------------------------------------------------------- all day long
bool Stage::saying(Actor& a, Move k, int arg, float force, Fx& fx, int to) {
    if (k >= Move::Count || arg < 0 || arg >= int(says::ARGS[int(k)])) { misread_++; return false; }          // there is no such line
    if (a.speaking > 0.1f || (a.held && k == Move::Box)) return false;
    // somebody else has the word: it says it as soon as there is a gap, if that is not too long
    if (!hasFloor(a, force > 0.6f ? 2 : 1)) {
        if (std::none_of(replies_.begin(), replies_.end(), [&](const Repartee& r) { return r.who == a.e.id; })) replies_.push_back({0.5f, a.e.id, to, {k, arg}, 3, force});
        return false;
    }
    if (!mouth(a, to, force, 1)) return false;
    a.said = Topic::Count, a.sound = Voice::None, a.rank = force > 0.6f ? 2 : 1, a.breath = 0;
    if (!pronounce(a, {k, arg}, 0.40f + 0.65f * force, fx, to >= 0 ? find(to) : nullptr)) return false;
    uttered[size_t(k)]++;
    return true;
}
// A memory comes back by itself. What it was decides how it looks, what the hands do, and whether it has to get away from here.
void Stage::flashback(Actor& a, int i, Fx& fx) {
    Mind& m = a.e.mind;
    Trace& t = m.annals.log[size_t(i)];
    if (t.recalls < 250) t.recalls++;
    const float w = float(t.weight) / 255, v = float(t.valence) / 100;
    const int cue = appraisal(Stim(t.what)).cue;
    const float scar = cue >= 0 ? m.annals.scar[size_t(cue)] : 0;
    // it is on its mind again: conversation, plans and dreams draw on that
    if (t.src == Trace::Own || t.src == Trace::Saw) m.memory[size_t(m.memoryAt++) % m.memory.size()] = {Stim(t.what), t.valence, uint8_t(std::min<int>(t.weight, 200)), int16_t(t.who), t.day()};
    if (t.who >= 0) { Relation& r = m.relation(t.who); r.like = clampf(r.like + 0.05f * w * v, -1, 1); if (v < -0.3f) r.fear = sat(r.fear + 0.04f * w * m.trait[COWARD]); }
    musings[v > 0 ? 0 : scar > 0.35f ? 2 : 1]++;
    using enum Mien;
    auto wear = [&](std::initializer_list<Mien> k, float secs) { a.wear = *(k.begin() + a.e.mind.why.turn(int(k.size()))), a.wearT = secs; };
    auto hands = [&](std::initializer_list<Act> k, vec3 at, float secs) { if (a.e.hands() && a.order.left <= 0.05f) act(a, *(k.begin() + a.e.mind.why.turn(int(k.size()))), at, 0.8f, secs); };
    const Actor* o = t.who >= 0 && t.who != a.e.id ? find(t.who) : t.whom >= 0 && t.whom != a.e.id ? find(t.whom) : nullptr;
    const vec3 far = o && !o->hidden ? restToWorld(*o, {0, 55, 8}) : shoulder(a) + a.g.r2 * 0.2f + a.g.r0 * a.e.mind.why.range(-0.1f, 0.1f) + vec3{0, 0.03f, 0};
    a.regard = far, a.regardT = a.e.mind.why.pause(1.2f, 2.8f);
    if (v > 0) {
        m.add(JOY, 0.10f * w), m.add(HOPE, 0.06f * w), m.emo[SADNESS] *= 0.95f;
        if (o && o->e.dead) wear({Forlorn, Tender, Sad}, 3), m.add(SADNESS, 0.12f * w);
        else wear({Tender, Smile, Relieved, Hopeful}, 2.6f);
        t.what == S_STROKE ? hands({Act::StrokeHead, Act::HandOnChest, Act::HugSelf}, restToWorld(a, {0, 62, 6}), 1.8f) : hands({Act::HandOnChest, Act::ChinRub, Act::Sway, Act::Steeple, Act::HandsBehind}, far, 1.8f);
        return;
    }
    const float grip = w * (0.45f + 0.8f * scar) * (1.15f - 0.6f * m.trait[RESILIENT]);
    m.phys[CORTISOL] = sat(m.phys[CORTISOL] + 0.10f * grip);
    switch (feltOf(t)) {
        case F_::Angry: m.add(ANGER, 0.22f * grip), wear({Grudge, Glare, Annoyed}, 2.5f), hands({Act::Fists, Act::CrackFists, Act::ShakeFist, Act::Crossed}, far, 1.6f); break;
        case F_::Ashamed: m.add(SHAME, 0.22f * grip), wear({Mortified, Bashful}, 2.5f), hands({Act::Facepalm, Act::HideBody, Act::NapeCover, Act::DragCheeks}, far, 1.8f); break;
        case F_::Sad: case F_::Numb: m.add(SADNESS, 0.20f * grip), wear({Hollow, Forlorn, Sad, Weeping}, 3), hands({Act::HandsLap, Act::HugSelf, Act::WipeTears, Act::HeadInHands}, far, 2.4f); break;
        case F_::Hurt: m.add(DISTRESS, 0.15f * grip), wear({Wince, Grimace, Uneasy}, 2), hands({Act::RubSpot, Act::PressWound, Act::RubArm}, restToWorld(a, sorest(a)), 2); break;
        default: m.add(FEAR, 0.30f * grip), wear({Dread, Uneasy, Shivering, Wary}, 2.6f), hands({Act::HugSelf, Act::WringHands, Act::BiteFingers, Act::CoverEars, Act::PeekFingers}, far, 2.2f);
    }
    // an old wound of the soul tears open: for a moment it is there again
    if (scar > 0.35f && grip > 0.38f) {
        m.phys[ADRENALINE] = sat(m.phys[ADRENALINE] + 0.35f * grip), m.phys[TREMOR] = sat(m.phys[TREMOR] + 0.4f * grip), m.add(PANIC, 0.35f * grip * scar);
        namespace D = says::Dread;
        wear({Terror, Horror, Frozen, Dread}, 3.2f);
        saying(a, Move::Dread, scar > 0.75f && m.emo[PANIC] > 0.5f ? D::Break : grip > 0.6f ? D::Rising : m.trait[BRAVADO] > 0.6f ? D::Uneasy : D::Frozen, 0.35f + 0.4f * grip, fx);
        if (!a.held && corners(a) && a.place != AT_BOX && (site != FACTORY || a.place == AT_LOOSE)) a.will.drop(), a.think = 0.05f;      // away from here
    } else if (m.trait[TALKATIVE] > 0.55f && a.e.mind.why.due(0.25f) && a.speaking <= 0.1f) saying(a, Move::PastFelt, feltOf(t), 0.18f, fx);
}
// The word for the place it stands on itself, in the order of Move::PastAt.
int Stage::whereIs(const Actor& a) const {
    namespace W = says::PastAt;
    const vec3 f = foot(a);
    if (a.place == AT_BOX || a.place == AT_TRAY) return W::Box;
    if (a.place == AT_TABLE) return W::Table;
    if (a.place == AT_BELT) return W::Belt;
    if (a.place == AT_PRESS) return W::Press;
    const int k = placeName(f, a.e.id);
    return k > 0 ? k : int(W::There);
}
void Stage::lifelong(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    if ((a.spotT -= dt) <= 0) a.spotT = 0.7f, a.spotNow = uint8_t(site * 32 + std::clamp(whereIs(a), 0, 31));
    if (a.e.dead || m.phys[AWAKE] < 0.2f || m.out() || a.dying > 0 || a.talking >= 0) return;
    if ((a.museT -= dt) > 0) return;
    a.museT = a.e.mind.why.pause(2.0f, 5.0f);
    const Annals& n = m.annals;
    if (n.log.empty()) return;
    // what is there to remind it
    int who = -2, place = -1;
    float pull = 0;
    for (auto& up : actors) {
        if (up.get() == &a || up->hidden) continue;
        const float d = length(shoulder(*up) - shoulder(a));
        if (d > 0.22f) continue;
        const Regard* r = n.of(up->e.id);
        if (const float s = r ? sat(0.5f * (r->good + r->bad)) * (1 - d / 0.25f) : 0; s > pull) pull = s, who = up->e.id;
    }
    const float here = n.dread[size_t(a.spotNow >> 5 & 3)][a.spotNow & 31], nice = n.home[size_t(a.spotNow >> 5 & 3)][a.spotNow & 31];
    if (const float s = sat(0.35f * std::max(here, nice)); s > pull || (who != -2 && a.e.mind.why.due(0.35f * s))) pull = s, who = -2, place = a.spotNow;
    int what = 0;
    if (handSeen_ && n.scar[C_HAND] > 0.3f && length(handAt_ - shoulder(a)) < 0.25f && a.e.mind.why.due(n.scar[C_HAND])) pull = std::max(pull, n.scar[C_HAND]), who = -1, place = -1;
    if (a.e.mind.why.range(0, 1) > 0.10f + 0.5f * pull * (0.5f + 0.7f * m.trait[MEMORY]) + 0.15f * m.emo[LONELY] + 0.10f * m.emo[BOREDOM]) return;
    if (m.arousal() > 0.75f && pull < 0.6f) return;
    if (const int i = n.recall(now(), place, who, what, a.e.mind.why, 60); i >= 0) flashback(a, i, fx);
}
