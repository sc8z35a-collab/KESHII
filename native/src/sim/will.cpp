#include "sim/will.h"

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
                              "dig", "slip", "web", "swindle", "body", "make", "court", "return", "warm", "cherish", "reclaim", "keep", "defend", "server", "journey", "council", "beghome", "fend", "raid", "save", "ask", "eye", "keepoff", "call"};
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

float aimed(Aim a, Deed d) {
    auto in = [&](std::initializer_list<Deed> l) { for (Deed k : l) if (k == d) return true; return false; };
    constexpr float K = 0.17f;
    switch (a) {
        case Aim::Explorer: return in({D_EYE, D_EXPLORE, D_ADVENTURE, D_STROLL, D_LOOK, D_WANDER, D_TEACH, D_PATROL}) ? K : in({D_REST, D_SULK}) ? -0.1f : 0;
        case Aim::Hoarder: return in({D_SEEK, D_HOARD, D_STASH, D_ROB, D_LOOT, D_TOLL, D_BURGLE, D_BALE, D_EAT}) ? K : in({D_SHARE}) ? -0.2f : 0;
        case Aim::Boss: return in({D_COMMAND, D_RALLY, D_CLAIM, D_PATROL, D_TOLL, D_STRUT, D_MEDIATE, D_STAKE, D_QUARREL}) ? K : in({D_ASKLEAD, D_BEG}) ? -0.2f : 0;
        case Aim::Carer: return in({D_HELP, D_COMFORT, D_NURSE, D_SHARE, D_HUG, D_CONSOLE, D_ATTEND, D_MEDIATE, D_CHECK, D_SHIELD, D_PUTTY, D_ASK, D_CALL}) ? K : in({D_MOCK, D_BULLY, D_ROB, D_QUARREL}) ? -0.2f : 0;
        case Aim::Escapist: return in({D_ESCAPE, D_PLOT, D_EXPLORE, D_KNOCK, D_INVENT, D_RALLY}) ? K : 0;
        case Aim::Homebody: return in({D_NEST, D_WARM, D_REST, D_SLEEP, D_CLAIM, D_HOLD, D_BALE, D_STASH, D_GROOM, D_HUM}) ? K : in({D_ADVENTURE, D_FIGHT, D_QUARREL}) ? -0.15f : 0;
        case Aim::Showoff: return in({D_STRUT, D_PLAY, D_APPEAL, D_HUM, D_MOCK, D_CHAT, D_STAKE}) ? K : 0;
        case Aim::Tinkerer: return in({D_CRAFT, D_INVENT, D_PICK, D_TEACH, D_PUTTY, D_EXPLORE}) ? K : 0;
        case Aim::Loner: return in({D_KEEPOFF, D_EYE, D_HIDE, D_STROLL, D_LOOK, D_CLAIM, D_REST, D_HUM, D_STASH}) ? K : in({D_CHAT, D_GREET, D_RALLY, D_HUG}) ? -0.15f : 0;
        case Aim::Prankster: return in({D_MOCK, D_SHOVE, D_BURGLE, D_PLAY, D_KNOCK, D_RUMOUR, D_STRIPROB}) ? 0.8f * K : 0;
        case Aim::Socialite: return in({D_CHAT, D_GREET, D_RUMOUR, D_HUG, D_PLAY, D_SHARE, D_FEAST, D_RALLY}) ? K : in({D_HIDE}) ? -0.15f : 0;
        case Aim::Avenger: return in({D_VOW, D_THREAT, D_TELLON, D_QUARREL, D_TRAP, D_PICK, D_GLARE, D_PLOT}) ? 0.7f * K : in({D_SORRY, D_NEGOTIATE}) ? -0.15f : 0;
        case Aim::Neat: return in({D_GROOM, D_SCRUB, D_SWAT, D_HAUL, D_DRESS, D_CHECKUP}) ? K : 0;
        default: return 0;
    }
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
    const float ire = E(ANGER) * o.sore, rage = E(RAGE) * o.sore;                  // anger is anger at somebody
    // what keeps one from taking things from somebody who cannot defend himself, or from laying hands on somebody who has done nothing
    const float scruple = sat(0.42f + 0.50f * T(EMPATHY) + 0.20f * T(POLITE) + 0.20f * T(DUTIFUL) + 0.15f * T(COWARD) - 0.80f * T(CRUEL) - 0.30f * T(DECEIT) - 0.30f * E(CRAVING) - 0.6f * m.starved() - 0.35f * hate - 0.55f * fear * (0.3f + 0.5f * T(SELFISH) + 0.4f * T(COWARD)));
    float s = 0;
    switch (o.deed) {
        case D_REST: s = 0.10f + 0.24f * N(N_REST) + 0.12f * T(LAZY) * (1 - m.arousal()) + 0.75f * dead * dead + 0.3f * m.phys[STIFFNESS]; break;
        case D_LOOK: s = 0.10f + 0.55f * E(INTEREST) + 0.12f * T(CURIOUS) + 0.45f * o.value - 0.3f * dead; break;
        case D_WANDER: s = 0.16f + 0.50f * E(BOREDOM) + 0.28f * N(N_NOVELTY) + 0.18f * T(VIGOUR) + 0.12f * T(CURIOUS) + 0.75f * o.value + 0.25f * N(N_PRIVACY) * o.value - 0.35f * m.phys[FATIGUE] - 0.25f * T(LAZY) - 0.5f * dead; break;
        case D_GREET: s = 0.32f - 0.24f * o.strange + 0.34f * N(N_COMPANY) + 0.20f * T(POLITE) + (0.2f + 0.25f * o.strange) * T(SOCIAL) + 0.20f * o.strange * T(TALKATIVE) + 0.25f * fond + 0.15f * o.value - 0.6f * hate - 0.5f * fear; break;
        case D_CHAT: s = 0.24f + 0.55f * o.value + 0.50f * N(N_COMPANY) + 0.30f * T(TALKATIVE) + 0.35f * fond + 0.30f * E(BOREDOM) + 0.25f * m.social - 0.6f * hate - 0.5f * fear - 0.4f * hot; break;
        case D_RUMOUR: s = 0.10f + 0.40f * T(TALKATIVE) + 0.45f * o.value + 0.20f * T(DECEIT) + 0.15f * E(BOREDOM) - 0.4f * hate - 0.3f * fear; break;
        case D_INSULT: s = 0.70f * ire + 0.30f * E(CONTEMPT) * (1 - 0.5f * o.strange) + 0.45f * hate + 0.15f * strain * o.sore - 0.45f * T(POLITE) - 0.5f * awe - 0.3f * fond; break;
        case D_MOCK: s = -0.10f * o.strange + 0.40f * E(CONTEMPT) + 0.20f * T(HUMOUR) + 0.35f * o.value + 0.18f * E(BOREDOM) + 0.20f * T(DOMINANT) * cold + 0.2f * hate - 0.35f * T(EMPATHY) - 0.6f * awe - 0.5f * fond - 0.3f * T(POLITE); break;
        case D_SHOVE: s = -0.10f + 0.50f * ire + 0.25f * T(IMPULSE) * ire + 0.35f * hate + 0.40f * o.value - 0.6f * awe - 0.4f * fond - 0.3f * T(PATIENT); break;
        case D_FIGHT: s = -0.13f + 0.95f * rage + 0.55f * ire + 0.45f * hate * (0.5f + T(GRUDGE)) + 0.35f * o.value + 0.15f * strain * o.sore - 0.45f * E(FEAR) - 0.55f * awe * T(COWARD) - 0.5f * fond - 0.2f * T(PATIENT) - 0.45f * m.phys[FATIGUE]; break;
        case D_BULLY: s = -0.25f * scruple + 0.40f * strain + 0.35f * T(DOMINANT) + 0.25f * E(BOREDOM) + 0.25f * E(CONTEMPT) + 0.30f * o.value + 0.2f * hate - 0.75f * (1 - cold) - 0.4f * fond - 0.5f * E(FEAR); break;
        case D_SKIN: s = -0.12f - 0.30f * scruple + 0.70f * T(GREED) * o.value + 0.25f * T(SELFISH) + 0.25f * E(CRAVING) + 0.2f * hate - 0.95f * (1 - cold) * (1 - 0.75f * sat(0.8f * m.starved())) - 0.5f * fond - 0.2f * T(CLEAN) * E(DISGUST) + 0.55f * std::min(m.starved(), 1.6f); break;
        case D_ROB: s = -0.45f * scruple + 0.65f * T(GREED) * o.value + 0.25f * E(CRAVING) + 0.25f * E(ENVY) + 0.2f * hate - 0.35f * (1 - cold) - 0.45f * fond - 0.4f * awe; break;
        case D_FLEE: s = 0.55f * E(FEAR) + 0.80f * E(PANIC) + 0.75f * awe * o.value + 0.35f * o.value - 0.65f * E(RAGE) - 0.4f * T(STUBBORN) * E(ANGER) - 0.25f * T(BRAVADO); break;
        case D_HIDE: s = 0.60f * E(SHAME) * o.value + 0.40f * E(FEAR) + 0.45f * std::max(N(N_PRIVACY) - 0.35f, 0.f) + 0.15f * T(TOUCHY) - 0.35f * hot - 0.35f * T(BRAVADO) * o.value; break;
        case D_HELP: s = 0.75f * m.social + 0.75f * T(EMPATHY) + 0.40f * fond + 0.45f * o.value * o.value - 0.45f * T(SELFISH) - 0.6f * hate - 0.3f * T(LAZY); break;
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
        case D_STAB: s = 0.75f * rage + 0.40f * ire + 0.65f * hate * (0.4f + T(GRUDGE)) + 0.25f * T(DOMINANT) * cold + 0.2f * o.value - 0.90f * (1 - cold) - 0.5f * fond - 0.25f; break;
        case D_THREAT: s = -0.30f * scruple + 0.35f * T(DOMINANT) + 0.35f * T(GREED) * o.value + 0.30f * ire + 0.20f * T(BRAVADO) + 0.3f * hate - 0.45f * (1 - cold) - 0.4f * fond; break;
        case D_WALL: s = 0.85f * E(RAGE) + 0.45f * E(ANGER) + 0.2f * strain - 0.30f - 0.3f * dead; break;
        case D_BEG: s = 0.60f * E(FEAR) + 0.45f * T(COWARD) * E(FEAR) + 0.3f * o.value - 0.6f * hot - 0.35f * T(PRIDE) - 0.4f * dead; break;
        case D_STRIKE: s = 0.80f * E(RAGE) + 0.45f * E(ANGER) * T(BRAVADO) + 0.3f * T(GRUDGE) * m.belief[B_HAND_CRUEL] - 0.75f * E(FEAR) * T(COWARD) - 0.2f; break;
        // run for it, or stand it and be shipped: hope against fear
        case D_BOLT: s = 0.42f * E(FEAR) + 0.85f * E(PANIC) + 0.55f * m.belief[B_HAND_CRUEL] + 0.25f * T(IMPULSE) + 0.30f * T(STUBBORN) * N(N_FREEDOM) + 0.8f * (o.value - 0.3f) - 0.55f * dead - (0.22f + 0.40f * T(OPTIMIST)) * m.belief[B_SHIP] - 0.10f; break;
        case D_KNOCK: s = 0.40f * N(N_FREEDOM) + 0.35f * E(ANGER) + 0.35f * E(CRAVING) + 0.30f * T(LOUD) + 0.2f * E(BOREDOM) - 0.4f * fear - 0.35f * dead - 0.15f; break;
        case D_TRAP: s = 0.55f * hate * (0.5f + T(GRUDGE)) + 0.36f * T(DECEIT) + 0.32f * cold * T(SELFISH) + 0.34f * o.value + 0.30f * rage - 0.30f * scruple + 0.22f * E(ENVY) + 0.10f * T(FOCUS) - 0.55f * fond - 0.70f * (1 - cold) - 0.30f * awe * T(COWARD) - 0.38f; break;
        case D_NURSE: s = 0.62f * T(EMPATHY) + 0.65f * m.social + 0.50f * fond + 0.50f * o.value - 0.45f * T(SELFISH) - 0.7f * hate - 0.25f * E(DISGUST) * T(CLEAN) - 0.35f * E(PANIC); break;
        case D_SHIELD: s = 0.60f * T(EMPATHY) + 0.55f * m.social + 0.60f * fond + 0.20f * T(DOMINANT) + 0.30f * o.value + 0.25f * E(ANGER) - 0.55f * T(COWARD) * fear - 0.45f * T(SELFISH) - 0.6f * hate + 0.30f; break;
        case D_OFFER: s = 0.60f * fear + 0.45f * T(SELFISH) + 0.25f * T(DECEIT) + 0.25f * o.value + 0.30f * hate - 0.65f * T(EMPATHY) - 0.5f * fond - 0.35f * dead + 0.12f; break;
        case D_DRAG: s = 0.55f * T(EMPATHY) + 0.50f * m.social + 0.60f * fond + 0.40f * o.value - 0.50f * T(SELFISH) - 0.6f * hate - 0.35f * E(PANIC) - 0.12f; break;
        // ---- a life of its own
        case D_STROLL: s = 0.26f + 0.36f * E(BOREDOM) + 0.26f * N(N_NOVELTY) + 0.24f * T(VIGOUR) + 0.10f * T(CURIOUS) + 0.3f * o.value - 0.35f * m.phys[FATIGUE] - 0.16f * T(LAZY) - 0.5f * dead - 0.35f * fear - 0.2f * hot; break;
        case D_EXPLORE: s = 0.10f + 0.50f * T(CURIOUS) + 0.38f * N(N_NOVELTY) + 0.30f * E(INTEREST) + 0.25f * o.value + 0.15f * T(CLEVER) - 0.35f * T(LAZY) - 0.55f * dead - 0.6f * fear * T(COWARD); break;
        case D_PATROL: s = 0.12f + 0.35f * T(TOUCHY) + 0.30f * T(DOMINANT) + 0.35f * o.value - 0.3f * T(LAZY) - 0.5f * dead - 0.4f * fear; break;
        case D_STRUT: s = 0.55f * E(SWAGGER) + 0.35f * T(PRIDE) * E(SWAGGER) + 0.25f * T(BRAVADO) * E(JOY) + 0.35f * m.high - 0.6f * fear - 0.5f * m.painTotal() - 0.12f; break;
        case D_PANT: s = 0.55f * m.phys[BREATH] * m.phys[FATIGUE] + 0.45f * o.value - 0.6f * fear; break;
        case D_CHECKUP: s = 0.55f * m.painTotal() + 0.40f * o.value + 0.2f * T(VAIN) - 0.4f * hot - 0.5f * dead; break;
        case D_LICKWOUND: s = 0.45f * o.value + 0.30f * m.painTotal() * (o.who < 0 ? 1.f : 0.f) + (o.who < 0 ? 0.12f : 0.75f * fond + 0.5f * T(EMPATHY) + 0.4f * m.social - 0.45f * T(SELFISH) - 0.6f * hate) - 0.2f * T(CLEAN) * E(DISGUST); break;
        case D_DRESS: s = 0.70f * o.value + (o.who < 0 ? 0.28f + 0.35f * T(CLEVER) : 0.55f * T(EMPATHY) + 0.8f * fond + 0.45f * m.social - 0.45f * T(SELFISH) - 0.7f * hate) - 0.22f * T(SHAMEFUL) - 0.55f * dead - 0.4f * E(PANIC); break;
        case D_SOB: s = 0.50f * E(SADNESS) + 0.45f * E(GRIEF) + 0.30f * m.painTotal() + 0.35f * T(TEARFUL) * E(DISTRESS) + 0.3f * o.value - 0.5f * hot - (m.dry > 0 ? 0.5f : 0.f); break;
        case D_TELLON: s = 0.40f * T(TALKATIVE) + 0.45f * o.value + 0.35f * T(GRUDGE) + 0.45f * fond - 0.5f * E(PANIC) - 0.3f * dead; break;
        case D_MEDIATE: s = 0.50f * T(EMPATHY) + 0.40f * T(DOMINANT) * m.social + 0.35f * T(CLEVER) + 0.30f * T(POLITE) + 0.50f * fond + 0.35f * m.social + 0.20f * o.value - 0.45f * T(SELFISH) - 0.45f * T(CRUEL) - 0.5f * fear * T(COWARD); break;
        case D_COMMAND: s = -0.10f + 0.75f * T(DOMINANT) + 0.25f * T(CLEVER) + 0.50f * o.value + 0.25f * m.social + 0.15f * T(LOUD) - 0.55f * fear * T(COWARD) - 0.5f * dead; break;
        case D_NEGOTIATE: s = -0.30f + 0.95f * T(CLEVER) + 0.30f * T(PATIENT) + 0.30f * o.value + 0.2f * T(POLITE) - 0.75f * E(RAGE) - 0.3f * T(IMPULSE); break;
        case D_RETREAT: s = -0.25f + 0.85f * T(CLEVER) + 0.55f * o.value + 0.35f * fear + 0.3f * m.painTotal() - 0.5f * T(STUBBORN) * hot - 0.3f * T(BRAVADO); break;
        case D_WATCH: s = 0.22f + 0.40f * T(CURIOUS) + 0.30f * E(BOREDOM) + 0.35f * T(CRUEL) + 0.35f * o.value - 0.55f * fear * T(COWARD) - 0.5f * dead; break;
        case D_SORRY: s = 0.55f * T(EMPATHY) + 0.40f * T(POLITE) + 0.55f * o.value + 0.50f * fond + 0.3f * m.social - 0.35f * T(PRIDE) - 0.5f * hot - 0.4f * T(CRUEL); break;
        case D_STAKE: s = -0.02f + 0.55f * N(N_PRIVACY) + 0.35f * T(TOUCHY) + 0.25f * T(DOMINANT) + 0.25f * T(GREED) - 0.4f * dead - 0.4f * fear; break;
        case D_STASH: s = 0.30f * T(GREED) + 0.60f * o.value + 0.2f * T(OBSESSIVE) - 0.4f * fear; break;
        case D_BURGLE: s = -0.15f - 0.20f * scruple + 0.60f * T(GREED) * o.value + 0.40f * T(DECEIT) + 0.30f * E(CRAVING) + 0.25f * E(ENVY) + 0.25f * hate - 0.45f * (1 - cold) - 0.55f * fond - 0.45f * awe; break;
        case D_STRIPROB: s = -0.20f - 0.30f * scruple + 0.55f * o.value + 0.35f * T(GREED) + 0.45f * E(SHAME) * o.value + 0.35f * T(DOMINANT) * cold + 0.3f * hate - 0.55f * (1 - cold) - 0.6f * fond - 0.4f * awe; break;
        case D_LOOT: s = 0.10f - (o.risk > 0 ? 0.85f : 0.25f) * scruple + 0.60f * T(GREED) * o.value + 0.25f * T(SELFISH) - 0.55f * fond - 0.3f * T(EMPATHY) - 0.4f * E(PANIC); break;
        case D_GOUGE: s = -0.85f + 1.55f * T(CRUEL) + 0.45f * hate * (0.5f + T(GRUDGE)) + 0.25f * rage + 0.2f * o.value - 0.8f * fond - 0.6f * T(EMPATHY) - 0.5f * fear; break;
        case D_HUMILIATE: s = -0.62f + 1.15f * T(CRUEL) + 0.35f * hate + 0.30f * E(CONTEMPT) + 0.20f * T(HUMOUR) * cold + 0.2f * o.value - 0.7f * fond - 0.6f * T(EMPATHY) - 0.5f * awe; break;
        case D_FREE: s = 0.80f * T(EMPATHY) + 0.95f * fond + 0.55f * m.social + 0.35f * o.value + 0.25f * T(DOMINANT) - 0.55f * T(SELFISH) - 0.7f * hate - 0.50f * fear * T(COWARD); break;
        case D_APPEAL: s = 0.55f * N(N_SHIPPING) + 0.45f * m.belief[B_SHIP] + 0.30f * E(HOPE) + 0.35f * o.value + 0.2f * T(LOUD) - (m.contrary ? 1.5f : 0.f) - 0.5f * dead - 0.45f * fear; break;
        case D_BOARD: s = 0.60f * N(N_SHIPPING) + 0.35f * m.belief[B_SHIP] + 0.75f * T(AGILE) + 0.25f * T(IMPULSE) + 0.3f * o.value - (m.contrary ? 2.f : 0.f) - 0.55f * dead - 0.55f; break;
        case D_HUG: s = -0.05f + 0.85f * fond + 0.55f * o.value + 0.35f * T(SOCIAL) + 0.30f * m.social + 0.35f * E(LONELY) + 0.2f * T(LOYAL) - 0.3f * T(TOUCHY) - 0.6f * hate - 0.5f * hot; break;
        case D_ADVENTURE: s = -0.02f + 0.55f * fond + 0.60f * o.value + 0.35f * T(CURIOUS) + 0.25f * T(VIGOUR) + 0.25f * T(LOYAL) + 0.2f * E(BOREDOM) - 0.5f * fear - 0.6f * dead - 0.3f * m.phys[FATIGUE]; break;
        case D_ATTEND: s = 0.35f + 1.10f * o.value + 0.45f * T(LOYAL) + 0.35f * fond - 0.45f * T(COWARD) * E(PANIC); break;
        case D_CHECK: s = 0.30f + 1.05f * o.value + 0.35f * T(LOYAL) + 0.3f * E(GRIEF); break;
        case D_HAUL: s = -0.45f + 0.95f * o.value + 0.60f * T(LOYAL) + 0.55f * E(GRIEF) + 0.30f * T(OBSESSIVE) - 0.4f * T(CLEAN) * E(DISGUST); break;
        case D_VOW: s = -0.20f + 0.70f * o.value + 0.65f * T(GRUDGE) + 0.55f * hot + 0.25f * T(TEMPER) - 0.4f * dead; break;
        case D_CONSOLE: s = 0.60f * T(EMPATHY) + 0.55f * m.social + 0.80f * fond + 0.35f * o.value - 0.45f * T(SELFISH) - 0.7f * hate; break;
        case D_PUTTY: s = 0.20f + 0.75f * o.value + (o.who < 0 ? 0.25f : 0.9f * fond + 0.5f * T(EMPATHY) + 0.3f * m.social - 0.6f * T(SELFISH) - 0.7f * hate) - 0.4f * dead; break;
        case D_SHOOT: s = -0.12f + 0.75f * rage + 0.45f * ire + 0.70f * hate * (0.4f + T(GRUDGE)) + 0.30f * T(CRUEL) + 0.35f * o.value - 0.70f * (1 - cold) * (1 - sat(hate * 2)) - 0.8f * fond; break;
        case D_CRAFT: s = 0.25f + 0.35f * T(CLEVER) + 0.45f * o.value - 0.4f * fear - 0.4f * dead; break;
        case D_INVENT: s = -0.45f + 0.75f * T(CLEVER) + 0.45f * T(CURIOUS) + 0.30f * T(FOCUS) + 0.25f * T(OBSESSIVE) + 0.35f * o.value - 0.6f * fear - 0.6f * dead - 0.3f * T(LAZY); break;
        case D_ASKLEAD: s = 0.20f + 0.55f * o.value + 0.35f * T(GREED) + 0.35f * std::max(m.trust, 0.f) - 0.55f * m.emo[FEAR] - 0.3f * m.belief[B_HAND_CRUEL]; break;
        case D_TEACH: s = -0.10f + 0.85f * fond + 0.40f * m.social + 0.35f * o.value + 0.3f * T(LOYAL) - 0.35f * T(SELFISH); break;
        case D_WARN: s = 0.15f + 0.55f * m.social + 0.40f * T(EMPATHY) + 0.35f * T(LOUD) + 0.35f * T(JUMPY) + 0.35f * o.value - 0.4f * T(SELFISH) - 0.6f * dead; break;
        case D_SEEKHAND: s = -0.15f + 1.10f * std::max(m.trust, 0.f) + 0.40f * m.belief[B_HAND_KIND] + 0.35f * o.value + 0.25f * E(LONELY) - 0.9f * m.belief[B_HAND_CRUEL] - 0.8f * fear - 0.4f * hot; break;
        case D_BALE: s = 0.10f + 0.75f * o.value + 0.30f * N(N_PRIVACY) + 0.25f * T(GREED) + 0.15f * T(DOMINANT) - 0.5f * fear - 0.4f * dead - (o.odds < 0.99f ? 0.45f * T(POLITE) + 0.35f * T(EMPATHY) + 0.4f * awe : 0.f); break;
        case D_NEST: s = 0.18f + 0.50f * m.phys[CORTISOL] + 0.45f * m.phys[FATIGUE] + 0.30f * N(N_REST) + 0.35f * E(DISTRESS) + 0.25f * N(N_PRIVACY) - 0.4f * hot - 0.4f * E(PANIC); break;
        case D_FEAST: s = 0.55f + 0.75f * o.value + 0.35f * T(GREED) + 0.2f * E(CRAVING) - 0.6f * E(PANIC); break;
        case D_PEE: s = 1.25f * o.value - 0.35f + 0.1f * T(CLEAN) - 0.4f * E(PANIC); break;
        case D_HOLDARM: s = 0.25f + 0.55f * T(CRUEL) + 0.35f * T(LOYAL) + 0.3f * hate + 0.25f * o.value - 0.55f * T(EMPATHY) - 0.8f * fond - 0.4f * awe; break;
        case D_HAULOFF: s = -0.1f + 0.9f * T(CRUEL) + 0.45f * hate + 0.2f * T(CLEVER) - 0.7f * fond - 0.6f * T(EMPATHY); break;
        case D_QUARREL: s = -0.12f + 0.75f * ire + 0.40f * rage + 0.40f * hate * (0.5f + T(GRUDGE)) + 0.30f * o.value + (0.18f * T(TEMPER) + 0.10f * T(DOMINANT)) * o.sore - 0.45f * fond - 0.35f * fear - 0.2f * T(POLITE) - 0.3f * awe * T(COWARD) - 0.2f * T(PATIENT); break;
        case D_GRAPPLE: s = 1.0f + 0.5f * T(CRUEL) + 0.5f * E(RAGE); break;
        // never a passing fancy: whoever has begun with one of these has made up its mind
        case D_DIG: s = 0.50f + 0.35f * m.belief[B_ESCAPE] + 0.2f * T(STUBBORN) - 0.5f * dead - 0.3f * m.phys[FATIGUE]; break;
        case D_SLIP: s = 1.15f + 0.3f * fear; break;
        case D_WEB: case D_MAKE: s = 0.55f + 0.2f * T(FOCUS) - 0.4f * fear; break;
        case D_SWINDLE: s = 0.60f + 0.3f * T(GREED) - 0.4f * fear; break;
        case D_BODY: s = 0.55f + 0.6f * fear; break;
        case D_COURT: s = 1.6f; break;
        case D_WARM: s = -0.05f + 1.0f * o.value + 0.15f * E(LONELY) + 0.10f * m.phys[FATIGUE] - 0.5f * hot - 0.6f * E(PANIC); break;
        case D_RETURN: s = 0.85f + 0.3f * m.phys[FATIGUE]; break;
        case D_CHERISH: s = 0.06f + 0.45f * o.value + 0.25f * m.strain() + 0.18f * E(BOREDOM) + 0.18f * E(LONELY) + 0.10f * T(OBSESSIVE) - 0.5f * fear - 0.4f * hot; break;
        case D_RECLAIM: s = 0.80f + 0.6f * o.value + 0.4f * hot - 0.25f * T(COWARD) * fear; break;
        case D_KEEP: s = 0.35f + 0.7f * o.value + 0.4f * E(GRIEF) - 0.4f * E(PANIC); break;
        case D_DEFEND: s = 1.5f + 0.5f * hot; break;
        case D_SERVER: s = 0.16f + 0.80f * o.value + 0.35f * N(N_FOOD) + 0.30f * E(CRAVING) + 0.20f * T(GREED) - 0.5f * fear; break;
        case D_JOURNEY: s = 0.12f + 0.75f * o.value + 0.30f * T(CURIOUS) + 0.25f * N(N_NOVELTY) + 0.20f * T(VIGOUR) - 0.4f * fear - 0.4f * dead - 0.3f * m.phys[FATIGUE]; break;
        case D_COUNCIL: s = 0.75f + 0.5f * o.value; break;
        case D_BEGHOME: s = 1.0f + 0.4f * o.value; break;
        case D_FEND: s = -0.15f + 1.3f * o.value * (0.4f + 0.6f * o.odds) - 0.5f * E(PANIC); break;
        case D_RAID: s = 0.9f + 0.6f * o.value; break;
        case D_SAVE: s = 0.9f + 0.6f * o.value; break;
        // ---- with somebody it hardly knows
        case D_ASK: s = -0.04f + 0.85f * T(EMPATHY) * o.value + 0.40f * m.social * o.value + 0.25f * T(SOCIAL) + 0.12f * T(POLITE) + 0.15f * T(TALKATIVE) + 0.55f * fond + 0.50f * o.value - 0.22f * T(SELFISH) - 0.40f * fear * (0.4f + T(COWARD)) - 0.20f * T(TOUCHY) - 0.6f * hate - 0.4f * hot; break;
        case D_EYE: s = -0.10f + 0.42f * T(CURIOUS) + 0.30f * o.value + 0.22f * (1 - T(SOCIAL)) * o.value + 0.12f * T(PATIENT) + 0.18f * E(INTEREST) + 0.12f * T(COWARD) - 0.28f * T(IMPULSE) - 0.5f * dead - 0.35f * hot - 0.35f * E(PANIC); break;
        case D_KEEPOFF: s = -0.04f + 0.60f * o.value + 0.30f * (1 - T(SOCIAL)) + 0.25f * T(TOUCHY) + 0.22f * N(N_PRIVACY) + 0.25f * fear * T(COWARD) + 0.30f * hate + 0.20f * awe - 0.45f * T(EMPATHY) - 0.25f * T(CURIOUS) - 0.30f * N(N_COMPANY) - 0.5f * fond - 0.2f * T(DOMINANT); break;
        case D_CALL: s = -0.10f + 0.55f * T(EMPATHY) + 0.35f * m.social + 0.60f * o.value + 0.22f * T(COWARD) + 0.18f * T(LOUD) + 0.18f * T(CLEAN) * E(DISGUST) + 0.4f * fond - 0.30f * T(SELFISH) - 0.6f * hate - 0.5f * T(CRUEL) - 0.3f * dead; break;
        default: break;
    }
    s += aimed(aim, o.deed);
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
    size_t d = size_t(o.deed);
    s *= 1 + 0.40f * luck[d];
    s *= 1 - 0.72f * tired[d];
    s -= sated(o.deed) * smooth(0.25f, 0.95f, tired[d]);
    s -= o.veto;
    return std::isfinite(s) ? s : 0;
}

