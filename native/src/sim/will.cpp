#include "sim/will.h"

#include <algorithm>

using namespace mind;

namespace will {
const char* name(Deed d) {
    static const char* N[] = {"rest", "look", "wander", "greet", "chat", "rumour", "insult", "mock", "shove", "fight", "bully", "skin", "rob",
                              "flee", "hide", "help", "comfort", "share", "eat", "seek", "hoard", "toll", "claim", "hold", "hire", "borrow",
                              "escape", "plot", "rally", "lick", "groom", "scrub", "sleep", "play", "hum", "sulk", "glare", "mourn", "swat", "eatfly",
                              "pick", "stab", "threat", "wall", "beg", "strike", "bolt", "knock", "trap", "nurse", "shield", "offer", "drag",
                              "stroll", "explore", "patrol", "strut", "pant", "checkup", "lickwound", "dress", "sob", "tellon",
                              "mediate", "command", "negotiate", "retreat", "watch", "sorry",
                              "stake", "stash", "burgle", "striprob", "loot", "gouge", "humiliate", "free", "appeal", "board",
                              "hug", "adventure", "attend", "check", "haul", "vow", "console", "putty",
                              "shoot", "craft", "invent", "asklead", "teach", "warn", "seekhand", "bale", "nest", "feast", "pee", "holdarm", "hauloff", "quarrel", "grapple",
                              "dig", "slip", "web", "swindle", "body", "make", "court", "return", "warm", "cherish", "reclaim", "keep", "defend", "server", "journey", "council", "beghome", "fend", "raid", "save", "ask", "eye", "keepoff", "call", "go"};
    static_assert(sizeof(N) / sizeof(N[0]) == DEED_COUNT);
    return N[d];
}
Stance stanceOf(Deed d) {
    switch (d) {
        case D_INSULT: case D_MOCK: case D_SHOVE: case D_FIGHT: case D_BULLY: case D_SKIN: case D_ROB: case D_TOLL: case D_GLARE: case D_SWAT: case D_STAB: case D_THREAT: case D_WALL: case D_STRIKE: case D_KNOCK: case D_TRAP:
        case D_SHIELD: case D_STRIPROB: case D_GOUGE: case D_HUMILIATE: case D_SHOOT: case D_VOW: case D_HOLDARM: case D_HAULOFF: case D_QUARREL: case D_GRAPPLE: case D_RECLAIM: case D_DEFEND: case D_FEND: case D_RAID: return Stance::Hostile;
        case D_FLEE: case D_HIDE: case D_BOLT: case D_RETREAT: case D_WARN: return Stance::Scared;
        case D_BEG: case D_OFFER: case D_ASKLEAD: case D_BEGHOME: return Stance::Pleading;
        case D_CHECKUP: case D_LICKWOUND: return Stance::Hurt;
        case D_SOB: case D_MOURN: case D_CHECK: case D_HAUL: case D_ATTEND: case D_SULK: case D_KEEP: return Stance::Sad;
        case D_HELP: case D_COMFORT: case D_SHARE: case D_NURSE: case D_DRAG: case D_GREET: case D_SORRY: case D_HUG: case D_CONSOLE: case D_TEACH: case D_FREE: case D_SEEKHAND: case D_SAVE: case D_ASK: return Stance::Warm;
        case D_STRUT: case D_COMMAND: case D_RALLY: case D_CLAIM: case D_STAKE: case D_LOOT: return Stance::Proud;
        case D_PLAY: case D_HUM: case D_APPEAL: case D_BOARD: case D_NEST: case D_FEAST: case D_WARM: case D_CHERISH: return Stance::Joyful;
        case D_PANT: case D_DRESS: case D_PUTTY: case D_CRAFT: case D_INVENT: case D_STASH: case D_BURGLE: case D_EAT: case D_BALE: case D_PEE: case D_SERVER: return Stance::Busy;
        case D_MEDIATE: case D_NEGOTIATE: case D_TELLON: case D_PATROL: case D_CHAT: case D_RUMOUR: case D_STROLL: case D_EXPLORE: case D_ADVENTURE: case D_JOURNEY: case D_COUNCIL: case D_CALL: return Stance::Calm;
        case D_DIG: case D_MAKE: case D_WEB: return Stance::Busy;
        case D_SWINDLE: return Stance::Calm;
        case D_SLIP: return Stance::Scared;
        default: return Stance::Count;
    }
}

float Skill::expects(Deed d, int who, uint8_t place, uint8_t how) const {
    float sum = 0, w = 0;
    for (const Lesson& l : all) {
        if (l.deed != d) continue;
        float k;
        if (l.who >= 0) k = l.who == who ? 2.4f : 0;                              // with this very one
        else if (l.how) k = (l.how & how) == l.how ? 1.1f : 0;
        else if (l.place != mind::Trace::DARK) k = l.place == place ? 1.0f : 0;
        else k = 1.0f;
        if (k <= 0) continue;
        k *= float(l.n) / (float(l.n) + 1.6f);
        sum += k * l.win, w += k;
    }
    return w > 0 ? sum / (w + 0.35f) : 0;
}
int Skill::tried(Deed d, int who) const {
    for (const Lesson& l : all) if (l.deed == d && l.who == who && l.place == mind::Trace::DARK && !l.how) return l.n;
    return 0;
}
void Skill::put(uint8_t d, int who, uint8_t place, uint8_t how, float win, float rate, uint32_t now) {
    Lesson* e = nullptr;
    for (Lesson& l : all) if (l.deed == d && l.who == who && l.place == place && l.how == how) { e = &l; break; }
    if (!e) {
        if (all.size() >= MOST) {                                  // the oldest of what it has seldom done goes
            auto weight = [&](const Lesson& l) { return float(l.n) * 1200 + float(l.at); };
            *std::min_element(all.begin(), all.end(), [&](const Lesson& x, const Lesson& y) { return weight(x) < weight(y); }) = Lesson{};
            for (Lesson& l : all) if (l.deed == 255) { e = &l; break; }
        } else all.push_back({}), e = &all.back();
        *e = {d, place, how, 0, who, 0, now};
    }
    const float k = std::max(rate, 0.8f / float(e->n + 1));
    e->win = clampf(e->win + std::min(k, 1.f) * (win - e->win), -1, 1), e->n = uint8_t(std::min(int(e->n) + 1, 250)), e->at = now;
}
void Skill::note(Deed d, int who, uint8_t place, uint8_t how, float win, float rate, uint32_t now) {
    put(uint8_t(d), -1, mind::Trace::DARK, 0, win, rate, now);
    if (who >= 0) put(uint8_t(d), who, mind::Trace::DARK, 0, win, 1.5f * rate, now);
    if (place != mind::Trace::DARK) put(uint8_t(d), -1, place, 0, win, rate, now);
    for (uint8_t b = 1; b <= Strong; b = uint8_t(b << 1)) if (how & b) put(uint8_t(d), -1, mind::Trace::DARK, b, win, rate, now);
}

const char* name(Mark k) {
    static const char* N[] = {"dreams", "wavers", "pays", "sly", "excuses", "leaks", "mixed", "fussy", "vents", "tests", "fame", "twofaced", "regrets", "silent", "habits"};
    static_assert(sizeof(N) / sizeof(N[0]) == MARKS);
    return N[int(k)];
}
void marks(const Mind& m, std::array<float, MARKS>& out) {
    auto T = [&](Trait t) { return m.trait[t]; };
    float hurt = 0, good = 0, bad = 0;
    for (float x : m.annals.scar) hurt = std::max(hurt, x);
    for (const mind::Regard& r : m.annals.regard) good = std::max(good, r.balance()), bad = std::max(bad, -r.balance());
    std::array<float, MARKS> k{};
    auto set = [&](Mark w, float x) { k[size_t(w)] = x; };
    set(Mark::Dreams, 0.35f * T(CURIOUS) + 0.30f * T(OBSESSIVE) + 0.20f * T(STUBBORN) + 0.25f * T(OPTIMIST) + 0.15f * hurt);
    set(Mark::Wavers, 0.45f * (1 - T(IMPULSE)) + 0.25f * T(COWARD) + 0.25f * T(POLITE) + 0.10f * T(CLEVER));
    set(Mark::Pays, 0.40f * T(STUBBORN) + 0.35f * T(PRIDE) + 0.25f * T(LOYAL));
    set(Mark::Sly, 0.55f * T(DECEIT) + 0.35f * T(CLEVER) + 0.10f * T(PATIENT));
    set(Mark::Excuses, 0.50f * T(PRIDE) + 0.30f * T(DECEIT) + 0.20f * T(VAIN) + 0.05f);
    set(Mark::Leaks, 0.45f * T(DRAMA) + 0.30f * T(IMPULSE) + 0.25f * T(POLITE));
    set(Mark::Mixed, 0.40f * T(EMPATHY) + 0.30f * T(TOUCHY) + 0.30f * T(TEARFUL) + 0.10f * bad);
    set(Mark::Fussy, 0.60f * T(OBSESSIVE) + 0.25f * T(CLEAN) + 0.15f * T(SUPERSTITIOUS));
    set(Mark::Vents, 0.50f * T(TEMPER) + 0.25f * T(IMPULSE) + 0.25f * (1 - T(PATIENT)));
    set(Mark::Tests, 0.40f * T(HUMOUR) + 0.35f * T(CURIOUS) + 0.25f * (1 - T(TRUSTING)));
    set(Mark::Fame, 0.50f * T(VAIN) + 0.30f * T(PRIDE) + 0.20f * T(SOCIAL));
    set(Mark::TwoFaced, 0.45f * T(COWARD) + 0.35f * T(DOMINANT) + 0.25f * T(DECEIT));
    set(Mark::Regrets, 0.45f * T(EMPATHY) + 0.30f * T(MEMORY) + 0.20f * T(LOYAL) + 0.15f * hurt);
    set(Mark::Silent, 0.50f * (1 - T(TALKATIVE)) + 0.30f * T(LOYAL) + 0.20f * T(PATIENT) + 0.05f * good);
    set(Mark::Habits, 0.45f * T(SOCIAL) + 0.30f * T(HUMOUR) + 0.25f * T(LOYAL) + 0.05f * good);
    std::array<int, MARKS> order;
    for (int i = 0; i < MARKS; i++) order[size_t(i)] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return k[size_t(a)] > k[size_t(b)] || (k[size_t(a)] == k[size_t(b)] && a < b); });
    const int most = 2 + int(T(DRAMA) > 0.40f) + int(T(DRAMA) > 0.68f);
    for (int i = 0; i < MARKS; i++) {
        const float x = k[size_t(order[size_t(i)])];
        out[size_t(order[size_t(i)])] = i < most ? sat(0.62f + 0.5f * x) : x > 0.62f ? 0.22f : x > 0.45f ? 0.10f : 0.f;
    }
}

