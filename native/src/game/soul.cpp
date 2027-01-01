// One heart for each of them (heart.h): where what it feels comes from, what follows from it, and what two of them owe each other.
//
// Everything somebody shows, says and does passes one of the gates in here, so that a worried face cannot come with a gloating
// sentence, and nobody bandages a moment later whom he has just beaten: that takes time, regret and a word of apology first.
#include "game/stage.h"

using namespace mind;
using namespace will;
using heart::Feel;
using heart::Sort;


void Stage::heartbeat(Actor& a, float dt) {
    if (a.e.dead) return;
    Mind& m = a.e.mind;
    heart::Heart& h = a.heart;
    auto T = [&](Trait t) { return m.trait[t]; };
    auto E = [&](Emo k) { return m.show(k); };
    h.held += dt;
    if ((h.look -= dt) <= 0) {                                    // whose trouble is it, too?
        h.look = 0.3f, h.worry = h.glee = 0, h.whom = h.prey = -1;
        for (const Glimpse& g : a.regard_) {                       // as far as it has seen or heard of it
            if (g.who < 0 || g.dead || lived_ - g.at > 12) continue;
            const float n = g.plight() * std::min(1.f, 1.6f * g.sure) * (1 - 0.6f * std::min(length(g.where - shoulder(a)), 0.45f) / 0.45f);
            if (n < 0.12f) continue;
            const Relation* r = m.knows(g.who);
            const float like = r ? r->like : 0, tie = r ? r->bond : 0;
            const float care = 0.55f * T(EMPATHY) + 0.7f * tie + 0.4f * std::max(like, 0.f) + (r && r->kin ? 0.4f : 0.f) - 0.8f * std::max(-like, 0.f) - 0.35f * T(SELFISH) - 0.3f * T(CRUEL);
            if (n * care > h.worry) h.worry = n * care, h.whom = g.who;
            if (const float x = n * (0.9f * std::max(-like - 0.3f, 0.f) + 0.7f * std::max(T(CRUEL) - 0.55f, 0.f) - 0.4f * T(EMPATHY)); x > h.glee) h.glee = x, h.prey = g.who;
        }
    }
    std::array<float, heart::FEELS> s{};
    auto at = [&](Feel f) -> float& { return s[size_t(f)]; };
    float rue = 0;
    int whose = -1;
    float cross = 0;
    int foe = -1;
    for (const Relation& r : m.relations) {
        if (r.harm > 0.05f && !r.sorry && r.rue > rue) rue = r.rue, whose = r.id;
        if (r.ire > cross) cross = r.ire, foe = r.id;
    }
    const float joy = std::max({E(JOY), 0.8f * E(RELIEF), 0.6f * m.high});
    at(Feel::Calm) = 0.24f;
    at(Feel::Glad) = joy;
    at(Feel::Proud) = 0.85f * E(SWAGGER);
    at(Feel::Playful) = 0.9f * joy * (0.45f + 0.8f * T(HUMOUR));
    at(Feel::Worried) = 1.15f * h.worry;
    at(Feel::Afraid) = std::max({E(FEAR), 1.1f * E(PANIC), 0.7f * E(DISTRESS)});
    at(Feel::Pain) = 1.1f * m.painTotal() + (m.ordeal.rules() ? 0.6f : 0.12f * float(m.ordeal.tier() >= 2));
    at(Feel::Grief) = std::max({1.1f * E(GRIEF), 0.95f * E(SADNESS), 0.75f * m.emo[DESPAIR], 0.55f * m.phys[TEARS], 0.6f * E(LONELY)});
    at(Feel::Angry) = std::max({E(ANGER), 1.15f * E(RAGE), 0.6f * E(DISGUST)});
    at(Feel::Spite) = std::max({0.85f * E(CONTEMPT), h.glee, 0.5f * E(ENVY)});
    at(Feel::Ashamed) = E(SHAME);
    at(Feel::Sorry) = std::max(rue, 0.8f * a.guilt * T(EMPATHY));
    at(Feel::Numb) = std::max(m.emo[DESPAIR] * m.emo[DESPAIR], m.traffic.flow() == Flow::Dissociated || m.traffic.flow() == Flow::Frozen ? 0.85f : 0.f);
    at(Feel::Curious) = 0.75f * E(INTEREST);
    at(Feel::Tired) = 0.9f * std::max(m.phys[FATIGUE], m.phys[SLEEPDEBT]) - 0.22f;
    at(Feel::Eager) = std::max(0.75f * E(CRAVING), 0.5f * E(HOPE));
    if (h.whom >= 0 && h.worry < 0.25f) at(Feel::Tender) = h.worry + 0.15f;
    if (a.talking >= 0 || (a.will.busy && a.will.now.who >= 0)) {
        const int id = a.talking >= 0 ? a.talking : a.will.now.who;
        if (const Relation* r = m.knows(id)) at(Feel::Tender) = std::max(at(Feel::Tender), 0.55f * std::max(r->like, 0.f) * (0.4f + T(EMPATHY)) + 0.35f * r->bond);
    }
    // What is before its eyes counts for more than what is not: anger is at somebody, and beside another it is only half there. Nothing is
    // added that is not in it already, and what it is doing adds nothing at all (REQUIREMENTS 587).
    if (const int id = a.talking >= 0 ? a.talking : a.will.busy && a.regardT > 0 ? a.will.now.who : -1; id >= 0) {
        const Relation* r = m.knows(id);
        const float mine = r ? sat(r->ire / std::max(std::max(m.emo[ANGER], m.emo[RAGE]), 0.1f)) : 0;
        at(Feel::Angry) *= 0.80f + 0.30f * mine, at(Feel::Spite) *= h.prey == id ? 1.1f : 0.85f, at(Feel::Sorry) *= whose == id ? 1.15f : 0.8f;
        at(Feel::Worried) *= h.whom == id ? 1.12f : 0.85f;
    }
    for (float& x : s) x = clampf(x, 0, 1.2f);
    h.score = s;
    int top = 0;
    for (int i = 1; i < heart::FEELS; i++) if (s[size_t(i)] > s[size_t(top)]) top = i;
    const float now = s[size_t(h.feel)];
    const float gap = s[size_t(top)] - now;
    if (Feel(top) != h.feel && gap > 0.10f && (h.held > 1.2f || gap > 0.32f)) h.feel = Feel(top), h.held = 0;
    h.power = sat(s[size_t(h.feel)]);
    // about whom: the one it is angry with or afraid of, not simply whoever it has to do with
    const int beside = a.talking >= 0 ? a.talking : a.will.busy ? a.will.now.who : -1;
    switch (h.feel) {
        case Feel::Worried: h.about = h.whom; break;
        case Feel::Sorry: h.about = whose; break;
        case Feel::Spite: h.about = h.prey >= 0 ? h.prey : beside; break;
        case Feel::Angry: h.about = cross > 0.25f * std::max(m.emo[ANGER], m.emo[RAGE]) ? foe : -1; break;
        case Feel::Afraid: { const Relation* r = beside >= 0 ? m.knows(beside) : nullptr; h.about = r && r->fear > 0.2f ? beside : -1; break; }
        default: h.about = beside;
    }
}