// Touching, wandering about and swatting are over and done with once done; hunger, danger and wounds are not.
float Will::sated(Deed d) {
    switch (d) {
        case D_HUG: return 0.95f;
        case D_ADVENTURE: case D_SULK: case D_WANDER: case D_SWAT: case D_STAKE: case D_COURT: case D_RALLY: case D_COMMAND: return 0.45f;
        case D_EAT: return 0.25f;
        case D_FLEE: case D_NURSE: case D_DRESS: case D_ATTEND: case D_SHIELD: case D_DRAG: case D_FREE: case D_REST: case D_SLEEP: case D_BOLT: case D_ESCAPE: case D_PEE: case D_SLIP: case D_RECLAIM: case D_DEFEND: case D_KEEP: case D_JOURNEY: case D_COUNCIL: case D_BEGHOME: case D_FEND: case D_RAID: case D_SAVE: return 0;
        default: return 0.30f;
    }
}
bool Will::decide(const Mind& m, const std::vector<Offer>& offers, float dt, const float* rare) {
    std::array<float, DEED_COUNT> top{};
    std::array<int, DEED_COUNT> which;
    which.fill(-1);
    const float noise = 0.03f + 0.10f * m.trait[IMPULSE] + 0.08f * m.phys[DEMENTIA];
    nerve = m.nerve(), common = m.common();
    if ((aimT -= dt) <= 0) {
        // a new purpose, out of what it is like and how it has been feeling lately
        auto T = [&](Trait t) { return m.trait[t]; };
        const float v[] = {-9, T(CURIOUS) + 0.5f * T(VIGOUR), T(GREED) + 0.4f * T(SELFISH), T(DOMINANT) + 0.4f * T(BRAVADO), 1.2f * T(EMPATHY) + 0.3f * T(LOYAL), 0.8f * m.need[N_FREEDOM] + 0.4f * T(CLAUSTRO) + 0.3f * m.belief[B_HAND_CRUEL],
                           T(LAZY) + 0.4f * T(PATIENT), T(VAIN) + 0.4f * T(LOUD), T(CLEVER) + 0.4f * T(FOCUS), 1.2f * (1 - T(SOCIAL)) + 0.3f * T(TOUCHY), T(HUMOUR) + 0.4f * T(DECEIT), T(SOCIAL) + 0.4f * T(TALKATIVE), T(GRUDGE) + 0.5f * m.mood[ANGER] - 0.3f, T(CLEAN) + 0.3f * T(OBSESSIVE)};
        float top = -1e9f;
        const Aim was = aim;
        for (int i = 1; i < int(Aim::Count); i++) if (const float k = v[i] + 0.25f * m.why.lean(0xA130u + uint32_t(i)) - (Aim(i) == was ? 0.6f : 0.f); k > top) top = k, aim = Aim(i);
        aimT = m.why.pause(60, 200) * (0.7f + 0.8f * m.trait[FOCUS]);
    }
    for (size_t i = 0; i < offers.size(); i++) {
        size_t d = size_t(offers[i].deed);
        float s = pull(m, offers[i]) + noise * 0.7f * (m.why.lean(uint32_t(d) * 31u + uint32_t(offers[i].who + 2) * 0x9E3779B1u + 3) - 0.5f);      // its own leaning, which moves with its mood
        // what nobody has done for a long time looks the more inviting, as long as there is something in it for this one at all;
        // but nobody leaves what he is at for the sake of a change
        if (rare && !busy && s > 0.02f) s += rare[d] * (0.20f + 0.25f * m.trait[mind::CURIOUS] + 0.12f * m.emo[mind::BOREDOM]) * (stanceOf(Deed(d)) == Stance::Hostile ? 0.45f : 1.f) * std::min(1.f, 5 * s);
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
        float hold = pull(m, now) + 0.22f + (now.meant ? 0.16f : 0.f) + 0.16f * m.trait[FOCUS] - 0.012f * t + (now.deed == D_NEST ? 0.25f : 0.f) + (0.55f - 0.35f * m.arousal()) * std::max(0.f, 1 - t / 5);      // what has just been begun is not dropped again at once
        if (size_t(now.deed) == best || urge[best] < hold) return false;
        // what it has set out to do is not given up for doing nothing in particular
        if (now.meant && !idle(now.deed) && idle(Deed(best))) return false;
    }
    const Offer was = now;
    const bool later = busy && now.meant && lasting(now.deed);      // and what comes in between does not make it forget
    begin(offers[size_t(which[best])]);
    if (later) first(was), chain[0].meant = true, chainT = std::max(chainT, 60.f), waits = 1;
    urge[best] *= 0.45f;
    return true;
}