float Will::pull(const Mind& m, const Offer& o, Want* why, float* gain) const {
    auto E = [&](Emo e) { return m.emo[e]; };
    auto T = [&](Trait t) { return m.trait[t]; };
    const bool mask = m.quiet && !m.snapped;                    // keeps up appearances
    const float fear = wants.fear, dead = wants.dead, value = clampf(o.value, -0.6f, 1.6f);
    const Nature& n = traits(o.deed);
    // ---- what it is good for
    float good = 0, most = 0;
    Want top = Want::Count;
    auto add = [&](Want w, float x) { good += x; if (x > most) most = x, top = w; };
    for (const Nature::Good& g : n.good) if (g.care != Want::Count) add(g.care, (g.some + g.more * value) * wants.of(g.care, m, o));
    if (o.word > 0) add(Want::Word, o.word * (0.35f + 0.65f * wants.much[size_t(Want::Word)]));
    if (o.wish > 0) good += o.wish, most = std::max(most, o.wish);
    if (why) *why = top;
    if (gain) *gain = most;
    // it has gone well or badly before
    const bool light = top == Want::Count || (top >= Want::Standing && top <= Want::Place) || (top >= Want::Know && top <= Want::Quiet) || top == Want::Cheer || top == Want::Rest || top == Want::Clean || top == Want::Company;
    float s = (n.base > 0 && light ? n.base * wants.ease : n.base) + good * (good > 0 ? 1 + 0.45f * o.past : 1.f);
    // ---- what stands against it
    for (int b = 0; b < BARS; b++) if (n.bar[size_t(b)] > 0) s -= n.bar[size_t(b)] * wants.bar(Bar(b), m, o);
    // ---- how fear takes it: no two alike
    if (fear > 0.12f || common > 0.1f) {
        const bool away = o.deed == D_KEEPOFF || o.deed == D_FLEE || o.deed == D_BOLT || o.deed == D_ESCAPE || o.deed == D_HIDE || o.deed == D_RETREAT;
        const bool still = o.deed == D_REST || o.deed == D_SULK || o.deed == D_SOB;
        const bool good = o.deed == D_SHIELD || o.deed == D_NURSE || o.deed == D_DRAG || o.deed == D_HELP || o.deed == D_COMFORT || o.deed == D_FREE || o.deed == D_DRESS || o.deed == D_MEDIATE || o.deed == D_ATTEND || o.deed == D_CONSOLE || o.deed == D_ASK || o.deed == D_CALL;
        const bool foul = o.deed == D_STRIPROB || o.deed == D_GOUGE || o.deed == D_HUMILIATE || o.deed == D_BURGLE || o.deed == D_SHOOT || o.deed == D_FIGHT || o.deed == D_BULLY || o.deed == D_SKIN || o.deed == D_ROB || o.deed == D_MOCK || o.deed == D_INSULT || o.deed == D_SHOVE || o.deed == D_TRAP;
        switch (nerve) {
            case Mind::Nerve::Run: s += away ? (o.deed == D_BOLT ? 0.26f : 0.42f) * fear : still ? -0.4f * fear : 0.f; break;
            case Mind::Nerve::Freeze: s += still ? 0.75f * fear : -0.65f * fear; break;
            case Mind::Nerve::GiveUp: s += still ? 0.65f * fear + 0.35f * dead : -(0.55f * fear + 0.45f * dead); break;
            case Mind::Nerve::Stand: s += good ? 0.42f * fear + 0.26f : away || o.deed == D_BEG || o.deed == D_OFFER ? -0.38f * fear : 0.f; break;
            case Mind::Nerve::Offer: s += o.deed == D_OFFER ? 0.40f * fear : o.deed == D_TRAP ? 0.20f * fear : 0.f; break;
        }
        // before the one enemy they all have, the quarrels among themselves shrink
        s += good ? 0.42f * common : foul ? -0.38f * common : 0.f;
    }
    if (mask) {                                     // the well-mannered swallow it
        static const Deed RUDE[] = {D_INSULT, D_MOCK, D_SHOVE, D_BULLY, D_SKIN, D_ROB, D_HOARD, D_TOLL, D_STAB, D_THREAT, D_STRIKE, D_KNOCK, D_TRAP, D_OFFER, D_BURGLE, D_STRIPROB, D_LOOT, D_GOUGE, D_HUMILIATE, D_SHOOT, D_STRUT};
        for (Deed r : RUDE) if (o.deed == r) s -= 0.55f * T(POLITE);
        if (o.deed == D_FIGHT) s -= 0.30f * T(POLITE);
    }
    // Chances as it sees them: braggarts overrate themselves, cowards do the reverse.
    float odds = sat(o.odds + 0.40f * (T(BRAVADO) - 0.5f) - 0.30f * (T(COWARD) - 0.5f) + 0.25f * E(RAGE));
    s += 0.45f * (odds - 0.6f) * (o.odds < 0.999f ? 1.f : 0.f);
    s -= o.risk * (0.25f + 0.6f * T(COWARD)) * (1 - 0.7f * E(RAGE)) * (1.2f - odds);
    s -= o.far * (0.5f + 0.7f * T(LAZY) + 0.8f * m.phys[FATIGUE]) * 0.55f;
    const size_t d = size_t(o.deed);
    const float dull = light ? wants.ease : urgent(o.deed) ? 0.f : 0.35f;
    const float worn = often[d] * (o.deed == D_CHAT ? 0.55f : 1.f);                 // there is always something else to talk about
    s += dull * (0.36f * (0.5f + 0.5f * T(CURIOUS)) * (1 - worn) - 0.42f * (1.1f - T(OBSESSIVE)) * worn);
    s *= 1 - 0.72f * tired[d];
    s -= sated(o.deed) * smooth(0.25f, 0.95f, tired[d]);
    s += 0.22f * o.react;                          // how he will take it
    s -= o.veto;
    return std::isfinite(s) ? s : 0;
}