// Can it say or show something that comes out of these feelings? Only while there really is one of them in it, and strongly enough beside
// what rules it now. That changes nothing about what it feels: nobody turns angry because an angry word would fit.
bool Stage::moved(const Actor& a, heart::Mask m) const {
    const heart::Heart& h = a.heart;
    if (h.allows(m) || m == heart::ANY) return true;
    for (int i = 0; i < heart::FEELS; i++)
        if (m & heart::one(Feel(i)) && !heart::clash(Feel(i), h.feel) && h.score[size_t(i)] >= std::max(0.62f * h.power, 0.12f)) return true;
    return false;
}

// Kind words for somebody it has just hurt, or scorn for somebody it has just looked after: neither comes over its lips.
bool Stage::decent(const Actor& a, int to, bool kind) const {
    const Relation* r = a.e.mind.knows(to);
    if (!r) return true;
    return kind ? !(r->harm > 0.12f && r->tHarm < 25 && !r->sorry) : !(r->help > 0.15f && r->tHelp < 30 && r->tHurt > r->tHelp);
}
bool Stage::decent(const Actor& a, const Actor& to, const Line& l) const {
    if (l.topic != Topic::Count) {
        const heart::Speech s = heart::sense(l.topic).speech;
        if (s == heart::Speech::Insult || s == heart::Speech::Mock || s == heart::Speech::Threat) return decent(a, to.e.id, false);
        return s != heart::Speech::Comfort || decent(a, to.e.id, true);
    }
    if (l.move == Move::Scorn || l.move == Move::Tease) return decent(a, to.e.id, false);
    return l.move != Move::Care || decent(a, to.e.id, true);
}
heart::Mask Stage::under(const Actor& a, Deed d) const {
    // in the middle of a conversation the words are asked one by one whether they fit; one can talk in pain, in fear and in anger
    if (a.talking >= 0 && (d == D_CHAT || d == D_GREET || d == D_RUMOUR)) return heart::ANY & ~heart::one(Feel::Numb);
    if (a.will.busy && a.will.now.deed == d && a.will.now.who < 0 && (d == D_DRESS || d == D_LICKWOUND || d == D_CHECKUP || d == D_PUTTY)) return heart::ANY;      // its own wounds: with whatever face
    if (d == D_SERVER && a.e.mind.hunger > 3) return heart::ANY & ~heart::one(Feel::Afraid) & (a.e.mind.painTotal() > 0.7f ? ~heart::one(Feel::Pain) : heart::ANY);      // the hungry eat, in grief too, and limp there
    return heart::deed(d);
}
// What would make it ashamed of itself, or would be too much to ask of it, seeing what has been between the two: 0 nothing .. 1 and more,
// it would have to be beside itself. That is weighed against how much it wants it (Will::pull); only what makes no sense at all is ruled out.
float Stage::qualms(const Actor& a, Deed d, int who) const {
    const Mind& m = a.e.mind;
    if (who < 0) return 0;
    const Sort k = heart::sort(d);
    // so hungry that nobody matters any more, except those who are everything to it
    if (famished(a) > 0.9f && bond(a, who) < 0.5f && (k == Sort::Help || k == Sort::Talk || k == Sort::Fun)) return 0.7f;
    const Actor* o = find(who);
    const Relation* r = m.knows(who);
    if (d == D_SORRY) return !r || r->harm < 0.04f || (r->tHarm > 6 && r->rue > 0.25f) || a.guilt > 0.6f ? 0 : 9.f;       // there is nothing it is sorry for
    if ((d == D_DRESS || d == D_LICKWOUND) && a.rag >= 0 && a.ragOf == who) return 9;                                      // with the cloth it took from that very one
    if (o && o->bind == 3 && d != D_FREE && d != D_DRAG && (k == Sort::Help || k == Sort::Talk || k == Sort::Fun || k == Sort::Take)) return 9;      // something has it in its jaws: first that has to be got off it
    if (!r || !o) return 0;
    const Glimpse* g = a.regards(who);                                                  // as it looks from here
    const bool last = g && o->dying > 0, bad = g && g->plight() > 0.42f;
    const float soft = m.trait[EMPATHY], hard = 1 - 0.7f * m.trait[CRUEL];
    // it is this very one it is angry with, or afraid of, just now
    const float against = a.heart.about == who && heart::one(a.heart.feel) & heart::of(Feel::Angry, Feel::Spite, Feel::Afraid) ? 0.9f * sat(0.4f + a.heart.power) : 0.f;
    switch (k) {
        case Sort::Help:
            // whom I hurt I can only help when I am sorry, have said so, and some time has gone by
            if (r->harm > 0.12f && r->tHarm < 25 + 60 * r->harm && !(r->sorry && r->rue > 0.45f && r->tHarm > 8) && !(last && soft > 0.45f && r->rue > 0.3f)) return 1.2f;
            // and who hurt me, when that is forgiven, or he dies
            if (r->hurt > 0.18f && !r->eased && r->tHurt < 150 && !(last && soft > 0.6f)) return 0.7f + 0.5f * m.trait[GRUDGE];
            return last ? 0.f : 1.25f * against * (bad ? 1 - 0.5f * soft : 1.f);      // a good heart helps all the same when it is bad
        case Sort::Harm: {
            float q = 0;
            if (r->bond > 0.35f && r->tHurt > 15) q = std::max(q, 1.6f * r->bond);
            if (const float life = m.annals.history(who); life > 0.3f && r->tHurt > 15) q = std::max(q, 1.1f * life);      // he has been good to it all its life
            if (r->sorry && r->tHarm < 180) q = std::max(q, 0.9f);                                             // I have only just asked its pardon
            if (r->tHelp < 45 && r->tHurt > r->tHelp) q = std::max(q, 1.0f);                                  // I have just been looking after it
            if (r->tHelped < 90 && r->tHurt > r->tHelped) q = std::max(q, 1.0f - 0.8f * m.scum());            // it has just looked after me
            if (bad && !(callous(a) || r->like < -0.6f || a.vow == who || r->tHurt < 20 || (d == D_SKIN && famished(a) > 1.1f))) q = std::max(q, 1.1f);      // one does not hit somebody who is down
            if (a.heart.about == who && heart::one(a.heart.feel) & heart::of(Feel::Sorry, Feel::Tender, Feel::Worried)) q = std::max(q, 0.6f + 0.5f * sat(a.heart.power));      // it is this very one its heart goes out to
            return q * hard;
        }
        case Sort::Take:
            if (r->bond > 0.35f || (r->tHelp < 60 && r->help > 0.1f) || (r->tHelped < 120 && r->helped > 0.1f && m.scum() < 0.7f)) return std::max(1.0f, 1.6f * r->bond) * hard;
            return !bad || callous(a) || famished(a) > 1.1f ? 0 : 0.9f;
        case Sort::Talk: case Sort::Fun:
            return (r->tHarm < 35 && r->harm > 0.1f && !r->sorry) || (r->tHurt < 45 && r->hurt > 0.1f && !r->eased) ? 0.8f : against;
        default: return 0;
    }
}
// Would it have anything to do with that at all?
bool Stage::consent(const Actor& a, Deed d, int who) const {
    if (d == D_RECLAIM && !a.dear.gone) return false;               // it has it back
    return qualms(a, d, who) < 0.65f;
}