void Will::finish(Mind& m, float outcome) {
    size_t d = size_t(now.deed);
    outcome = clampf(outcome, -1, 1);
    over = now.deed, overWas = outcome;
    float learn = (0.10f + 0.22f * m.trait[LEARNING]) * (1 - 0.6f * m.phys[DEMENTIA]);
    luck[d] = clampf(luck[d] + learn * (outcome - luck[d]), -1, 1);
    tired[d] = sat(tired[d] + (outcome > 0 ? 0.30f : 0.42f) * (1.25f - 0.8f * m.trait[OBSESSIVE]) + (outcome > 0 ? 0.55f * smooth(0.5f, 0.9f, sated(now.deed)) : 0.f));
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
        case D_ASK: case D_EYE: case D_KEEPOFF: case D_CALL: case D_REST: case D_LOOK: case D_WANDER: case D_GREET: case D_CHAT: case D_RUMOUR: case D_INSULT: case D_MOCK: case D_SHOVE: case D_FLEE: case D_BOLT: case D_SULK: case D_GLARE: case D_STRUT: case D_PANT: case D_STROLL: case D_WATCH: case D_SOB: case D_SWAT:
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
void Will::tick(float dt) {
    clock += dt;
    waits = std::max(0.f, waits - dt);
    if (chained > 0 && waits <= 0 && (chainT -= dt) <= 0) chained = 0;
    if (busy) t += dt;
    for (size_t d = 0; d < DEED_COUNT; d++) tired[d] = std::max(0.f, tired[d] - dt / 95.f);
    if (busy) tired[size_t(now.deed)] = sat(tired[size_t(now.deed)] + dt / 70.f);
}
void Will::night() {
    drop(), chained = 0;
    for (float& x : tired) x *= 0.2f;
    for (float& x : luck) x *= 0.96f;
    urge.fill(0);
}
}  // namespace will
