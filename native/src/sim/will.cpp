#include "sim/will.h"

using namespace mind;

namespace will {
const char* name(Deed d) {
    static const char* N[] = {"rest", "look", "wander", "greet", "chat", "rumour", "insult", "mock", "shove", "fight", "bully", "skin", "rob",
                              "flee", "hide", "help", "comfort", "share", "eat", "seek", "hoard", "toll", "claim", "hold", "hire", "borrow",
                              "escape", "plot", "rally", "lick", "groom", "scrub", "sleep", "play", "hum", "sulk", "glare", "mourn", "swat", "eatfly",
                              "pick", "stab", "threat", "wall", "beg", "strike", "bolt", "knock", "trap", "nurse", "shield", "offer", "drag"};
    static_assert(sizeof(N) / sizeof(N[0]) == DEED_COUNT);
    return N[d];
}

float Will::pull(const Mind& m, const Offer& o) const {
    auto E = [&](Emo e) { return m.emo[e]; };
    auto T = [&](Trait t) { return m.trait[t]; };
    auto N = [&](Need n) { return m.need[n]; };
    const bool mask = m.quiet && !m.snapped;                    // keeps up appearances
    const float hate = std::max(-o.like, 0.f), fond = std::max(o.like, 0.f), awe = o.fear;
    const float fear = std::max(E(FEAR), E(PANIC)), hot = std::max(E(RAGE), 0.8f * E(ANGER)), dead = E(DESPAIR);
    const float cold = sat(1.1f - 1.3f * T(EMPATHY) - 0.35f * m.social);     // how little others matter
    const float strain = m.phys[CORTISOL];
    float s = 0;
    switch (o.deed) {
        case D_REST: s = 0.20f + 0.32f * N(N_REST) + 0.18f * T(LAZY) * (1 - m.arousal()) + 0.75f * dead * dead + 0.3f * m.phys[STIFFNESS]; break;
        case D_LOOK: s = 0.10f + 0.55f * E(INTEREST) + 0.12f * T(CURIOUS) + 0.45f * o.value - 0.3f * dead; break;
        case D_WANDER: s = 0.16f + 0.50f * E(BOREDOM) + 0.28f * N(N_NOVELTY) + 0.18f * T(VIGOUR) + 0.12f * T(CURIOUS) + 0.75f * o.value + 0.25f * N(N_PRIVACY) * o.value - 0.35f * m.phys[FATIGUE] - 0.25f * T(LAZY) - 0.5f * dead; break;
        case D_GREET: s = 0.20f + 0.30f * N(N_COMPANY) + 0.25f * T(POLITE) + 0.2f * T(SOCIAL) + 0.25f * fond + 0.15f * o.value - 0.6f * hate - 0.5f * fear; break;
        case D_CHAT: s = 0.10f + 0.50f * N(N_COMPANY) + 0.30f * T(TALKATIVE) + 0.35f * fond + 0.30f * E(BOREDOM) + 0.25f * m.social - 0.6f * hate - 0.5f * fear - 0.4f * hot; break;
        case D_RUMOUR: s = 0.02f + 0.40f * T(TALKATIVE) + 0.45f * o.value + 0.20f * T(DECEIT) + 0.15f * E(BOREDOM) - 0.4f * hate - 0.3f * fear; break;
        case D_INSULT: s = 0.65f * E(ANGER) + 0.30f * E(CONTEMPT) + 0.45f * hate + 0.15f * strain - 0.45f * T(POLITE) - 0.5f * awe - 0.3f * fond; break;
        case D_MOCK: s = 0.40f * E(CONTEMPT) + 0.20f * T(HUMOUR) + 0.35f * o.value + 0.18f * E(BOREDOM) + 0.20f * T(DOMINANT) * cold + 0.2f * hate - 0.35f * T(EMPATHY) - 0.6f * awe - 0.5f * fond - 0.3f * T(POLITE); break;
        case D_SHOVE: s = 0.50f * E(ANGER) + 0.25f * T(IMPULSE) * E(ANGER) + 0.35f * hate + 0.40f * o.value - 0.6f * awe - 0.4f * fond - 0.3f * T(PATIENT); break;
        case D_FIGHT: s = 0.95f * E(RAGE) + 0.55f * E(ANGER) + 0.45f * hate * (0.5f + T(GRUDGE)) + 0.35f * o.value + 0.15f * strain - 0.45f * E(FEAR) - 0.55f * awe * T(COWARD) - 0.5f * fond - 0.2f * T(PATIENT); break;
        case D_BULLY: s = 0.40f * strain + 0.35f * T(DOMINANT) + 0.25f * E(BOREDOM) + 0.25f * E(CONTEMPT) + 0.30f * o.value + 0.2f * hate - 0.75f * (1 - cold) - 0.4f * fond - 0.5f * E(FEAR); break;
        case D_SKIN: s = -0.12f + 0.70f * T(GREED) * o.value + 0.25f * T(SELFISH) + 0.25f * E(CRAVING) + 0.2f * hate - 0.95f * (1 - cold) - 0.5f * fond - 0.2f * T(CLEAN) * E(DISGUST); break;
        case D_ROB: s = 0.65f * T(GREED) * o.value + 0.25f * E(CRAVING) + 0.25f * E(ENVY) + 0.2f * hate - 0.35f * (1 - cold) - 0.45f * fond - 0.4f * awe; break;
        case D_FLEE: s = 0.55f * E(FEAR) + 0.80f * E(PANIC) + 0.75f * awe * o.value + 0.35f * o.value - 0.65f * E(RAGE) - 0.4f * T(STUBBORN) * E(ANGER) - 0.25f * T(BRAVADO); break;
        case D_HIDE: s = 0.60f * E(SHAME) * o.value + 0.40f * E(FEAR) + 0.45f * std::max(N(N_PRIVACY) - 0.35f, 0.f) + 0.15f * T(TOUCHY) - 0.35f * hot - 0.35f * T(BRAVADO) * o.value; break;
        case D_HELP: s = 0.75f * m.social + 0.75f * T(EMPATHY) + 0.40f * fond + 0.2f * o.value - 0.45f * T(SELFISH) - 0.6f * hate - 0.3f * T(LAZY); break;
        case D_COMFORT: s = 0.60f * m.social + 0.70f * T(EMPATHY) + 0.45f * fond + 0.2f * o.value - 0.40f * T(SELFISH) - 0.6f * hate; break;
        case D_SHARE: s = 0.45f * T(EMPATHY) + 0.60f * fond + 0.45f * m.social + 0.2f * o.value - 0.55f * T(GREED); break;
        case D_EAT: s = 0.46f + 0.50f * N(N_FOOD) + 0.50f * E(CRAVING) + 0.40f * T(GREED) * o.value + 0.16f * o.value - 0.40f * fear - 0.25f * dead; break;
        case D_SEEK: s = 0.05f + 0.80f * N(N_FOOD) + 0.40f * E(CRAVING) + 0.15f * o.value - 0.2f * T(LAZY) - 0.4f * dead; break;
        case D_HOARD: s = -0.28f + 0.50f * T(GREED) + 0.42f * T(DOMINANT) + 0.20f * T(SELFISH) - 0.35f * m.social - 0.3f * T(LAZY); break;
        case D_TOLL: s = 0.55f * T(GREED) + 0.35f * T(DOMINANT) + 0.25f * o.value - 0.4f * fond - 0.4f * awe; break;
        case D_CLAIM: s = 0.05f + 0.75f * N(N_PRIVACY) + 0.30f * T(DOMINANT) + 0.25f * E(ENVY) + 0.15f * T(GREED) - 0.4f * dead - 0.5f * awe; break;
        case D_HOLD: s = 0.22f + 0.40f * T(TOUCHY) + 0.25f * T(DOMINANT) + 0.20f * T(SELFISH) + 0.2f * o.value - 0.45f * E(BOREDOM); break;
        case D_HIRE: s = 0.55f * m.mood[FEAR] + 0.45f * T(COWARD) + 0.45f * m.belief[B_RIVALS] * E(FEAR) + 0.3f * o.value - 0.35f * T(GREED) - 0.3f * T(BRAVADO); break;
        case D_BORROW: s = 0.60f * N(N_FOOD) + 0.45f * E(CRAVING) + 0.15f * fond - 0.40f * T(PRIDE) - 0.5f * hate; break;
        case D_ESCAPE: s = 0.55f * N(N_FREEDOM) + 0.40f * m.belief[B_ESCAPE] + 0.25f * T(CURIOUS) + 0.30f * o.value + 0.25f * m.belief[B_HAND_CRUEL] - 0.45f * dead - 0.15f * T(COWARD); break;
        case D_PLOT: s = 0.45f * N(N_FREEDOM) + 0.25f * T(FOCUS) + 0.25f * m.belief[B_ESCAPE] + 0.2f * T(STUBBORN) - 0.20f * T(LAZY) - 0.6f * dead - 0.3f * fear; break;
        case D_RALLY: s = -0.10f + 0.40f * T(DOMINANT) + 0.30f * T(SOCIAL) + 0.55f * m.social + 0.30f * fond + 0.25f * T(GRUDGE) * m.belief[B_HAND_CRUEL] - 0.3f * hate - 0.4f * fear; break;
        case D_LICK: s = 0.35f * E(BOREDOM) + 0.30f * E(CRAVING) + 0.30f * m.phys[DEMENTIA] + 0.25f * N(N_FOOD) + 0.2f * dead - 0.42f * T(CLEAN) + 0.12f * T(OBSESSIVE); break;
        case D_GROOM: s = 0.55f * N(N_CLEAN) + 0.30f * T(VAIN) * o.value + 0.35f * E(DISGUST) * o.value - 0.2f * dead; break;
        case D_SCRUB: s = 0.60f * m.belief[B_CLEANING_SHIPS] + 0.45f * T(DUTIFUL) + 0.25f * T(CLEAN) * o.value - 0.35f * T(LAZY) - 0.4f * dead - 0.15f; break;
        case D_SLEEP: s = 0.80f * m.phys[FATIGUE] + 0.45f * m.phys[SLEEPDEBT] + 0.30f * T(LAZY) + 0.25f * dead + 0.3f * m.phys[STIFFNESS] - 0.7f * m.arousal() - 0.12f; break;
        case D_PLAY: s = 0.06f + 0.50f * E(BOREDOM) + 0.30f * N(N_NOVELTY) + 0.25f * T(HUMOUR) + 0.20f * E(JOY) + 0.18f * T(VIGOUR) + 0.2f * o.value - 0.6f * fear - 0.6f * dead - 0.3f * hot; break;
        case D_HUM: s = 0.30f * E(JOY) + 0.45f * m.quirk[Q_HUM] + 0.22f * E(BOREDOM) - 0.6f * fear - 0.4f * hot; break;
        case D_SULK: s = 0.45f * E(SADNESS) + 0.40f * E(ENVY) + 0.35f * E(LONELY) + 0.30f * E(ANGER) * (1 - T(IMPULSE)) + 0.2f * E(DESPAIR); break;
        case D_GLARE: s = 0.55f * T(GRUDGE) * m.belief[B_HAND_CRUEL] + 0.45f * E(ANGER) + 0.35f * E(RAGE) - 0.4f * T(COWARD) * fear - 0.4f * m.belief[B_HAND_KIND] - 0.12f; break;
        case D_MOURN: s = 0.85f * E(GRIEF) + 0.55f * fond + 0.30f * T(EMPATHY) + 0.22f * T(GREED) * o.value - 0.3f * T(SELFISH); break;
        case D_SWAT: s = 0.55f + 0.55f * E(ANGER) + 0.35f * E(DISGUST) + 0.25f * T(TEMPER) - 0.9f * dead; break;
        case D_EATFLY: s = -0.10f + 0.75f * hot + 0.30f * E(CRAVING) + 0.15f * E(BOREDOM) + 0.15f * dead - 0.35f * T(CLEAN); break;
        case D_PICK: s = 0.28f * T(CURIOUS) + 0.40f * T(GREED) + 0.30f * T(DOMINANT) + 0.35f * m.mood[FEAR] + 0.35f * hot + 0.25f * o.value - 0.15f; break;
        case D_STAB: s = 0.75f * E(RAGE) + 0.40f * E(ANGER) + 0.65f * hate * (0.4f + T(GRUDGE)) + 0.25f * T(DOMINANT) * cold + 0.2f * o.value - 0.90f * (1 - cold) - 0.5f * fond - 0.25f; break;
        case D_THREAT: s = 0.35f * T(DOMINANT) + 0.35f * T(GREED) * o.value + 0.30f * E(ANGER) + 0.20f * T(BRAVADO) + 0.3f * hate - 0.45f * (1 - cold) - 0.4f * fond; break;
        case D_WALL: s = 0.85f * E(RAGE) + 0.45f * E(ANGER) + 0.2f * strain - 0.30f - 0.3f * dead; break;
        case D_BEG: s = 0.60f * E(FEAR) + 0.45f * T(COWARD) * E(FEAR) + 0.3f * o.value - 0.6f * hot - 0.35f * T(PRIDE) - 0.4f * dead; break;
        case D_STRIKE: s = 0.80f * E(RAGE) + 0.45f * E(ANGER) * T(BRAVADO) + 0.3f * T(GRUDGE) * m.belief[B_HAND_CRUEL] - 0.75f * E(FEAR) * T(COWARD) - 0.2f; break;
        // run for it, or stand it and be shipped: hope against fear
        case D_BOLT: s = 0.42f * E(FEAR) + 0.85f * E(PANIC) + 0.55f * m.belief[B_HAND_CRUEL] + 0.25f * T(IMPULSE) + 0.30f * T(STUBBORN) * N(N_FREEDOM) + 0.8f * (o.value - 0.3f) - 0.55f * dead - (0.22f + 0.40f * T(OPTIMIST)) * m.belief[B_SHIP] - 0.10f; break;
        case D_KNOCK: s = 0.40f * N(N_FREEDOM) + 0.35f * E(ANGER) + 0.35f * E(CRAVING) + 0.30f * T(LOUD) + 0.2f * E(BOREDOM) - 0.4f * fear - 0.35f * dead - 0.15f; break;
        case D_TRAP: s = 0.55f * hate * (0.5f + T(GRUDGE)) + 0.36f * T(DECEIT) + 0.32f * cold * T(SELFISH) + 0.34f * o.value + 0.30f * E(RAGE) + 0.22f * E(ENVY) + 0.10f * T(FOCUS) - 0.55f * fond - 0.70f * (1 - cold) - 0.30f * awe * T(COWARD) - 0.55f; break;
        case D_NURSE: s = 0.62f * T(EMPATHY) + 0.65f * m.social + 0.50f * fond + 0.50f * o.value - 0.45f * T(SELFISH) - 0.7f * hate - 0.25f * E(DISGUST) * T(CLEAN) - 0.35f * E(PANIC); break;
        case D_SHIELD: s = 0.60f * T(EMPATHY) + 0.55f * m.social + 0.60f * fond + 0.20f * T(DOMINANT) + 0.30f * o.value + 0.25f * E(ANGER) - 0.55f * T(COWARD) * fear - 0.45f * T(SELFISH) - 0.6f * hate - 0.04f; break;
        case D_OFFER: s = 0.60f * fear + 0.45f * T(SELFISH) + 0.25f * T(DECEIT) + 0.25f * o.value + 0.30f * hate - 0.65f * T(EMPATHY) - 0.5f * fond - 0.35f * dead - 0.45f; break;
        case D_DRAG: s = 0.55f * T(EMPATHY) + 0.50f * m.social + 0.60f * fond + 0.40f * o.value - 0.50f * T(SELFISH) - 0.6f * hate - 0.35f * E(PANIC) - 0.12f; break;
        default: break;
    }
    // ---- how fear takes it: no two alike
    if (fear > 0.12f || common > 0.1f) {
        const bool away = o.deed == D_FLEE || o.deed == D_BOLT || o.deed == D_ESCAPE || o.deed == D_HIDE;
        const bool still = o.deed == D_REST || o.deed == D_SULK;
        const bool good = o.deed == D_SHIELD || o.deed == D_NURSE || o.deed == D_DRAG || o.deed == D_HELP || o.deed == D_COMFORT;
        const bool foul = o.deed == D_FIGHT || o.deed == D_BULLY || o.deed == D_SKIN || o.deed == D_ROB || o.deed == D_MOCK || o.deed == D_INSULT || o.deed == D_SHOVE || o.deed == D_TRAP;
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
        static const Deed RUDE[] = {D_INSULT, D_MOCK, D_SHOVE, D_BULLY, D_SKIN, D_ROB, D_HOARD, D_TOLL, D_STAB, D_THREAT, D_STRIKE, D_KNOCK, D_TRAP, D_OFFER};
        for (Deed r : RUDE) if (o.deed == r) s -= 0.55f * T(POLITE);
        if (o.deed == D_FIGHT) s -= 0.30f * T(POLITE);
    }
    // Chances as it sees them: braggarts overrate themselves, cowards do the reverse.
    float odds = sat(o.odds + 0.40f * (T(BRAVADO) - 0.5f) - 0.30f * (T(COWARD) - 0.5f) + 0.25f * E(RAGE));
    s += 0.45f * (odds - 0.6f) * (o.odds < 0.999f ? 1.f : 0.f);
    s -= o.risk * (0.25f + 0.6f * T(COWARD)) * (1 - 0.7f * E(RAGE)) * (1.2f - odds);
    s -= o.far * (0.5f + 0.7f * T(LAZY) + 0.8f * m.phys[FATIGUE]) * 0.55f;
    size_t d = size_t(o.deed);
    s *= 1 + 0.40f * luck[d];
    s *= 1 - 0.72f * tired[d];
    return std::isfinite(s) ? s : 0;
}

bool Will::decide(const Mind& m, const std::vector<Offer>& offers, float dt, Rng& rng) {
    std::array<float, DEED_COUNT> top{};
    std::array<int, DEED_COUNT> which;
    which.fill(-1);
    const float noise = 0.03f + 0.10f * m.trait[IMPULSE] + 0.08f * m.phys[DEMENTIA];
    nerve = m.nerve(), common = m.common();
    for (size_t i = 0; i < offers.size(); i++) {
        size_t d = size_t(offers[i].deed);
        float s = pull(m, offers[i]) + noise * rng.normal() * 0.6f;
        if (which[d] < 0 || s > top[d]) top[d] = s, which[d] = int(i);
    }
    // Wishes gather force and leak away again.
    const float quick = 0.9f + 2.2f * m.trait[IMPULSE] + 3.5f * m.arousal();
    for (size_t d = 0; d < DEED_COUNT; d++) urge[d] = approach(urge[d], which[d] >= 0 ? std::max(top[d], 0.f) : 0.f, quick, dt);
    size_t best = 0;
    for (size_t d = 1; d < DEED_COUNT; d++)
        if (which[d] >= 0 && urge[d] > urge[best]) best = d;
    if (which[best] < 0) return false;
    const float ripe = 0.17f + 0.10f * m.trait[PATIENT];            // below that nothing stirs it
    if (urge[best] < ripe) return false;
    if (busy) {
        // It does not drop what it is doing for a trifle; the longer it takes, the easier it is distracted.
        float hold = pull(m, now) + 0.22f + 0.16f * m.trait[FOCUS] - 0.012f * t;
        if (size_t(now.deed) == best || urge[best] < hold) return false;
    }
    begin(offers[size_t(which[best])]);
    urge[best] *= 0.45f;
    return true;
}

void Will::finish(Mind& m, float outcome) {
    size_t d = size_t(now.deed);
    outcome = clampf(outcome, -1, 1);
    float learn = (0.10f + 0.22f * m.trait[LEARNING]) * (1 - 0.6f * m.phys[DEMENTIA]);
    luck[d] = clampf(luck[d] + learn * (outcome - luck[d]), -1, 1);
    tired[d] = sat(tired[d] + (outcome > 0 ? 0.30f : 0.42f) * (1.25f - 0.8f * m.trait[OBSESSIVE]));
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
void Will::tick(float dt) {
    clock += dt;
    if (busy) t += dt;
    for (size_t d = 0; d < DEED_COUNT; d++) tired[d] = std::max(0.f, tired[d] - dt / 95.f);
    if (busy) tired[size_t(now.deed)] = sat(tired[size_t(now.deed)] + dt / 70.f);
}
void Will::night() {
    drop();
    for (float& x : tired) x *= 0.2f;
    for (float& x : luck) x *= 0.96f;
    urge.fill(0);
}
}  // namespace will