// What was done to it, and by whom, is written down on both sides.
void Stage::ledger(Actor& a, mind::Stim s, float x, int source) {
    if (source < 0 || source == a.e.id || x < 0.05f) return;
    Actor* by = find(source);
    if (!by) return;
    float ill = 0, good = 0;
    switch (s) {
        case S_PUNCHED: ill = 0.35f * x; break;
        case S_PUSHED: if (by->will.busy && heart::sort(by->will.now.deed) != Sort::Harm && heart::sort(by->will.now.deed) != Sort::Take && by->will.now.who != a.e.id) return;      // they have run into each other: nobody meant it
                       ill = 0.15f * x; break;
        case S_STABBED: case S_SHOT: case S_EYE_LOST: ill = 0.9f * x; break;
        case S_TEAR: case S_CUT: case S_KNIFE_CUT: case S_PART_LOST: ill = 0.8f * x; break;
        case S_ROBBED: case S_BURGLED: case S_GIFT_TAKEN: case S_MIKAN_LOST: case S_BALE_LOST: ill = 0.35f * x; break;
        case S_SLEEVE_OFF: case S_HUMILIATED: case S_BETRAYED: ill = 0.6f * x; break;
        case S_MOCKED: if (const Relation* r = by->e.mind.knows(a.e.id); r && r->bond > 0.35f && x < 0.3f) return;          // banter between friends
                       ill = 0.12f * x; break;
        case S_HELD_FAST: ill = 0.2f * x; break;
        case S_HELPED: case S_NURSED: case S_DRESSED_WOUND: good = 0.5f * x; break;
        case S_COMFORTED: case S_CONSOLED: case S_HUGGED: case S_CALMED: good = 0.25f * x; break;
        case S_RESCUED: good = 0.9f * x; break;
        case S_PAID: if (a.will.busy && heart::sort(a.will.now.deed) == Sort::Take && a.will.now.who == source) return;      // it helped itself
                     good = 0.15f * x; break;
        default: return;
    }
    misjudged(a, source, ill > 0 ? (s == S_ROBBED || s == S_BURGLED || s == S_GIFT_TAKEN || s == S_MIKAN_LOST || s == S_BALE_LOST ? Reads::Rob : Reads::Harm) : Reads::Help, std::max(ill, good));
    Relation& mine = a.e.mind.relation(source);
    if (ill > 0) mine.hurt = sat(mine.hurt + ill), mine.tHurt = 0, mine.eased = false;
    if (good > 0) mine.helped = sat(mine.helped + good), mine.tHelped = 0;
    Relation& his = by->e.mind.relation(a.e.id);
    if ((s == S_CALMED || s == S_PAID) && his.harm > 0.12f && his.tHarm < 25) { his.sorry = true; return; }      // making peace, or paying for it: that is how one makes up for something
    if (ill > 0) {
        if (his.tHurt > 20) his.rue = 0;                          // in a fight both hit: that is not what one is sorry for first
        his.harm = sat(his.harm + ill), his.tHarm = 0, his.sorry = false, his.eased = false;
        const bool fends = a.will.busy && a.will.now.who == source && (heart::sort(a.will.now.deed) == Sort::Harm || heart::sort(a.will.now.deed) == Sort::Take);      // it is being gone for just now
        if (s != S_BETRAYED && !fends && consentSlip(*by, his)) discrepancy(), slippage = "hurts (" + std::to_string(int(s)) + ") whom it has just cared for: " + std::string(will::name(by->will.now.deed)) + " against " + will::name(a.will.now.deed);
    }
    if (good > 0) {
        if (his.harm > 0.12f && his.tHarm < 8 && !his.sorry && by->will.now.who == a.e.id) discrepancy(), slippage = "cares (" + std::to_string(int(s)) + ") for whom it has just hurt: " + std::string(will::name(by->will.now.deed)) + " for " + will::name(a.will.now.deed);
        his.help = sat(his.help + good), his.tHelp = 0;
    }
}
__attribute__((noinline)) void Stage::discrepancy() { slips.ledger++; }
bool Stage::consentSlip(const Actor&, const Relation& r) const { return r.tHelp < 10 && r.help > 0.15f && r.tHurt > 12; }