// Touching, wandering about and swatting are over and done with once done; hunger, danger and wounds are not.
float Will::sated(Deed d) {
    switch (d) {
        case D_HUG: case D_ATTEND: return 0.95f;
        case D_CHECKUP: return 0.70f;
        case D_ADVENTURE: case D_SULK: case D_WANDER: case D_SWAT: case D_STAKE: case D_COURT: case D_RALLY: case D_COMMAND: return 0.45f;
        case D_EAT: return 0.25f;
        case D_FLEE: case D_NURSE: case D_DRESS: case D_SHIELD: case D_DRAG: case D_FREE: case D_REST: case D_SLEEP: case D_BOLT: case D_ESCAPE: case D_PEE: case D_SLIP: case D_RECLAIM: case D_DEFEND: case D_KEEP: case D_JOURNEY: case D_COUNCIL: case D_BEGHOME: case D_FEND: case D_RAID: case D_SAVE: return 0;
        default: return 0.30f;
    }
}
// Danger, wounds and somebody in need cannot wait until something else is done.
bool Will::urgent(Deed d) {
    switch (d) {
        case D_FLEE: case D_HIDE: case D_BOLT: case D_RETREAT: case D_FEND: case D_SHIELD: case D_DRAG: case D_BEG: case D_STRIKE: case D_DEFEND: case D_SWAT: case D_SOB: case D_PEE: case D_WARN: case D_RAID: case D_SAVE: case D_SLIP: case D_GRAPPLE:
        case D_BEGHOME: case D_RECLAIM: case D_CHECK: case D_ATTEND: return true;
        default: return false;
    }
}
void Will::begin(const Offer& o) {
    const bool on = o.deed == kind && (o.who == kindWho || o.who < 0) && gap < 4;      // another round of the same
    now = o, busy = true, t = 0, step = 0, stuck = 0, nap = 0, sour = 0, leaves = met = false;
    if (!on) kind = o.deed, kindWho = o.who, since = 0;
    gap = 0;
}
bool Will::decide(const Mind& m, const std::vector<Offer>& offers, float dt) {
    std::array<float, DEED_COUNT> top{};
    std::array<int, DEED_COUNT> which;
    which.fill(-1);
    const float own = 0.02f + 0.07f * m.trait[IMPULSE] + 0.06f * m.phys[DEMENTIA];
    nerve = m.nerve(), common = m.common();
    for (size_t i = 0; i < offers.size(); i++) {
        const Offer& o = offers[i];
        const size_t d = size_t(o.deed);
        // its own leaning, which moves with its mood and with how it has gone
        float s = pull(m, o) + own * (m.why.lean(uint32_t(d) * 31u + uint32_t(o.who + 2) * 0x9E3779B1u + 3) - 0.5f);
        // one goes on with what one has been at, until one has had enough of it
        if (!busy && o.deed == kind && (o.who == kindWho || o.who < 0) && gap < 4 && s > 0.05f && since < span) s += 0.34f * (1 - since / span);
        if (which[d] < 0 || s > top[d]) top[d] = s, which[d] = int(i);
    }
    // Wishes gather force and leak away again.
    const float quick = 0.9f + 2.2f * m.trait[IMPULSE] + 3.5f * m.arousal();
    for (size_t d = 0; d < DEED_COUNT; d++) urge[d] = approach(urge[d], which[d] >= 0 ? std::max(top[d], 0.f) : 0.f, quick, dt);
    size_t best = DEED_COUNT, second = DEED_COUNT;
    for (size_t d = 0; d < DEED_COUNT; d++) if (which[d] >= 0) {
        if (best == DEED_COUNT || urge[d] > urge[best]) second = best, best = d;
        else if (second == DEED_COUNT || urge[d] > urge[second]) second = d;
    }
    if (best == DEED_COUNT) return false;
    const float ripe = 0.17f + 0.10f * m.trait[PATIENT];            // below that nothing stirs it
    bool rush = urgent(Deed(best));
    const Nature& at = traits(now.deed);
    if (busy) {
        const float have = pull(m, now);
        // It does not drop what it is doing for a trifle; the longer it has been at it, the easier it is distracted.
        const float hold = have + 0.20f + (now.meant ? 0.16f : 0.f) + 0.16f * m.trait[FOCUS] + 0.18f * (1 - since / std::max(span, 1.f)) + (now.deed == D_NEST ? 0.2f : 0.f);
        const float ahead = urge[best] - hold;
        // it no longer feels like it: the less it does, the sooner it leaves off, and for something it is only passing the time with it never has to
        // have been at it for a while first
        sour = have < (now.meant ? -0.15f : 0.03f) ? sour + dt * (1 + 6 * sat((0.03f - have) / 0.35f)) : std::max(0.f, sour - dt);      // even what it has set out to do, if everything speaks against it
        const bool enough = sour > 1.5f + 2.5f * m.trait[PATIENT] && (since > 0.6f * at.lo || wants.ease < 0.45f || have < -0.25f);
        if (size_t(now.deed) == best) return false;
        rush &= ahead > 0.10f;
        if (!rush) {
            if (urge[best] < ripe || ahead < 0) { if (enough) leaves = true; return false; }
            // what has been begun is first of all done for a while, and nobody walks off for the first better thing that comes to his mind
            if (since < at.lo && ahead < 0.38f && !enough) return false;
            // what it has set out to do is not given up for doing nothing in particular
            if (now.meant && !idle(now.deed) && idle(Deed(best)) && !enough) return false;
        }
    } else if (urge[best] < ripe) return false;
    const Offer was = now;
    const bool from = busy || gap < 3, later = busy && now.meant && lasting(now.deed);      // and what comes in between does not make it forget
    begin(offers[size_t(which[best])]);
    pull(m, now, &now.why, &now.gain);
    if (now.wish > 0.2f) now.meant = true;                          // it has thought about this one
    if (since <= 0) {
        // how long it will stay with it: as long as it is worth while to it, and as is its way
        const Nature& k = traits(now.deed);
        span = lerp(k.lo, k.hi, sat(0.15f + 0.45f * sat(urge[best]) + 0.30f * m.trait[PATIENT] + 0.25f * (m.trait[FOCUS] - 0.5f) + 0.25f * (m.why.lean(uint32_t(best) * 131u + 77) - 0.5f) - 0.35f * m.arousal()));
    }
    if (later) first(was), chain[0].meant = true, chainT = std::max(chainT, 60.f), waits = 1;
    // ---- from one thing to the next there is a breath; and when two things are worth the same to it, some of them cannot make up their minds
    torn = false, poise = 0;
    if (!rush && since <= 0) {
        if (from && was.deed != now.deed) poise = (0.25f + 0.5f * m.trait[PATIENT]) * (1 - 0.7f * m.arousal());
        if (second != DEED_COUNT && calm <= 0 && has(Mark::Wavers) > 0.5f && !idle(now.deed) && !urgent(Deed(second)) && now.why != Want::Well && urge[second] > 0.90f * urge[best] && offers[size_t(which[second])].deed != D_REST)
            torn = true, doubt = offers[size_t(which[second])], poise = 0.9f + 1.1f * has(Mark::Wavers) * (1 - m.trait[IMPULSE]), calm = 45, wavered++;
    }
    if (told) told(*this, m, offers);
    urge[best] *= 0.45f;
    return true;
}