void Stage::amends(Actor& a, float dt) {
    Mind& m = a.e.mind;
    const float soft = std::max(m.trait[EMPATHY] - 0.22f, 0.f), hot = std::max(m.emo[ANGER], m.emo[RAGE]);
    for (Relation& r : m.relations) {
        r.ire *= std::exp(-dt / (18 + 110 * m.trait[GRUDGE] * m.trait[GRUDGE]));
        r.heat = std::max(0.f, r.heat - dt / 45);                 // it cools down again
        r.tHarm += dt, r.tHurt += dt, r.tHelp += dt, r.tHelped += dt;
        const float fade = dt / 900;
        r.harm = std::max(0.f, r.harm - fade), r.hurt = std::max(0.f, r.hurt - fade * (1.3f - m.trait[GRUDGE])), r.help = std::max(0.f, r.help - fade), r.helped = std::max(0.f, r.helped - 0.5f * fade);
        if (r.harm > 0.05f && !r.sorry) {
            // regret needs a cool head, some liking, and time: who hits because he was hit has less of it
            const float x = soft * (1 - hot) * (r.like > -0.4f ? 1.f : 0.35f) * (r.tHurt < r.tHarm + 6 && r.hurt > r.harm ? 0.3f : 1.f);
            r.rue = sat(r.rue + dt * 0.045f * x);
        } else r.rue = std::max(0.f, r.rue - dt / 120);
        if (r.hurt > 0.05f && !r.eased && r.tHurt > 4) {
            const Actor* o = find(r.id);
            const Relation* q = o ? o->e.mind.knows(a.e.id) : nullptr;
            if (q && q->sorry && hot < 0.35f && (m.trait[GRUDGE] < 0.62f || r.tHurt > 120)) r.eased = true, r.hurt *= 0.5f;
        }
    }
}

// ---- choosing among a few that would do: what fits the heart, what suits this one, and not what it has only just done
static uint32_t kindOf(int salt, int k) { return uint32_t(salt * 1009 + k) * 0x9E3779B1u; }
Act Stage::anyOf(const Actor& a, std::initializer_list<Act> l) const {
    Act best = *l.begin();
    float top = -9;
    for (Act k : l) {
        const uint32_t q = kindOf(7, int(k));
        const float s = (a.heart.allows(heart::hand(k)) ? 2.f : 0.f) + 0.6f * a.e.mind.why.lean(q) + 0.9f * a.e.mind.why.fresh(q);
        if (s > top) top = s, best = k;
    }
    a.e.mind.why.done(kindOf(7, int(best)));
    return best;
}
Mien Stage::anyOf(const Actor& a, std::initializer_list<Mien> l) const {
    Mien best = *l.begin();
    float top = -9;
    for (Mien k : l) {
        const uint32_t q = kindOf(11, int(k));
        const float s = (a.heart.allows(heart::face(k)) ? 2.f : 0.f) + 0.6f * a.e.mind.why.lean(q) + 0.5f * a.e.mind.why.fresh(q);
        if (s > top) top = s, best = k;
    }
    a.e.mind.why.done(kindOf(11, int(best)));
    return best;
}