void Will::finish(Mind& m, float outcome) {
    size_t d = size_t(now.deed);
    outcome = clampf(outcome, -1, 1);
    over = now.deed, overWas = outcome, overWho = now.who;
    wonder = now.sure > 0 ? clampf((outcome - now.guess) * now.sure, -1, 1) : 0.f;      // the less it was expected, the more there is to be learnt from it
    skill.note(now.deed, now.who, now.place, now.how, outcome, (0.10f + 0.22f * m.trait[LEARNING]) * (1 + 1.5f * std::fabs(wonder)) * (1 - 0.6f * m.phys[DEMENTIA]), m.now());
    // a round of it does not tire like the whole of it
    const float full = smooth(0.5f, 0.9f, sated(now.deed)), whole = outcome > 0 ? std::max(sat(since / std::max(span, 1.f)), full) : 1.f;
    tired[d] = sat(tired[d] + (outcome > 0 ? 0.30f * whole : 0.42f) * (1.25f - 0.8f * m.trait[OBSESSIVE]) + (outcome > 0 ? 0.55f * full : 0.f));
    if (outcome > -0.2f) often[d] = sat(often[d] + 0.26f + 0.24f * whole);
    done++;
    // What one does again and again, one becomes.
    auto bend = [&](Trait t, float to, float k) { m.trait[t] = clampf(lerp(m.trait[t], to, k * std::fabs(outcome)), 0.02f, 0.98f); };
    const float k = 0.012f + 0.02f * m.trait[LEARNING];
    if (outcome > 0) switch (now.deed) {
        case D_BULLY: case D_SKIN: case D_ROB: case D_STAB: case D_TRAP:
            bend(EMPATHY, 0, k), bend(DOMINANT, 1, k), bend(SELFISH, 1, k), bend(TEMPER, 0.9f, 0.5f * k);
            m.phys[CORTISOL] *= 0.86f;                              // it does feel better afterwards, which is the trouble
            break;
        case D_FIGHT: bend(DOMINANT, 1, 0.8f * k), bend(BRAVADO, 1, 0.8f * k), bend(COWARD, 0, 0.6f * k); break;
        case D_GOUGE: case D_HUMILIATE:
            bend(CRUEL, 1, 1.5f * k), bend(EMPATHY, 0, 1.4f * k), bend(DOMINANT, 1, k);
            m.phys[CORTISOL] *= 0.8f;
            break;
        case D_STRIPROB: case D_BURGLE: case D_LOOT: bend(SELFISH, 1, 0.8f * k), bend(GREED, 1, 0.5f * k), bend(DECEIT, 1, 0.5f * k); break;
        case D_MEDIATE: case D_NEGOTIATE: bend(CLEVER, 1, 0.6f * k), bend(PATIENT, 1, 0.5f * k), bend(SOCIAL, 1, 0.6f * k); break;
        case D_COMMAND: bend(DOMINANT, 1, 0.8f * k), bend(BRAVADO, 0.8f, 0.4f * k); break;
        case D_HUG: case D_ADVENTURE: case D_ATTEND: case D_CONSOLE: case D_TEACH: case D_FREE: bend(LOYAL, 1, 1.2f * k), bend(EMPATHY, 1, 0.7f * k), bend(SOCIAL, 1, 0.8f * k); break;
        case D_EXPLORE: bend(CURIOUS, 1, 0.4f * k), bend(CLEVER, 1, 0.25f * k), bend(COWARD, 0, 0.3f * k); break;
        case D_DRESS: case D_PUTTY: bend(CLEVER, 1, 0.3f * k); break;
        case D_HELP: case D_COMFORT: case D_SHARE: case D_NURSE: case D_DRAG: case D_SHIELD: bend(EMPATHY, 1, k), bend(SOCIAL, 1, k), bend(SELFISH, 0, 0.6f * k); break;
        case D_CHAT: case D_RALLY: case D_PLAY: bend(SOCIAL, 1, 0.4f * k), bend(TALKATIVE, 1, 0.3f * k); break;
        case D_SCRUB: bend(DUTIFUL, 1, 0.5f * k); break;
        case D_FLEE: case D_HIDE: bend(COWARD, 0.9f, 0.3f * k); break;
        default: break;
    } else switch (now.deed) {
        case D_FIGHT: case D_CLAIM: bend(COWARD, 1, 0.6f * k), bend(BRAVADO, 0, 0.6f * k), bend(GRUDGE, 1, 0.5f * k); break;
        case D_ESCAPE: case D_PLOT: bend(OPTIMIST, 0, 0.7f * k), bend(LAZY, 1, 0.4f * k); break;
        case D_BEG: bend(TRUSTING, 0, k); break;
        case D_CHAT: case D_GREET: bend(SOCIAL, 0, 0.4f * k); break;
        default: break;
    }
    drop();
}
bool Will::idle(Deed d) {
    switch (d) {
        case D_REST: case D_LOOK: case D_HUM: case D_SULK: case D_GLARE: case D_WANDER: case D_STROLL: case D_GROOM: case D_PATROL: case D_STAKE: case D_STASH: case D_PLAY: case D_STRUT: case D_HOARD: return true;
        default: return false;
    }
}
bool Will::lasting(Deed d) {
    switch (d) {
        case D_GO: case D_ASK: case D_EYE: case D_KEEPOFF: case D_CALL: case D_REST: case D_LOOK: case D_WANDER: case D_GREET: case D_CHAT: case D_RUMOUR: case D_INSULT: case D_MOCK: case D_SHOVE: case D_FLEE: case D_BOLT: case D_SULK: case D_GLARE: case D_STRUT: case D_PANT: case D_STROLL: case D_WATCH: case D_SOB: case D_SWAT:
            return false;                         // of the moment: gone with it
        default: return stanceOf(d) != Stance::Hostile;             // and nobody goes back to a blow it was kept from
    }
}
void Will::interrupt() {
    if (busy && lasting(now.deed)) {
        bool there = false;
        for (int i = 0; i < chained; i++) there |= chain[size_t(i)].deed == now.deed && chain[size_t(i)].who == now.who;
        if (!there) first(now), chain[0].meant = true;
        chainT = std::max(chainT, 60.f);
    }
    if (chained > 0) waits = 1;
    drop();
}
void Will::hold(float sec) {
    if (busy) interrupt();
    bound = std::max(bound, sec), waits = std::max(waits, sec);
}
void Will::tick(float dt) {
    bound = std::max(0.f, bound - dt);
    calm = std::max(0.f, calm - dt);
    if (busy) since += dt, gap = 0; else gap += dt;
    waits = std::max(0.f, waits - dt);
    if (chained > 0 && waits <= 0 && (chainT -= dt) <= 0) {          // it did not come to it: another time
        for (int i = 0; i < chained; i++) if (chain[size_t(i)].meant) put(chain[size_t(i)], 0);
        chained = 0;
    }
    if (busy) t += dt;
    for (size_t d = 0; d < DEED_COUNT; d++) tired[d] = std::max(0.f, tired[d] - dt / 95.f), often[d] = std::max(0.f, often[d] - dt / 620.f), could[d] = std::max(0.f, could[d] - dt / 400.f);
    if (busy) tired[size_t(now.deed)] = sat(tired[size_t(now.deed)] + dt / 70.f);
}
void Will::put(const Offer& o, uint32_t now) {
    if (idle(o.deed) || urgent(o.deed) || stanceOf(o.deed) == Stance::Hostile || o.deed == D_GO || o.deed == D_EAT || o.deed == D_JOURNEY || o.deed == D_COUNCIL) return;
    for (Errand& e : later) if (e.deed == uint8_t(o.deed) && e.who == o.who) { e.weight = std::max(e.weight, 0.5f); return; }
    if (later.size() >= 6) later.erase(std::min_element(later.begin(), later.end(), [](const Errand& x, const Errand& y) { return x.weight < y.weight; }));
    later.push_back({uint8_t(o.deed), 0, o.who, o.thing, now, sat(0.35f + 0.6f * std::max(o.word, o.wish))});
}
void Will::night() {
    made = false;
    for (int i = 0; i < chained; i++) if (chain[size_t(i)].meant) put(chain[size_t(i)], 0);
    drop(), chained = 0, bound = 0;
    for (float& x : tired) x *= 0.2f;
    for (float& x : often) x *= 0.4f;
    for (Lesson& l : skill.all) l.win *= 0.985f;                    // it fades, a little
    urge.fill(0);
}
}  // namespace will