// Does all of it agree? This only counts, for the tests: nothing is stopped, cut short or changed because of it (REQUIREMENTS 567-573). Two
// feelings at a time are no contradiction: what comes out of the second of them is counted by itself.
void Stage::discord(Actor& a, float dt) {
    if (a.e.dead || a.held || a.e.mind.out() || a.e.mind.phys[AWAKE] < 0.4f) { a.heart.slip = 0; return; }
    const heart::Heart& h = a.heart;
    const bool face = !h.allows(heart::face(a.a.mien));
    const bool hand = a.order.left > 0 && a.order.act != Act::Count && !h.allows(heart::hand(a.order.act));
    const bool deed = a.will.busy && h.power > 0.5f && !h.allows(under(a, a.will.now.deed));
    bool words = false;
    if (a.speaking > 0.3f && a.clip >= 0 && bank && bank->ready() && (*bank)[a.clip].kind == audio::SPOKEN) words = !h.allows(heart::mood(Topic((*bank)[a.clip].id), (*bank)[a.clip].odd).feel);
    a.heart.tongue = words ? a.heart.tongue + dt : 0;
    if (!(face || hand || deed || words)) { a.heart.slip = std::max(0.f, a.heart.slip - 2 * dt); return; }
    if ((a.heart.slip += dt) < 1.0f) return;
    a.heart.slip = -3;
    if (a.ways.hide > 0 && !words && !deed) { slips.mixed++; return; }      // it hides what it feels, or feels two things: that is meant
    auto second = [&](heart::Mask k) { for (int i = 0; i < heart::FEELS; i++) if (k & heart::one(Feel(i)) && h.score[size_t(i)] >= 0.6f * h.power && h.score[size_t(i)] > 0.12f) return true; return false; };
    if ((!face || second(heart::face(a.a.mien))) && (!hand || second(heart::hand(a.order.act))) && (!deed || second(under(a, a.will.now.deed))) && !words) { slips.mixed++; return; }
    // angry with one, and kind to another: that has its reason, and is counted by itself
    if (deed && !face && !hand && !words && a.will.now.who >= 0 && a.will.now.who != h.about && (heart::sort(a.will.now.deed) == heart::Sort::Help || heart::sort(a.will.now.deed) == heart::Sort::Talk || heart::sort(a.will.now.deed) == heart::Sort::Fun)) { slips.apart++; return; }
    slips.face += face, slips.hand += hand, slips.deed += deed, slips.words += words;
    slippage = std::string(heart::name(h.feel)) + (face ? " face " + std::to_string(int(a.a.mien)) : "") + (hand ? " hand " + std::to_string(int(a.order.act)) : "") + (deed ? std::string(" deed ") + will::name(a.will.now.deed) : "") + (words ? " words " + std::to_string((*bank)[a.clip].id) : "");
}
