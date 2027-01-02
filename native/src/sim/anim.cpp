#include "sim/anim.h"

using namespace mind;
using body::HandPose;

// --------------------------------------------------------------------------------------------------- set-up
void Anim::start(const Eraser& e) {
    rng = Rng(e.seed * 31 + 7);
    t = rng.range(0, 100);
    breath = rng.f(), beat = rng.f(), blinkWait = rng.range(0.3f, 4);
    voiceWait = rng.range(0.5f, 4);
    FaceGpu& f = face;
    const Look& l = e.look;
    for (int s = 0; s < 2; s++) f.lid[s] = {0.7f, 0.1f, 0, 0}, f.brow[s] = {0, 0, 0, 0.3f}, f.eye[s] = {0.4f, 0.1f, 0, 0};
    f.mouth0 = {0, 0.6f, 0, 0};
    f.iris = {l.iris, seedFloat(e.seed * 3 + 1)};
    f.geo = {l.spacing, l.eye, l.mouthY, l.faceY};
    f.geo2 = {l.nose, l.lips, l.lids, l.brow};
    f.tint = l.tint;
    f.seed = seedFloat(e.seed);
    vec3 down{0, -1, 0};
    for (int s = 0; s < 2; s++) hand[s] = gesture(Act::Hang, s ? -1 : 1, t, 0, {}, down, uint32_t(e.seed));
}

// ------------------------------------------------------------------------------------------------- reflexes
void Anim::jolt(const Eraser& e, const Event& ev) {
    if (e.dead) return;
    const Appraisal& a = appraisal(ev.type);
    float s = sat(ev.strength);
    const Mind& m = e.mind;
    if (m.phys[AWAKE] < 0.15f) return;
    bool brave = m.trait[BRAVADO] > 0.6f;
    // whoever has something to hide bites it back: only a jerk goes through it
    if (poker > 0.3f && s < 0.55f + 0.5f * poker && (ev.type == S_IMPACT || ev.type == S_STRETCH || ev.type == S_THROWN || ev.type == S_SQUEEZE || ev.type == S_POKE || ev.type == S_GRAB || ev.type == S_HAND_NEAR || ev.type == S_SHAKE)) {
        pulse = 1, reel = std::max(reel, 0.5f * s);
        return;
    }
    switch (ev.type) {
        case S_HAND_NEAR: if (m.show(FEAR) > 0.35f && voiceWait < 0.8f) utter(Voice::Whimper, 0.2f + 0.35f * m.show(FEAR), Topic::HandNear, 0.75f); break;
        case S_IMPACT:
            reel = std::max(reel, s), dizzy = std::max(dizzy, sat(1.5f * s - 0.5f));
            if (s < 0.34f) utter(Voice::Yelp, 0.30f + 0.6f * s, Topic::Hurt, 0.25f);
            else if (s < 0.72f) utter(m.trait[TEMPER] > 0.6f && ev.source >= 0 ? Voice::Angry : Voice::Yelp, 0.45f + 0.4f * s, Topic::Hurt, 0.4f);
            else utter(Voice::Gasp, 0.75f), voiceWait = 0.55f;                       // the wind is knocked out of it; the moaning comes later
            break;
        case S_SHOT: reel = std::max(reel, 0.5f); utter(s > 0.55f || m.trait[PAINFUL] > 0.6f ? Voice::Scream : Voice::Yelp, 0.75f + 0.25f * s, Topic::Hurt, 0.3f); break;
        case S_BANG: if (voiceWait < 1.2f) utter(m.trait[COWARD] > 0.6f ? Voice::Scream : Voice::Gasp, 0.35f + 0.25f * s, Topic::Death, 0.3f); break;
        case S_AIMED: if (voiceWait < 1) utter(m.emo[DESPAIR] > 0.6f ? Voice::Sigh : m.trait[BRAVADO] > 0.7f ? Voice::Angry : Voice::Beg, 0.45f, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : Topic::Plead, 0.7f); break;
        case S_BURN: reel = std::max(reel, 0.8f); break;
        case S_PINNED: reel = 1; utter(Voice::Scream, 1.1f, Topic::Stabbed, 0.4f); break;
        case S_SEE_CORPSE: if (voiceWait < 1.4f) utter(m.trait[COWARD] > 0.55f ? Voice::Scream : Voice::Gasp, 0.25f + 0.35f * s, Topic::Death, 0.7f); break;
        case S_SWEEP: utter(m.emo[DESPAIR] > 0.7f ? Voice::Moan : Voice::Scream, 0.9f, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : Topic::Press, 0.4f); break;
        case S_TRAPPED: utter(Voice::Scream, 0.9f, Topic::Bullied, 0.45f); break;
        case S_PROMISE: utter(m.trait[TEMPER] > 0.45f ? Voice::Angry : Voice::Sob, 1.0f, m.trait[TEMPER] > 0.45f ? Topic::Hate : Topic::NotChosen, 0.9f); break;
        case S_SEE_PROMISE: if (voiceWait < 1) utter(Voice::Gasp, 0.35f, Topic::NotChosen, 0.5f); break;
        case S_GLOVE: if (voiceWait < 1.2f) utter(m.trait[COWARD] > 0.6f ? Voice::Scream : Voice::Gasp, 0.25f + 0.35f * s, Topic::Queue, 0.5f); break;
        case S_HUSHED: if (voiceWait < 1) utter(Voice::Sigh, 0.2f, Topic::Calm, 0.5f); break;
        case S_ACCUSED: utter(Voice::Angry, 0.7f, Topic::InsultBack, 0.8f); break;
        case S_BETRAYED: utter(Voice::Angry, 0.9f, Topic::Fight, 0.8f); break;
        case S_JUDGED: utter(m.trait[TEMPER] > 0.6f ? Voice::Angry : Voice::Plead, 0.6f, m.trait[TEMPER] > 0.6f ? Topic::InsultBack : Topic::Plead, 0.8f); break;
        case S_FORGIVEN: utter(Voice::Sigh, 0.4f, Topic::HelpBack, 0.8f); break;
        case S_FUSED: utter(Voice::Gasp, 0.6f, Topic::Muddled, 0.4f); break;
        case S_PARTED: utter(Voice::Sob, 0.4f, Topic::Alone, 0.8f); break;
        case S_WARNED: if (voiceWait < 0.8f) utter(Voice::Gasp, 0.2f); break;
        case S_NURSED: if (voiceWait < 1.2f) utter(Voice::Sigh, 0.3f, Topic::HelpBack, 0.8f); break;
        case S_THROWN: utter(Voice::Scream, 0.95f, Topic::Thrown, 0.6f); break;
        case S_PRESSED: utter(Voice::Scream, 1.2f, Topic::Press, 0.3f); break;
        case S_TEAR: case S_CUT: utter(Voice::Gasp, 0.6f), voiceWait = 0.30f; break;      // at first there is no sound at all; then see speak()
        case S_KNIFE_CUT: utter(Voice::Scream, 1.2f, Topic::Torn, 0.5f); break;
        case S_RUBBED: utter(m.trait[DRAMA] > 0.5f ? Voice::Scream : Voice::Moan, 0.7f, Topic::Hurt, 0.5f); break;
        case S_STRETCH: utter(s > 0.5f ? Voice::Scream : Voice::Effort, 0.5f + 0.4f * s, s > 0.5f ? Topic::Plead : Topic::Effort, 0.5f); break;
        case S_POKE: case S_SQUEEZE: utter(m.trait[TEMPER] > 0.55f ? Voice::Angry : Voice::Yelp, 0.35f + 0.3f * s, Topic::Poked, 0.65f); break;
        case S_PUNCHED: utter(m.trait[COWARD] > 0.5f ? Voice::Yelp : Voice::Angry, 0.5f, m.trait[COWARD] > 0.55f ? Topic::Lose : Topic::InsultBack, 0.35f); break;
        case S_GRAB: utter(m.emo[FEAR] > 0.4f ? Voice::Gasp : Voice::Yelp, 0.3f + 0.3f * m.emo[FEAR], Topic::Grabbed, 0.65f); break;
        case S_SLEEVE_TUG: utter(Voice::Shy, 0.55f, Topic::SleeveTug, 1); break;
        case S_SLEEVE_OFF: utter(brave ? Voice::Angry : Voice::Shy, 0.9f, Topic::Naked, 1); break;
        case S_SLEEVE_ON: utter(Voice::Sigh, 0.4f, Topic::Dressed, 0.8f); break;
        case S_SCISSORS_NEAR: case S_PRESS_NEAR:
            utter(m.emo[DESPAIR] > 0.6f ? Voice::Whimper : m.resistance() > 0.6f ? Voice::Scream : Voice::Beg, 0.55f + 0.3f * s, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : ev.type == S_PRESS_NEAR ? Topic::Press : Topic::Scissors, 0.8f);
            break;
        case S_KNIFE_NEAR: utter(m.emo[DESPAIR] > 0.6f ? Voice::Sob : Voice::Plead, 0.6f, Topic::Plead, 0.8f); break;
        case S_CHUTE_NEAR: utter(m.emo[DESPAIR] > 0.6f ? Voice::Sob : Voice::Plead, 0.6f, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : Topic::Chute, 0.85f); break;
        case S_CHUTE_DROP: utter(Voice::Scream, 0.9f, Topic::Chute, 0.35f); break;
        case S_BOXED: utter(Voice::Happy, 0.7f, Topic::Boxed, 0.8f); break;
        case S_SEALED: utter(Voice::Happy, 0.6f, Topic::BoxJoy, 0.5f); break;
        case S_LIFT_ACCEPT: case S_PASSED: utter(m.trait[PRIDE] > 0.6f ? Voice::Boast : Voice::Happy, 0.6f, Topic::Passed, 0.8f); break;
        case S_SHIP_HINT: if (voiceWait < 0.5f) utter(Voice::Happy, 0.35f, Topic::BoxJoy, 0.7f); break;
        case S_NOT_CHOSEN: case S_LIFT_REJECT: utter(m.trait[TEMPER] > 0.6f ? Voice::Angry : Voice::Sob, 0.7f, Topic::NotChosen, 0.8f); break;
        case S_SEE_DEATH: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.45f * s, Topic::Death, 0.75f); break;
        case S_SEE_CUT: case S_SEE_TORN: case S_SEE_THROWN: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.4f * s, Topic::Queue, 0.55f); break;
        case S_SEE_CHOSEN: if (s > 0.4f && voiceWait < 0.3f) utter(Voice::Angry, 0.25f, Topic::NotChosen, 0.6f); break;
        case S_SEE_NAKED: if (voiceWait < 0.6f) utter(Voice::Shy, 0.3f, Topic::SeeNaked, 1); break;
        case S_SEE_CLEANING: if (m.belief[B_CLEANING_SHIPS] > 0.4f && voiceWait < 0.6f) utter(Voice::Happy, 0.3f, Topic::Cleaning, 1); break;
        case S_FLY_PECK: utter(m.emo[ANGER] > 0.5f ? Voice::Angry : Voice::Yelp, 0.45f, Topic::Fly, 0.5f); break;
        case S_FLY_KILLED: case S_WON_FIGHT: utter(Voice::Taunt, 0.5f, Topic::Win, 0.7f); break;
        case S_PART_LOST: utter(Voice::Sob, 0.6f, Topic::PartLost, 0.8f); break;
        case S_PART_BINNED: utter(Voice::Sob, 0.8f, Topic::PartBinned, 0.9f); break;
        case S_ATE_WHITE: case S_ATE_BLACK: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::Eat, 0.4f); break;
        case S_FLY_EATEN: case S_ATE_JUNK: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::BadFood, 0.7f); break;
        case S_ATE_SELF: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::Muddled, 0.7f); break;
        case S_WIPED: if (voiceWait < 0.5f) utter(Voice::Sigh, 0.3f, Topic::Wiped, 0.9f); break;
        case S_STROKE: if (m.belief[B_HAND_KIND] > 0.4f && voiceWait < 0.4f) utter(Voice::Sigh, 0.25f, Topic::Stroked, 0.8f); break;
        case S_MOULD: case S_BLOOD_ON_ME: case S_DIRT: if (voiceWait < 0.4f) utter(Voice::Disgust, 0.25f + 0.2f * s, Topic::Filth, 0.6f); break;
        case S_FLY_NEAR: if (voiceWait < 0.4f) utter(Voice::Disgust, 0.25f, Topic::Fly, 0.6f); break;
        case S_DARK: if (voiceWait < 0.6f) utter(Voice::Gasp, 0.3f, Topic::Dark, 0.9f); break;
        case S_POCKETED: utter(Voice::Gasp, 0.35f, Topic::Pocket, 1); break;
        case S_HOME: utter(Voice::Gasp, 0.35f, Topic::NewHome, 0.9f); break;
        case S_MANAGER: if (voiceWait < 0.6f) utter(Voice::Gasp, 0.2f, Topic::Boss, 0.9f); break;
        case S_SICK: utter(Voice::Moan, 0.3f, Topic::Sick, 0.7f); break;
        case S_MOCKED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Whimper, 0.35f, Topic::InsultBack, 0.8f); break;
        case S_ROBBED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.5f, Topic::Bullied, 0.6f); break;
        case S_HELPED: case S_COMFORTED: if (voiceWait < 1.2f) utter(Voice::Sigh, 0.3f, Topic::HelpBack, 0.9f); break;
        case S_ROOM_GOT: utter(Voice::Boast, 0.45f, Topic::Mine, 0.8f); break;
        case S_ROOM_LOST: utter(m.trait[TEMPER] > 0.45f ? Voice::Angry : Voice::Sob, 0.65f, Topic::RoomLost, 0.85f); break;
        case S_CANT_CLIMB: if (voiceWait < 1.5f) utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.5f, Topic::NoArms, 0.8f); break;
        case S_ARMED: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.35f + 0.35f * s, Topic::Disarm, 0.65f); break;
        case S_STABBED: reel = 1, utter(Voice::Scream, 1.15f, Topic::Stabbed, 0.6f); break;
        case S_GLASS_TAP: if (voiceWait < 0.9f) utter(m.dread() > 0.35f ? Voice::Gasp : Voice::Mutter, 0.3f, m.dread() > 0.35f ? Topic::HandNear : Topic::Demand, 0.6f); break;
        case S_DOOR_OPEN: if (s > 0.4f) utter(Voice::Gasp, 0.4f, Topic::Door, 0.7f); break;
        case S_COVERED: utter(Voice::Sigh, 0.35f, Topic::Calm, 0.8f); break;
        case S_YOUR_TURN: utter(m.trait[TEMPER] > 0.6f ? Voice::Angry : Voice::Plead, 0.5f, Topic::Queue, 0.75f); break;
        case S_UNSOLD: utter(m.trait[TEMPER] > 0.55f ? Voice::Angry : Voice::Sob, 0.85f, Topic::Unsold, 1); break;
        case S_BLACKOUT: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.6f, Topic::Dark, 0.7f); break;
        case S_SHAKE: if (voiceWait < 0.8f) utter(s > 0.6f ? Voice::Scream : Voice::Yelp, 0.35f + 0.4f * s, Topic::Shake, 0.6f); break;
        case S_FALL: utter(Voice::Yelp, 0.5f, Topic::Fallen, 0.3f); break;
        case S_MEMENTO: utter(Voice::Sob, 0.3f, Topic::Memento, 0.8f); break;
        case S_EYE_LOST: reel = 1, utter(Voice::Scream, 1.25f, Topic::EyeLost, 0.5f); break;
        case S_HUMILIATED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Shy, 0.9f, Topic::StripBack, 0.9f); break;
        case S_DRESSED_WOUND: if (voiceWait < 1) utter(Voice::Sigh, 0.3f, Topic::BandageBack, 0.8f); break;
        case S_HUGGED: utter(m.phys[TEARS] > 0.3f ? Voice::Sob : Voice::Sigh, 0.3f, Topic::Hug, 0.5f); break;
        case S_FRIEND_DYING: utter(Voice::Scream, 0.65f, Topic::DontDie, 0.9f); break;
        case S_FRIEND_DEAD: utter(Voice::Sob, 0.8f, Topic::GriefNo, 0.9f); break;
        case S_RESCUED: utter(Voice::Sigh, 0.4f, Topic::HelpBack, 0.9f); break;
        case S_BURGLED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.6f, Topic::Stolen, 0.95f); break;
        case S_GIFT: utter(Voice::Happy, 0.5f, Topic::GiftJoy, 0.95f); break;
        case S_GIFT_TAKEN: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.7f, Topic::GiftTaken, 0.95f); break;
        case S_VACUUM: utter(Voice::Scream, 0.9f, Topic::Vacuum, 0.6f); break;
        case S_VIRUS: if (voiceWait < 1) utter(Voice::Moan, 0.3f, Topic::Virus, 0.7f); break;
        case S_SEE_FIGHT: if (voiceWait < 0.8f && s > 0.4f) utter(Voice::Gasp, 0.25f, Topic::WatchFight, 0.4f); break;
        case S_SEE_BLOOD: if (voiceWait < 0.8f) utter(m.trait[COWARD] > 0.6f ? Voice::Scream : Voice::Gasp, 0.25f + 0.3f * s, Topic::BloodSee, 0.7f); break;
        case S_CALMED: if (voiceWait < 1) utter(Voice::Sigh, 0.25f); break;
        case S_GUN_DRAWN: utter(Voice::Gasp, 0.5f, Topic::WarnGun, 0.7f); break;
        case S_CONSOLED: if (voiceWait < 1) utter(Voice::Sob, 0.3f, Topic::ConsoleBack, 0.7f); break;
        case S_KEEPSAKE: utter(Voice::Sob, 0.3f, Topic::Keepsake, 0.9f); break;
        case S_WANTS_BOX: if (voiceWait < 0.8f) utter(Voice::Plead, 0.4f, Topic::BoxWish, 0.9f); break;
        default: break;
    }
    if (a.arousal > 0.5f) blinkWait = std::min(blinkWait, 0.05f), blink = std::min(blink, 0.6f);
}

// ------------------------------------------------------------------------------------------------- the voice
void Anim::speak(const Eraser& e, const In& in) {
    const Mind& m = e.mind;
    voiceWait -= in.dt;
    if (e.dead || in.quietTime || m.phys[AWAKE] < 0.12f) { say = Voice::None, sayForce = 0; return; }
    // beyond bearing: it comes in waves
    if (m.ordeal.tier() >= 4 && m.ordeal.t < 0.7f * m.ordeal.span) {
        const bool worst = m.ordeal.rules();
        if (sayForce > 0) { if (voiceWait <= 0) voiceWait = m.ordeal.t < 0.5f ? 0.32f : 0.9f; return; }
        if (voiceWait > 0) return;
        const float f = m.ordeal.force * m.ordeal.left();
        if (worst) utter(m.why.due(0.72f) ? Voice::Scream : Voice::Moan, 0.75f + 0.5f * f, m.ordeal.kind == Ache::Crush ? Topic::Press : m.ordeal.kind == Ache::Stab ? Topic::Stabbed : Topic::Torn, 0.30f), voiceWait = rng.range(1.0f, 2.1f);
        else utter(m.why.due(0.6f) ? Voice::Moan : m.why.due(0.5f) ? Voice::Whimper : Voice::Sob, 0.35f + 0.4f * f, Topic::Hurt, 0.35f), voiceWait = rng.range(1.6f, 3.6f);
        return;
    }
    if (sayForce > 0) { voiceWait = std::max(voiceWait, 0.6f + 0.9f * (1 - sat(sayForce))); return; }
    if (in.talking) voiceWait = std::max(voiceWait, 0.7f);
    if (voiceWait > 0) return;
    float talk = 0.35f + 0.9f * m.trait[TALKATIVE] + 0.4f * m.trait[LOUD];
    voiceWait = rng.range(2.0f, 8.0f) / talk;
    float pain = m.painTotal(), De = m.emo[DESPAIR];
    bool home = in.place == AT_HOME, pit = in.place == AT_PIT, belt = in.place == AT_BELT;
    struct C { Voice v; float w; Topic t; float words; } c[24];
    int n = 0;
    auto add = [&](Voice v, float w, Topic t = Topic::Count, float words = 0.6f) { if (w > 0.06f && n < 24) c[n++] = {v, w, t, words}; };
    if (in.place == AT_BOX && (m.show(PANIC) > 0.3f || m.show(FEAR) > 0.5f)) add(Voice::Scream, 1.5f * m.show(PANIC) + 0.3f, Topic::Panic, 0.8f);
    add(Voice::Scream, 1.6f * m.show(PANIC) - 0.5f);
    add(Voice::Moan, 1.2f * pain - 0.2f, Topic::Hurt, 0.35f);
    const float dry = m.dry > 0 ? 0.06f : 1 - 0.5f * smooth(0.6f, 1, m.wept);          // cried out
    add(Voice::Sob, (1.3f * m.phys[TEARS] - 0.15f) * dry, De > 0.5f ? Topic::GaveUp : Topic::Count, 0.25f);
    add(Voice::Whimper, (0.9f * m.show(FEAR) - 0.12f) * (0.4f + 0.6f * dry), belt ? Topic::Queue : in.handNear > 0.25f && m.dread() > 0.3f ? Topic::HandNear : Topic::Count, 0.5f);
    add(in.held ? Voice::Beg : Voice::Plead, in.handNear > 0.3f ? m.show(FEAR) * (0.4f + m.trait[COWARD]) - 0.1f : 0, Topic::Plead, 0.8f);
    add(Voice::Angry, 1.0f * m.show(ANGER) + 0.8f * m.show(RAGE) - 0.15f, m.dread() > 0.4f && in.handNear > 0.1f ? Topic::Hate : Topic::Count, 0.5f);
    add(Voice::Taunt, 0.7f * m.show(CONTEMPT) + 0.3f * m.show(SWAGGER) - 0.12f);
    add(Voice::Laugh, 0.7f * m.show(JOY) - 0.3f + 0.3f * m.show(CONTEMPT) * m.trait[HUMOUR]);
    add(Voice::Happy, 0.8f * m.show(JOY) - 0.2f, in.place == AT_BOX ? Topic::Boxed : Topic::Count, 0.5f);
    add(Voice::Boast, 0.8f * m.show(SWAGGER) * m.trait[PRIDE] - 0.1f, Topic::Boast, 1);
    add(Voice::Sigh, 0.6f * De + 0.3f * m.phys[FATIGUE] - 0.1f, De > 0.45f ? Topic::GaveUp : Topic::Count, 0.4f);
    add(Voice::Sigh, 0.55f * m.show(BOREDOM) - 0.1f, Topic::Bored, 0.8f);
    add(Voice::Disgust, 0.6f * m.show(DISGUST) - 0.15f, Topic::Filth, 0.5f);
    add(Voice::Mutter, 0.10f + 0.3f * m.quirk[Q_MUTTER] + 0.4f * m.phys[DEMENTIA], m.phys[DEMENTIA] > 0.3f ? Topic::Muddled : Topic::Mutter, 1);
    add(Voice::Sigh, (home || pit) && !e.dead ? 0.35f * m.need[N_PRIVACY] - 0.05f : 0, Topic::Alone, 1);
    add(Voice::Mutter, home && in.handNear < 0.2f ? 0.22f * m.trait[GREED] * m.need[N_FOOD] : 0, Topic::Demand, 1);
    add(Voice::Moan, 0.7f * m.phys[STIFFNESS] - 0.15f, Topic::Old, 0.9f);
    add(Voice::Moan, 0.8f * e.ill - 0.15f, Topic::Sick, 0.8f);
    add(Voice::Effort, in.lying && !in.held ? 0.45f * (1 - De) : 0, Topic::Fallen, 0.75f);
    if (m.quirk[Q_HUM] > 0 && m.valence() > 0) add(Voice::Hum, 0.4f * m.quirk[Q_HUM], Topic::Hum, 1);
    // what is heard belongs to what is seen
    const MienDef& look = mienDef(mien);
    for (int i = 0; i < n; i++) {
        const Voice k = c[i].v;
        const bool glad = k == Voice::Laugh || k == Voice::Happy || k == Voice::Boast || k == Voice::Hum || k == Voice::Taunt, sore = k == Voice::Sob || k == Voice::Whimper || k == Voice::Scream || k == Voice::Beg || k == Voice::Plead || k == Voice::Moan;
        if (int(k) == look.voice) c[i].w *= 2.2f;
        else if (glad && (look.mood == Mood::Fear || look.mood == Mood::Sad || look.mood == Mood::Pain || look.mood == Mood::Numb)) c[i].w *= 0.1f;
        else if (sore && (look.mood == Mood::Joy || look.mood == Mood::Cheek || look.mood == Mood::Anger)) c[i].w *= 0.12f;
        else if (k == Voice::Angry && (look.mood == Mood::Sad || look.mood == Mood::Numb || look.mood == Mood::Joy)) c[i].w *= 0.25f;
    }
    // the strongest reason is heard, unless it has only just been; and nothing at all when none is strong
    int best = -1;
    float top = 0;
    for (int i = 0; i < n; i++) if (const float s = c[i].w * (0.45f + 0.55f * m.why.fresh(uint32_t(c[i].v) * 64u + uint32_t(c[i].t) * 0x9E3779B1u + 77)); s > top) top = s, best = i;
    float quietness = 0.40f * (1 - m.arousal()) + 0.5f * De;
    if (best < 0 || m.why.due(quietness * (1 - 0.6f * sat(top)))) return;
    m.why.done(uint32_t(c[best].v) * 64u + uint32_t(c[best].t) * 0x9E3779B1u + 77);
    for (int i = best; i <= best; i++)
        {
            utter(c[i].v, clampf(0.14f + 0.45f * c[i].w + 0.2f * (m.trait[LOUD] - 0.5f), 0.08f, 0.9f), c[i].t, c[i].words * (0.5f + 0.7f * m.trait[TALKATIVE]));
            break;
        }
}

// -------------------------------------------------------------------------------------------- one face at a time
void Anim::chooseMien(const Eraser& e, const In& in) {
    const Mind& m = e.mind;
    mienT += in.dt, mienHold -= in.dt;
    if (e.dead) return;
    if (in.quietTime && m.phys[AWAKE] < 0.4f) { if (mien != Mien::Asleep) mien = Mien::Asleep, mienT = 0, pairT = 0; return; }
    Inner x;
    auto v = [&](Emo k) { return m.show(k); };
    x.F = v(FEAR), x.P = v(PANIC), x.A = v(ANGER), x.R = v(RAGE), x.S = v(SHAME), x.G = v(DISGUST), x.Sa = v(SADNESS), x.Gr = v(GRIEF), x.J = v(JOY), x.H = v(HOPE), x.Sw = v(SWAGGER);
    x.C = v(CONTEMPT), x.B = v(BOREDOM), x.I = v(INTEREST), x.Cr = v(CRAVING), x.E = v(ENVY), x.De = m.emo[DESPAIR], x.Re = v(RELIEF), x.Lo = v(LONELY);
    x.pain = sat(m.painTotal() * 1.05f), x.scum = m.scum(), x.coward = m.trait[COWARD], x.temper = m.trait[TEMPER], x.jumpy = m.trait[JUMPY], x.greed = m.trait[GREED], x.pride = m.trait[PRIDE], x.humour = m.trait[HUMOUR];
    x.near = in.handNear, x.tears = m.phys[TEARS], x.sick = std::max(m.phys[NAUSEA], 0.7f * e.ill), x.tired = m.phys[FATIGUE], x.awake = m.phys[AWAKE], x.high = m.high, x.arousal = m.arousal(), x.dizzy = dizzy, x.mouthBlood = sat(gore);
    x.guilt = in.guilt, x.plot = in.plot, x.gloat = in.gloat, x.hate = in.hate, x.fond = in.fond;
    poker = in.poker;
    if (poker > 0) {
        // nothing hurts, nothing is wrong: only the smile is a little too wide
        const float k = 1 - 0.85f * poker;
        for (float* q : {&x.F, &x.P, &x.A, &x.S, &x.Sa, &x.Gr, &x.pain, &x.tears, &x.guilt}) *q *= k;
        x.J += 0.25f * poker, x.wish = seedFloat(e.seed + uint64_t(t * 0.25f)) > 0.5f ? Mien::Innocent : Mien::Smile;
    }
    const auto& fo = m.traffic.focus();
    const Stim w = fo.ev.type;
    const float fresh = m.traffic.busy() ? sat(1 - fo.age / std::max(fo.dwell * 1.4f, 0.3f)) * fo.ev.strength : 0;
    if ((w >= S_SEE_THROWN && w <= S_SEE_DEATH) || w == S_SEE_CORPSE || w == S_BANG) x.witness = fresh, x.gloat = std::max(x.gloat, fresh * m.show(CONTEMPT) * sat(1.2f - 1.6f * m.trait[EMPATHY]));
    if (w == S_SCISSORS_NEAR || w == S_PRESS_NEAR || w == S_CHUTE_NEAR || w == S_KNIFE_NEAR || w == S_AIMED || w == S_SWEEP) x.plea = std::max(fresh, 0.4f);
    x.naked = e.naked(), x.frozen = m.traffic.flow() == Flow::Frozen, x.away = m.traffic.flow() == Flow::Dissociated;
    x.nerve = m.nerve(), x.ordeal = m.ordeal, x.seed = e.seed, x.wish = in.wish;
    if (in.order.left > 0) x.order = in.order.act, x.urge = in.order.urge;
    if (in.sleeveTug > 0) x.S = std::max(x.S, 0.6f);
    float s[MIENS];
    weigh(x, s);
    if (in.may) for (int i = 0; i < MIENS; i++) if (!in.may[i]) s[i] -= 6;            // one heart, one face
    if (in.may && !in.may[size_t(mien)]) mienHold = 0;
    int b = 0;
    for (int i = 1; i < MIENS; i++) if (s[i] > s[b]) b = i;
    mienScore = s[b];
    const Mien best = Mien(b);
    if (best == mien) return;
    // A face stays for a moment, unless something clearly stronger comes along.
    const MienDef &was = mienDef(mien), &to = mienDef(best);
    const float edge = s[b] - s[size_t(mien)];
    const bool sudden = to.mood == Mood::Pain || to.mood == Mood::Off || best == Mien::Terror || best == Mien::Panic || best == Mien::Shocked || best == Mien::Horror;
    if (mienHold > 0 && edge < (sudden ? 0.18f : 0.45f)) return;
    if (edge < 0.05f && was.mood != Mood::Pain) return;
    mien = best, mienT = 0, pairT = 0;
    // pain does not hold still: it pulls the face about
    mienHold = to.mood == Mood::Pain ? (m.ordeal.t < 0.5f ? 0.16f : rng.range(0.45f, 1.3f)) : rng.range(0.7f, 2.2f) * (1 + 0.8f * m.stiff());
}

// ------------------------------------------------------------------------------------------------- the arms
// Gestures that belong to nobody but the one who makes them: they have no goal to meet, so they may be large or small, quick or slow.
static bool roams(Act a) {
    switch (a) {
        case Act::RubHands: case Act::Scratch: case Act::RubArm: case Act::WringHands: case Act::DrumFingers: case Act::NibbleNails: case Act::TugCollar: case Act::Wave: case Act::Shrug: case Act::Beckon: case Act::FingerWag:
        case Act::MoneyRub: case Act::ChestThump: case Act::Dance: case Act::ShakeFist: case Act::ChinRub: case Act::Supplicate: case Act::Beg: case Act::Cheer: case Act::SlowClap: case Act::Clap: case Act::ArmsWide: case Act::FistPump:
        case Act::TalkHands: case Act::TalkSelf: case Act::TapHead: case Act::Sway: case Act::Flex: case Act::ShooAway: case Act::CountFingers: case Act::Dust: case Act::ArmsToHeaven: case Act::PoundGround: case Act::PalmsOut: case Act::RubSpot:
        case Act::Fan: case Act::Conduct: case Act::March: case Act::ShadowBox: case Act::WaveBoth: case Act::Juggle: case Act::Swim: case Act::Balance: case Act::Bless: case Act::Cradle: return true;
        default: return false;
    }
}
void Anim::chooseActs(const Eraser& e, const EraserGpu& g, const In& in) {
    const Mind& m = e.mind;
    const MienDef& d = mienDef(mien);
    pairT -= in.dt;
    const bool ordered = in.order.left > 0 && in.order.act != Act::Count;
    const bool has[2] = {e.arm[0].cut > 0.5f && e.arm[0].nerve > 0.3f, e.arm[1].cut > 0.5f && e.arm[1].nerve > 0.3f};
    if (pairT <= 0) {
        // the hands say what the face says
        int k = 0;
        float top = -9;
        for (int i = 0; i < 3; i++) {
            const uint32_t q = (uint32_t(mien) * 4 + uint32_t(i)) * 0x9E3779B1u + 5;
            if (const float s = 0.6f * m.why.lean(q) + 0.9f * m.why.fresh(q); s > top) top = s, k = i;
        }
        m.why.done((uint32_t(mien) * 4 + uint32_t(k)) * 0x9E3779B1u + 5);
        pairI = k, lead = m.why.lean(0x1EF7u) > 0.42f ? 1 : -1;
        pairT = m.why.pause(1.2f, 3.4f) * (d.mood == Mood::Numb ? 2.4f : d.mood == Mood::Pain ? 0.7f : 1.f) * (1 + m.stiff());
        if (m.ordeal.kind != Ache::None && d.mood == Mood::Pain) {
            if (m.ordeal.part == P_LEFT || m.ordeal.part == P_ARM_L) lead = m.ordeal.part == P_ARM_L && !has[0] ? -1 : 1;
            if (m.ordeal.part == P_RIGHT || m.ordeal.part == P_ARM_R) lead = m.ordeal.part == P_ARM_R && !has[1] ? 1 : -1;
        }
        if (!has[lead > 0 ? 0 : 1] && has[lead > 0 ? 1 : 0]) lead = -lead;
    }
    Act want[2] = {d.pair[pairI][0], d.pair[pairI][1]};
    const float res = m.resistance();
    const bool gone = d.mood == Mood::Numb || d.mood == Mood::Off || m.phys[AWAKE] < 0.2f, torn = m.ordeal.rules();
    // wounds are held, not rubbed, once they bleed
    if (d.mood == Mood::Pain && e.bleeding() < 0.03f)
        for (Act& a : want) if (a == Act::HoldWound || a == Act::PressWound || a == Act::ClutchStump) a = Act::RubSpot;
    bool now = false;
    if (gone) {
        if (in.held || in.airborne) want[0] = want[1] = Act::Limp;
    } else if (in.sleeveTug > 0) want[0] = want[1] = Act::HoldSleeve, now = true;
    else if (chew > 0) want[0] = want[1] = Act::Eat;
    else if (in.airborne && !ordered) want[0] = want[1] = (e.id + int(t)) & 1 && m.arousal() > 0.3f ? Act::Flail : Act::Brace, now = true;
    else if (in.held && res > 0.18f && !torn) {
        const bool swap = std::fmod(t * 0.45f + 0.37f * float(e.id), 1.f) < 0.5f;
        if (d.mood == Mood::Anger) want[0] = want[1] = swap ? Act::Punch : Act::PushAway;
        else if (d.mood == Mood::Pain) want[1] = Act::PushAway;
        else if (d.mood == Mood::Shame) want[1] = Act::HideBody;
        else if (d.mood != Mood::Joy && d.mood != Mood::Cheek && !(mien == Mien::Begging && res < 0.6f) && mien != Mien::Frozen) want[0] = want[1] = res > 0.55f && swap ? Act::Flail : Act::PushAway;
    } else if (in.lying && !ordered && (d.mood == Mood::Calm || d.mood == Mood::Cheek || d.mood == Mood::Joy)) want[0] = want[1] = Act::Hang;
    if (e.naked() && !gone && !ordered && !torn && d.mood != Mood::Pain && m.show(SHAME) > 0.35f) want[1] = Act::HideBody;
    if (ordered) {
        // what it has set out to do goes before what it feels, unless the feeling is overwhelming
        const float need = torn ? 1.45f : gone ? 0.95f : clampf(0.8f * mienScore, 0.2f, 1.05f);
        if (in.order.urge >= need) want[0] = want[1] = in.order.act, now = true;
    }
    if (in.boxed) for (Act& a : want) if (a == Act::Flail || a == Act::PushAway || a == Act::Brace) a = Act::PalmsOut;
    int ld = lead;
    if (ordered && want[0] == in.order.act) {
        const float x = body::toLocal(g, in.order.target).x;
        ld = x >= 0 ? 1 : -1;
        if (in.order.act == Act::Stab || in.order.act == Act::Punch || in.order.act == Act::Climb || in.order.act == Act::Crawl || in.order.act == Act::SwingArms || in.order.act == Act::Eat || in.order.act == Act::Rip) ld = 1;
        if (in.order.act == Act::Aim && in.armed >= 0) ld = in.armed ? -1 : 1;
        if (in.order.arm) ld = in.order.arm;
        if (!has[ld > 0 ? 0 : 1] && has[ld > 0 ? 1 : 0]) ld = -ld;
    }
    leadNow_ = ld;
    for (int s = 0; s < 2; s++) {
        // no hand runs like a clock: it hurries, tires, stops, and goes on
        if (roams(act[s])) {
            if ((spell[s] -= in.dt) <= 0) pause[s] = pause[s] > 0 ? 0.f : 1.f, spell[s] = pause[s] > 0 ? rng.range(0.25f, 1.3f) * (1.2f - 0.6f * m.arousal()) : rng.range(0.9f, 3.2f) * (0.7f + 0.8f * m.arousal());
        } else pause[s] = 0;
        actT[s] += in.dt * tempo[s] * (1 + 0.18f * noise1(t * 0.7f, uint32_t(e.id) * 5 + uint32_t(s))) * (pause[s] > 0 ? 0.10f : 1.f) * (talk > 0.05f && (act[s] == Act::TalkHands || act[s] == Act::TalkSelf || act[s] == Act::CountFingers || act[s] == Act::PalmsOut || act[s] == Act::ShakeFist) ? 0.25f + 1.5f * std::sqrt(sat(voiceLevel)) + 1.2f * stress : 1.f), dwell[s] -= in.dt;
        const bool dead = e.arm[size_t(s)].nerve <= 0.3f && !e.dead;       // nothing gets through to it: it hangs there
        const Act w = dead ? Act::Limp : want[(s ? -1 : 1) * ld > 0 ? 0 : 1];
        if (w != act[s] && (dead || now || dwell[s] <= 0)) {
            act[s] = w, actT[s] = rng.range(0, 0.12f), dwell[s] = rng.range(0.22f, 0.5f) * (1 + m.stiff());
            const bool own = roams(w);
            tempo[s] = own ? clampf((0.70f + 0.28f * m.trait[VIGOUR] + 0.55f * m.arousal() - 0.30f * m.stiff() - 0.22f * m.phys[FATIGUE]) * rng.range(0.85f, 1.18f), 0.45f, 1.7f) : 1.f;
            reach[s] = own ? clampf((0.74f + 0.22f * m.trait[LOUD] + 0.18f * m.trait[BRAVADO] + 0.25f * m.arousal() - 0.25f * m.trait[COWARD] * m.emo[FEAR]) * rng.range(0.9f, 1.12f), 0.6f, 1.25f) : 1.f;
            spell[s] = rng.range(0.9f, 2.6f), pause[s] = 0;
        }
    }
}

// ------------------------------------------------------------------------------------------------- the face
void Anim::faceTargets(const Eraser& e, const In& in, FaceGpu& f) const {
    const Mind& m = e.mind;
    const MienDef &d = mienDef(mien), &c = mienDef(Mien::Calm);
    auto v = [&](Emo x) { return m.show(x); };
    const float F = v(FEAR), P = v(PANIC), A = v(ANGER), R = v(RAGE), S = v(SHAME), J = v(JOY), I = v(INTEREST), Cr = v(CRAVING), De = m.emo[DESPAIR];
    const float tr = m.phys[TREMOR], cry = m.phys[TEARS], old = m.phys[STIFFNESS], dem = m.phys[DEMENTIA], awake = m.phys[AWAKE];
    // Some show everything, some almost nothing; age and exhaustion flatten the face.
    float amp = (0.80f + 0.38f * m.trait[DRAMA]) * (1 - 0.42f * old - 0.18f * m.phys[FATIGUE]);
    if (m.quiet && !m.snapped && d.mood != Mood::Pain && mien != Mien::Panic) amp *= 0.62f;
    // pain is not restrained by anything, and the worst of it pulls the face further than any mood could
    if (d.mood == Mood::Pain) amp = std::max(amp, 0.90f) * (0.95f + 0.09f * float(m.ordeal.tier()) * (m.ordeal.kind == Ache::None ? 0.f : 0.5f + 0.5f * m.ordeal.force));
    if (d.mood == Mood::Off || d.mood == Mood::Numb) amp = 1;
    amp = clampf(amp, 0.3f, d.mood == Mood::Pain ? 1.40f : 1.12f);
    auto mix = [&](const float (MienDef::*row)[4], int i) { return lerp((c.*row)[i], (d.*row)[i], amp); };
    const float n1 = noise1(t * 0.7f, uint32_t(e.id) * 3), n2 = noise1(t * 0.9f, uint32_t(e.id) * 5 + 1);
    const float throb = d.mood == Mood::Pain ? 0.10f * std::sin(t * 5.3f + float(e.id)) + 0.12f * pulse : 0;
    const float side = seedFloat(e.seed + 5) > 0.5f ? 1.f : 0.f;       // its favourite corner of the mouth
    const float still = mien == Mien::Frozen ? 0.1f : 1.f;
    for (int s = 0; s < 2; s++) {
        const float fav = s == int(side) ? 1.f : 0.f;
        float open = mix(&MienDef::eye, 0) - 0.18f * m.phys[FATIGUE] - 0.16f * old + 0.03f * n1 * still - 0.10f * swell;
        float low = mix(&MienDef::eye, 1), squint = mix(&MienDef::eye, 3) + throb;
        const float wink = mix(&MienDef::odd, 1) * fav;
        open = lerp(open, 0.02f, wink), squint = lerp(squint, 0.75f, 0.6f * wink), low = lerp(low, 0.6f, wink);
        open = lerp(open, 0.05f, smooth(0.42f, 0.12f, awake));
        f.lid[s] = {clampf(open, 0, 1.15f), sat(low), clampf(mix(&MienDef::eye, 2), -1, 1), sat(squint)};
        f.brow[s] = {clampf(mix(&MienDef::brow, 0) + 0.55f * fav * mix(&MienDef::odd, 2) + 0.05f * n2 * still - 0.08f * old, -1, 1), clampf(mix(&MienDef::brow, 1), -1, 1), sat(mix(&MienDef::brow, 2) + 0.8f * throb), sat(mix(&MienDef::brow, 3))};
        f.eye[s] = {clampf(0.44f + 0.15f * I + 0.15f * Cr + 0.1f * S - 0.24f * P - 0.16f * F - 0.08f * R + 0.30f * m.high + (d.mood == Mood::Pain ? -0.12f : 0.f) + 0.15f * (e.dead ? 1.f : 0.f), 0.15f, 0.9f), eyeRed, cry, sat(swell + 0.7f * e.bruise * fav)};
    }
    const float env = sat(voiceLevel);
    float open = std::max(0.f, mix(&MienDef::mouth, 0) + 0.6f * throb) * (d.mood == Mood::Pain ? 0.98f : d.mood == Mood::Fear ? 0.80f : 0.9f) + 0.95f * env + 0.10f * m.phys[BREATH] * m.phys[ADRENALINE] * still + 0.10f * dem;
    const float chewing = chew > 0 ? 0.22f + 0.22f * std::sin(t * 15) : 0;
    // Words: every sound has its own mouth. What the face feels stays visible in it, but lips that say "m" are closed, however frightened it is.
    const float feltOpen = std::max(0.f, mix(&MienDef::mouth, 0)), push = 0.45f + 0.75f * std::sqrt(env);
    open = lerp(open, clampf(lipsNow.x * push * (1 + 0.35f * feltOpen) + 0.22f * feltOpen * sat(lipsNow.x * 3), 0, 1.25f), talk);
    f.mouth0 = {clampf(std::max(open, chewing), 0, d.mood == Mood::Pain || mien == Mien::Roar ? 1.32f : 1.12f), sat(mix(&MienDef::mouth, 1) + lerp(0.12f * env, lipsNow.y, talk)), clampf(mix(&MienDef::mouth, 2) - 0.10f * old, -1, 1), sat(lerp(mix(&MienDef::mouth, 3) - 0.4f * env, 0.35f * mix(&MienDef::mouth, 3) + lipsNow.z, talk))};
    const float shut = 1 - 0.6f * sat(env * 1.6f), sn = mix(&MienDef::more, 0), crook = mix(&MienDef::odd, 0);
    f.mouth1 = {sat(sn * (side < 0.5f ? 1.f : 1 - 0.8f * crook)), sat(sn * (side > 0.5f ? 1.f : 1 - 0.8f * crook)), sat(mix(&MienDef::more, 1) * shut), clampf(d.more[2] > 1 ? d.more[2] * smooth(0.f, 0.25f, mienT) : mix(&MienDef::more, 2) + 0.2f * dem, 0, 2)};
    if (lick > 0) f.mouth0.x = std::max(f.mouth0.x, 0.42f + 0.12f * std::sin(t * 9)), f.mouth1.w = 1.7f, f.mouth1.z = 0;
    f.mouth2 = {sat(mix(&MienDef::more, 3)), (side > 0.5f ? 1.f : -1.f) * sat(0.75f * crook), (0.5f * R * n2 + 0.4f * dem * n1) * still + (mien == Mien::Contorted ? 0.8f * n2 : 0.f) + (chew > 0 ? 0.6f * std::sin(t * 7.5f) : 0.f), sat(0.9f * mix(&MienDef::odd, 3) * (0.45f + 0.8f * tr) + 0.35f * tr)};
    const float pain = sat(m.painTotal() * 1.1f);
    // agony drives the blood into the face until the moment it leaves it
    const float hot = d.mood == Mood::Pain && m.ordeal.tier() < 5 ? sat(0.35f * d.mouth[0] + 0.40f * d.eye[3] + 0.25f * d.more[1]) * (0.45f + 0.55f * pain) : 0.f;
    f.skin0 = {sat(0.95f * flush + 1.05f * S + 0.25f * A + 0.35f * R + 0.15f * J + 0.3f * m.high + 0.75f * hot + 0.8f * e.health.sign(&plague::Kind::heat)), sat(0.45f * F + 0.55f * P + 1.4f * (1 - e.blood) + 0.35f * e.ill + 0.2f * De + (m.ordeal.tier() >= 4 ? 0.35f : 0.f)), m.phys[SWEAT], sat(0.7f * cry + 0.35f * eyeRed + 0.3f * S + 0.35f * pain)};
    f.skin1 = {sat(1.15f * old + 0.35f * e.wear), sat(e.ill * 0.9f + m.phys[INFECTION] * 0.6f + 0.6f * e.rot), e.bruise, sat(0.8f * R + 0.3f * A + (in.held ? 0.35f * m.resistance() : 0.f) + (d.mood == Mood::Pain ? 0.55f * mix(&MienDef::more, 1) + 0.45f * d.mouth[0] : 0.f))};
    f.mark = {sat(e.dirt * 1.2f), sat(e.black * e.fedDays * 0.5f), e.wear, e.dead ? 1.f : 0.f};
    f.gore = {sat(1.3f * e.mouth), sat(1.2f * e.eyes - (side < 0.5f ? 0.f : 0.25f)), sat(1.2f * e.eyes - (side < 0.5f ? 0.25f : 0.f)), 0};
    if (e.dead) {
        for (int s = 0; s < 2; s++) f.lid[s] = {0.42f + 0.2f * seedFloat(e.seed + uint64_t(s)), 0.05f, -0.1f, 0}, f.brow[s] = {-0.05f, 0.25f, 0.05f, 0.2f}, f.eye[s] = {0.72f, 0.35f, 0, swell};
        f.mouth0 = {0.22f, 0.5f, -0.3f, 0}, f.mouth1 = {0, 0, 0, 0.25f}, f.mouth2 = {0.1f, 0.3f, 0.5f, 0}, f.skin0 = {0, 0.9f, 0, 0.2f};
    }
}

static void ease(vec4& a, const vec4& b, float k) { a = lerp(a, b, k); }

// ----------------------------------------------------------------------------------------------- every frame
void Anim::update(Eraser& e, EraserGpu& g, const In& in) {
    Mind& m = e.mind;
    float dt = in.dt;
    t += dt;
    chew = std::max(0.f, chew - dt), lick = std::max(0.f, lick - dt), reel = std::max(0.f, reel - 1.6f * dt), gore = std::max(0.f, gore - dt), dizzy = std::max(0.f, dizzy - 0.28f * dt);
    // ---- the mouth goes after the sounds it is making
    {
        const bool words = mouth.lips > 0;
        talk = approach(talk, words ? 1.f : 0.f, words ? 30.f : 5.f, dt), stress = approach(stress, mouth.beat, 22, dt);
        static constexpr vec3 TO[] = {{0.06f, 0, 0}, {1.0f, 0.10f, 0}, {0.26f, 0.42f, 0}, {0.22f, -0.28f, 0.85f}, {0.55f, 0.28f, 0}, {0.62f, -0.14f, 0.62f}, {0, 0.02f, 0.05f}, {0.12f, 0.02f, 0.08f}, {0.20f, 0.16f, 0}};       // voice::Lips
        const vec3 to = TO[mouth.lips < 9 ? mouth.lips : 0];
        const float k = 1 - std::exp(-dt * (to.x < lipsNow.x ? 34.f : 24.f));
        lipsNow += (to - lipsNow) * k;
    }
    chooseMien(e, in);
    const MienDef& look = mienDef(mien);
    float slow = 1 - 0.62f * m.phys[STIFFNESS] - 0.25f * m.phys[FATIGUE];
    float tr = e.dead ? 0 : m.phys[TREMOR];
    vec3 down = body::dirLocal(g, {0, -1, 0});

    // ---- breath and pulse
    float br = (0.22f + 0.95f * m.phys[BREATH] * m.phys[BREATH]) * (e.dead ? 0.f : 1.f);
    breath += dt * br;
    float hr = e.dead ? 0 : (1.05f + 2.3f * m.phys[HEART]) * smooth(0.03f, 0.35f, e.organs.pump);
    beat += dt * hr;
    float bp = beat - std::floor(beat);
    pulse = e.dead ? 0 : std::exp(-sq((bp - 0.08f) / 0.05f)) + 0.6f * std::exp(-sq((bp - 0.27f) / 0.06f));
    if (e.dead) breath = 0.75f;                                 // the last breath is out
    float bw = std::sin(breath * 2 * PI);
    float sob = m.phys[TEARS] > 0.35f ? std::pow(std::max(0.f, std::sin(t * 9.f)), 3.f) * smooth(-0.2f, 0.5f, noise1(t * 0.6f, uint32_t(e.id) + 40)) * m.phys[TEARS] : 0;

    // ---- eyes
    vec3 headLocal{0, 58, 8};
    auto aim = [&](vec3 world) {
        vec3 d = normalize(body::toLocal(g, world) - headLocal);
        float z = std::max(d.z, 0.18f);
        return vec2{clampf(d.x / z * 0.95f, -1.25f, 1.25f), clampf(d.y / z * 0.95f, -1, 1)};
    };
    float panic = m.emo[PANIC], dem = m.phys[DEMENTIA];
    gazeHold -= dt;
    if (gazeHold <= 0 && !e.dead) {
        float pull = in.lookPull * (1 - 0.6f * dem) * look.look[1];
        if (m.traffic.flow() == Flow::Dissociated) pull = 0;
        if (m.why.due(pull)) {
            gazeTo = aim(in.look);
            glance = 1;
            // ashamed ones look away from whoever is watching
            if (m.show(SHAME) > 0.35f && m.why.due(m.show(SHAME))) gazeTo = {gazeTo.x > 0 ? -0.8f : 0.8f, -0.65f}, glance = 0;
            gazeHold = rng.range(0.25f, 1.1f) * (1 - 0.6f * panic);
        } else if (look.look[1] < 0.35f || (look.mood == Mood::Pain && m.why.due(0.6f))) {      // sees nothing of what is around it
            gazeTo = {(look.mood == Mood::Pain ? 0.35f : 0.15f) * rng.normal(), look.look[0] + 0.06f * rng.normal()}, glance = 0, gazeHold = look.mood == Mood::Pain ? rng.range(0.2f, 0.9f) : rng.range(1.5f, 5);
        } else if (m.emo[DESPAIR] > 0.6f || m.traffic.flow() == Flow::Dissociated) {
            gazeTo = {0.15f * rng.normal(), -0.45f + 0.1f * rng.normal()}, glance = 0, gazeHold = rng.range(1.5f, 5);
        } else {
            gazeTo = {0.45f * rng.normal(), -0.05f + 0.7f * look.look[0] + 0.22f * rng.normal()}, glance = 0;
            if (m.quirk[Q_SIDE_EYE] > 0 && m.why.due(0.3f)) gazeTo.x = gaze.x < 0 ? 1.f : -1.f;
            gazeHold = rng.range(0.4f, 2.6f) * (1 - 0.75f * panic);
        }
        gazeHold *= 1 + 1.2f * m.phys[STIFFNESS];
        if (length(gazeTo - gaze) > 0.9f && rng.chance(0.5f)) blinkWait = 0;
    } else if (glance == 1 && !e.dead) gazeTo = aim(in.look);           // smooth pursuit
    float sacc = 1 - std::exp(-dt * (glance == 1 && length(gazeTo - gaze) < 0.3f ? 18.f : 42.f) * (1 - 0.6f * m.phys[STIFFNESS]));
    if (dizzy > 0.25f && !e.dead) gazeTo = {0.55f * std::cos(t * 5.5f) * dizzy, 0.35f * std::sin(t * 5.5f) * dizzy}, glance = 0, gazeHold = 0.2f;
    if (mien == Mien::RolledEyes) gazeTo.y = 1.7f, glance = 0;
    if (!e.dead) gaze = gaze + (gazeTo - gaze) * sacc;
    float jx = 0.02f * noise1(t * 7, 91u + uint32_t(e.id)) * (1 + 4 * tr), jy = 0.02f * noise1(t * 7, 92u + uint32_t(e.id)) * (1 + 3 * tr);

    // ---- blinking
    blinkWait -= dt;
    if (blinkWait <= 0 && !e.dead) {
        blink = std::max(0.f, blink - dt * 13 * slow);
        if (blink <= 0) blinkWait = rng.range(1.2f, 5.5f) * (m.quirk[Q_BLINKER] > 0 ? 0.35f : 1.f) * (panic > 0.5f ? 2.2f : 1.f) * (m.phys[TEARS] > 0.3f ? 0.45f : 1.f) + 0.2f;
    } else blink = std::min(1.f, blink + dt * 8 * slow);
    if (e.dead) blink = 1;

    eyeRed = approach(eyeRed, sat(0.75f * m.phys[TEARS] + 0.35f * m.emo[RAGE] + 0.3f * m.phys[FATIGUE] + 0.4f * m.phys[INFECTION] + 0.25f * e.ill), 0.06f, dt);
    swell = approach(swell, sat(0.35f * flush + 0.55f * m.phys[TEARS] + 0.2f * m.phys[INFLAMED]), 0.03f, dt);

    // ---- muscles move at their own speed
    FaceGpu f = face;
    faceTargets(e, in, f);
    float quick = 1 - std::exp(-dt * (look.mood == Mood::Pain ? 24.f : 7 + 13 * m.arousal()) * slow), mk = 1 - std::exp(-dt * 26);
    for (int s = 0; s < 2; s++) {
        vec4 l = f.lid[s];
        ease(face.lid[s], l, quick), ease(face.brow[s], f.brow[s], quick * 0.8f), ease(face.eye[s], f.eye[s], quick * 0.4f);
        face.gaze[s] = {gaze.x + jx, gaze.y + jy};
        if (const Eye& y = e.eye[size_t(1 - s)]; y.gone) face.eye[s].x = -1 - y.healed, face.lid[s] = {0.72f - 0.50f * y.healed + 0.06f * noise1(t * 9, 71), 0.12f, -0.12f, 0.25f * (1 - y.healed)};
        else if (face.eye[s].x < 0) face.eye[s].x = 0.4f;
        // a lazy eye in the demented, convergence on what is near
        if (dem > 0.2f) face.gaze[s].x += (s ? 0.25f : -0.1f) * dem;
        if (glance == 1 && in.lookPull > 0.4f) face.gaze[s].x += (s == 0 ? 0.07f : -0.07f);
    }
    ease(face.mouth0, f.mouth0, std::max(quick, voiceLevel > 0.02f || talk > 0.1f ? 1 - std::exp(-dt * 45) : 0.f)), ease(face.mouth1, f.mouth1, quick), ease(face.mouth2, f.mouth2, quick * 0.8f);
    float colour = 1 - std::exp(-dt * 1.6f);
    ease(face.skin0, f.skin0, colour), ease(face.skin1, f.skin1, colour), ease(face.gore, f.gore, quick * 0.35f), face.mark = f.mark;
    face.geo.y = e.look.eye * (1 + 0.05f * m.emo[PANIC]);
    blush = face.skin0.x, sweat = face.skin0.z;

    // ---- arms
    floorY = in.floor;
    if (!e.dead) chooseActs(e, g, in);
    else act[0] = act[1] = Act::Limp;
    vec3 hl = body::toLocal(g, in.hand), ol = body::toLocal(g, in.order.target), ol2 = body::toLocal(g, in.order.target2);
    // where it hurts most: the freshest wound, or the spot that was struck
    static const vec3 SPOT[PART_COUNT] = {{0, 66, 8}, {0, 54, 8}, {6, 58, 8}, {0, 40, 8}, {0, 26, 8}, {0, 10, 8}, {15, 38, 3}, {-15, 38, 3}, {9, 44, -8}, {18, 38, 5}, {-18, 38, 5}, {0, 24, 8}};
    vec3 wound = SPOT[m.ordeal.kind != Ache::None ? size_t(m.ordeal.part) : size_t(P_BELLY)];
    const bool struck = m.ordeal.kind != Ache::None && m.ordeal.kind != Ache::Maim && m.ordeal.kind != Ache::Stab;
    float worst = struck ? 0.35f : 0;
    for (const Wound& w : e.wound)
        if (w.on() && w.bleed > worst) {
            worst = w.bleed;
            vec3 c = e.centre();
            wound = c + w.n * (w.d - dot(w.n, c));
        }
    for (const Nick& n : e.nick) if (n.r > 0 && n.bleed * 0.6f > worst) worst = n.bleed * 0.6f, wound = n.c;
    for (int s = 0; s < 2; s++)
        if (const Limb& l = e.arm[size_t(s)]; l.cut < 0.999f && l.bleed > worst) worst = l.bleed, wound = {(s ? -1.f : 1.f) * (16.5f + 9 * l.cut), 45 - 8 * l.cut, 2};
    if (m.ordeal.kind == Ache::None && worst <= 0)                       // an old ache
        for (size_t i = 0, b = 0; i < PART_COUNT; i++) if (m.pain[i] > m.pain[b]) b = i, wound = SPOT[i];
    float vig = sat(0.25f + 0.9f * m.arousal());
    for (int s = 0; s < 2; s++) {
        int side = s ? -1 : 1;
        Act a = act[s];
        if (a == Act::Stab && in.armed >= 0 && in.armed != s) a = Act::PushAway;
        const int role = side * leadNow_;
        const bool sore = a == Act::HoldWound || a == Act::RubSpot || a == Act::ClutchStump || a == Act::PressWound;
        vec3 tg = sore ? wound : a == Act::PointLaugh || a == Act::Point || a == Act::ShakeFist ? body::toLocal(g, in.look) : in.order.left > 0 && (a == in.order.act || act[s] == in.order.act) ? (s && in.order.two ? ol2 : ol) : hl;
        vec3 mt = tg, md = down;
        mt.x *= float(side), md.x *= float(side);
        if (in.order.left > 0 && a == in.order.act && !sore) mt = (s && in.order.two ? ol2 : ol), mt.x *= float(side);
        HandPose h = gesture(a, role, a == Act::Blow ? in.order.ph : a == Act::Stretch ? actT[s] : actT[s] + 0.4f * float(e.id % 7), a == Act::SwingArms ? in.stride * float(leadNow_) : a == Act::LeapArms ? in.stride : vig, mt, md, uint32_t(e.seed), int(in.order.style));
        // nerves
        h.wrist += vec3{noise1(t * 11, uint32_t(e.id) * 9 + uint32_t(s)), noise1(t * 12, uint32_t(e.id) * 9 + 3 + uint32_t(s)), noise1(t * 10, uint32_t(e.id) * 9 + 6 + uint32_t(s))} * (1.5f * tr);
        if (const vec3 rest{15, 32, 9}; reach[s] != 1 && act[s] != Act::RubSpot && act[s] != Act::ChinRub && act[s] != Act::TapHead && act[s] != Act::Dust) h.wrist = rest + (h.wrist - rest) * reach[s];
        if (in.armed == s) for (float& c : h.curl) c = std::max(c, 0.9f);
        if (side < 0) h = h.mirrored();
        if (in.boxed) {
            // shoulder to shoulder between cardboard walls: the arms stay in front
            float x = h.wrist.x * float(side);
            h.wrist = {float(side) * clampf(x, -5, 11), clampf(h.wrist.y, 14, 74), h.wrist.y > 62 ? std::max(h.wrist.z, 5.f) : std::max(h.wrist.z, 11.5f)};
            h.elbow = {float(side) * 0.25f, -0.7f, 0.9f};
        }
        const bool loll = a == Act::Limp || a == Act::DangleForward || a == Act::PalmsUpLimp || a == Act::TrailingArm || a == Act::SlowDrop || a == Act::HandsLap;
        float k = 1 - std::exp(-dt * (quickAct(a) ? 26.f : loll ? 4.5f : 9.f + 9 * vig) * slow);
        hand[s] = body::mix(hand[s], h, actT[s] < 0.18f ? k * 0.7f : k);
    }
    swing(e, g, in);

    // ---- posture: forward/back, sideways, twist, as a springy column
    vec3 acc = (in.vel - lastV) * (1 / std::max(dt, 1e-3f));
    lastV = in.vel;
    acc = acc * std::min(1.f, 60 / std::max(length(acc), 1e-3f));
    vec3 al = body::dirLocal(g, acc);
    float F = m.show(FEAR), A = std::max(m.show(ANGER), m.show(RAGE)), S = m.show(SHAME);
    const float still = mien == Mien::Frozen ? 0.08f : 1.f;
    const bool torn = m.ordeal.rules();
    vec3 want;
    if (!e.dead) {
        vec2 away{0, 0};
        if (in.handNear > 0.02f && !in.held) {
            vec3 h2 = hl - vec3{0, 45, 0};
            float l = std::max(std::sqrt(h2.x * h2.x + h2.z * h2.z), 1.f);
            float dirn = ((F * 1.2f + 0.3f * S) * sat(2 * m.dread()) - 0.7f * A * sat(2 * m.dread()) - 0.6f * sat(m.trust)) * in.handNear;
            away = {-h2.x / l * dirn, -h2.z / l * dirn};
        }
        // the whole body wears the expression: doubled over, thrown back, rocking, jerking, or stock-still
        const bool glad = look.mood == Mood::Joy || look.mood == Mood::Cheek;
        const float amp = in.held ? 0.8f : look.mood == Mood::Pain ? 1.45f : look.mood == Mood::Fear ? 1.25f : 1.f, w0 = glad ? 7.6f : look.mood == Mood::Pain && mien != Mien::Swooning && mien != Mien::Delirious ? 3.6f : 1.9f;
        want.x = amp * look.body[0] + 0.34f * away.y + 0.18f * m.phys[STIFFNESS] + 0.24f * sob;
        want.y = 0.34f * away.x + 0.05f * noise1(t * 0.21f, uint32_t(e.id) + 17) * still;
        if (look.body[2] > 0) (glad ? want.y : want.x) += amp * look.body[2] * std::sin(t * w0 + float(e.id)), want.y += 0.5f * amp * look.body[2] * std::sin(t * w0 * 0.63f);
        if (look.body[3] > 0) {
            const float k = 0.36f * amp * look.body[3], w = glad ? 3.2f : 6.5f;
            want.x += k * noise1(t * w, uint32_t(e.id) + 33), want.y += k * noise1(t * w * 1.1f, uint32_t(e.id) + 34), want.z += 1.3f * k * noise1(t * w * 0.9f, uint32_t(e.id) + 35);
        }
        want.z = clampf((std::fabs(gaze.x) > 0.45f ? gaze.x * 0.30f : 0.f) + (S > 0.4f && glance == 0 ? 0.3f * S * sgn(gaze.x) : 0.f), -0.5f, 0.5f);
        // rubber turns on its own axis: what is beside or behind it is looked at without moving the foot
        if (!in.lying && in.lookPull > 0.5f && glance == 1) {
            const vec3 l2 = body::toLocal(g, in.look);
            const float yaw = std::atan2(l2.x, l2.z);
            if (std::fabs(yaw) > 0.6f) want.z += clampf(0.62f * (yaw - 0.6f * sgn(yaw)), -1.25f, 1.25f);
        }
        float res = in.held ? m.resistance() : 0;
        if (res > 0.05f) {
            float w = 2.6f + 3.4f * res;
            want.x += 0.42f * res * noise1(t * w, uint32_t(e.id) + 23), want.y += 0.46f * res * noise1(t * w, uint32_t(e.id) + 24), want.z += 0.75f * res * noise1(t * w * 0.8f, uint32_t(e.id) + 25);
        }
        // the arms are short: what lies on the ground is reached by bowing to it
        if (!in.lying && !in.held && in.order.left > 0 && (in.order.act == Act::Eat || in.order.act == Act::Reach || in.order.act == Act::Scratch || in.order.act == Act::Swat) && ol.y < 34) {
            float l = std::max(std::sqrt(ol.x * ol.x + ol.z * ol.z), 6.f), bow = 0.85f * smooth(34, 4, ol.y) * smooth(75, 45, l);
            want.x += bow * ol.z / l, want.y += bow * ol.x / l;
        }
        if (in.lying) want.x *= torn ? 0.75f : 0.45f, want.y *= torn ? 0.9f : 0.5f;
        if (in.boxed) want = want * 0.45f;
        if (act[0] == Act::Crawl) want.y += 0.12f * std::sin(actT[0] * 0.85f * 2 * PI);
        if (in.order.left > 0 && !in.held && (act[0] == in.order.act || act[1] == in.order.act)) want += in.order.lean;
    }
    // wrenched about by it: every second or so another way, as far as the column goes
    if (!e.dead && (torn || (m.ordeal.tier() >= 3 && m.ordeal.left() > 0.4f))) {
        const float k = (torn ? 0.75f : 0.34f) * (0.5f + 0.5f * m.ordeal.force), w = 3.1f + 1.7f * noise1(t * 0.7f, uint32_t(e.id) + 81);
        want += vec3{noise1(t * w, uint32_t(e.id) + 82), noise1(t * w * 1.15f, uint32_t(e.id) + 83), 1.5f * noise1(t * w * 0.8f, uint32_t(e.id) + 84)} * k;
    }
    // the word that matters is said with the whole body: forward when it is sure of itself or angry, back when it shrinks
    if (!e.dead && stress > 0.02f) want.x += stress * (0.045f + 0.075f * m.arousal()) * (m.show(FEAR) + m.show(PANIC) > 0.6f ? -0.6f : 1.f), want.y += 0.02f * stress * std::sin(t * 0.7f + float(e.id));
    if (!e.dead && mien == Mien::Bawling) want.y += 0.10f * std::sin(t * 7.3f + float(e.id)), want.x += 0.06f * std::sin(t * 11);
    float K = 520 * (e.dead ? 0.8f : 1.f), D = 21;
    vec3 push{-al.z * 5.5f, -al.x * 5.5f, 0};
    spring(sway, swayV, want + push * (1 / K), K, D, dt);
    sway = {clampf(sway.x, -1.35f, 1.6f), clampf(sway.y, -1.35f, 1.35f), clampf(sway.z, -1.9f, 1.9f)};
    if (in.pinned) sway = sway * std::exp(-14 * dt);
    float shake = tr * 0.020f * (mien == Mien::Frozen ? 0.5f : 1.f) + reel * 0.10f + (mien == Mien::Shivering ? 0.022f : 0.f);
    float shx = shake * noise1(t * 23, uint32_t(e.id) + 60), shy = shake * noise1(t * 21, uint32_t(e.id) + 61), shz = shake * 1.6f * noise1(t * 19, uint32_t(e.id) + 62);
    crouch = approach(crouch, e.dead ? 0.f : -look.body[1] - 0.02f * F, 8, dt);
    const float cower = crouch;
    // How long it makes itself: it grows toward what it reaches for or wants to see, draws itself in from what it fears, sags when it
    // is sad, shoots up when startled. The volume stays the same, so it gets thinner and thicker with that; see body::pose.
    {
        float len = 0.045f * m.show(SWAGGER) + 0.03f * m.show(HOPE) + 0.03f * m.show(JOY) - 0.07f * m.show(SADNESS) - 0.05f * m.phys[FATIGUE] - 0.05f * S;
        if (in.order.left > 0 && !in.held) {
            const vec3 to = ol - vec3{0, body::SHOULDER_Y, 0};
            const float far = smooth(24, 60, length(to)) * std::max(0.f, to.y) / std::max(length(to), 1.f);
            switch (in.order.act) {
                case Act::Reach: case Act::Grip: case Act::Haul: case Act::Cling: case Act::HighFive: case Act::Climb: case Act::LeapArms: len += 0.34f * far; break;
                case Act::TipToe: len += 0.26f; break;
                case Act::Peer: case Act::Telescope: case Act::Listen: case Act::WaveBoth: case Act::Cheer: case Act::ArmsToHeaven: case Act::HeartArms: len += 0.12f; break;
                case Act::Stretch: case Act::Flex: case Act::Bless: len += 0.20f * smooth(0.1f, 0.9f, actT[0]); break;
                case Act::HugSelf: case Act::HugLow: case Act::NapeCover: case Act::ClaspOverhead: case Act::GripBelly: case Act::HideBody: case Act::HoldIt: len -= 0.15f; break;
                case Act::Bow: case Act::Dig: case Act::HandsKnees: case Act::CatchLow: len -= 0.10f; break;
                case Act::Sneeze: len -= 0.26f * (1 - smooth(0.25f, 0.9f, actT[0])); break;
                case Act::March: case Act::Dance: case Act::Conduct: len += 0.07f * std::sin(actT[0] * 15); break;
                default: break;
            }
        }
        if (in.pinned || in.boxed) len = std::clamp(len, -0.12f, 0.03f);
        len = clampf(e.dead ? 0.f : len, -0.26f, 0.34f);
        tallV += ((len - tall) * 170 - tallV * 15 - 0.010f * clampf(al.y, -40, 40) * 9) * std::min(dt, 0.033f), tall += tallV * std::min(dt, 0.033f);        // a little too soft to stop at once
        tall = clampf(tall, -0.32f, 0.42f);
        if (m.phys[AWAKE] < 0.1f || e.dead) tall *= std::exp(-3 * dt);
    }
    pose0 = {clampf(in.stretch + tall * (in.held ? 1 - smooth(0.02f, 0.12f, in.stretch) : 1.f) + cower * (in.stretch > 0.01f ? 0.f : 1.f), -0.45f, 0.95f) + 0.010f * reel * std::sin(t * 60), sway.x + shx, sway.y + shy, sway.z + shz};
    pose1 = {in.neckY, in.neck, 0.022f * bw * (0.5f + 1.5f * m.phys[BREATH]) + 0.03f * sob, e.ill * 0.05f + 0.21f * in.belly};

    clear(e, g, in);
    speak(e, in);
}

// The head never bends into a neighbour, a wall or the ground.
void Anim::clear(const Eraser& e, const EraserGpu& g, const In& in) {
    if (in.held || in.boxed) return;
    EraserGpu k = g;
    for (int i = 0; i < 4; i++) {
        k.pose0 = pose0, k.pose1 = pose1;
        bool in_ = false;
        for (int c = 0; c < 4 && !in_; c++) {
            const vec3 p = body::restToWorld(k, {c & 1 ? 13.5f : -13.5f, e.hi.y - 1.5f, c & 2 ? 7.2f : -7.2f});
            in_ = p.y < in.floor + 0.0005f;
            for (int j = 0; j < in.nears && !in_; j++) {
                const phys::Box& b = in.near[j];
                const vec3 d = p - b.c;
                in_ = std::fabs(dot(d, b.r.c[0])) < b.h.x && std::fabs(dot(d, b.r.c[1])) < b.h.y && std::fabs(dot(d, b.r.c[2])) < b.h.z;
            }
        }
        if (!in_) return;
        pose0.y *= 0.55f, pose0.z *= 0.55f, sway.x *= 0.7f, sway.y *= 0.7f;
        if (pose0.x > 0 && in.stretch < 0.01f) pose0.x *= 0.5f, tall *= 0.6f;
    }
}

// The hand as a weight on a short tether: muscles pull it to where it belongs, whatever tone is missing gravity takes over.
void Anim::swing(const Eraser& e, const EraserGpu& g, const In& in) {
    const Mind& m = e.mind;
    const int N = 3;
    const float h = std::min(in.dt, 0.033f) / float(N);
    float awake = e.dead ? 0.f : smooth(0.08f, 0.4f, m.phys[AWAKE]);
    EraserGpu posed = g;
    posed.pose0 = pose0, posed.pose1 = pose1;
    vec3 along[2];
    float bend[2];
    for (int s = 0; s < 2; s++) along[s] = body::dirWorld(g, normalize(hand[s].fwd)), bend[s] = 0.25f * (hand[s].curl[0] + hand[s].curl[1] + hand[s].curl[2] + hand[s].curl[3]);
    auto hit = [&](vec3& x, vec3& v, vec3 n, float deep) {
        x += n * deep;
        const float into = dot(v - in.vel, n);
        if (into < 0) v -= n * (into * 1.05f);
    };
    for (int s = 0; s < 2; s++) {
        shown[s] = hand[s];
        float side = s ? -1.f : 1.f, L = 0.001f * std::max(4.f, 24.6f * e.arm[size_t(s)].len);
        vec3 S = body::toWorld(g, {14.4f * side, body::SHOULDER_Y, 0.4f}), goal = body::toWorld(g, hand[s].wrist);
        if (!wristOn || length(wristP[s] - goal) > 0.06f || in.dt <= 0) wristP[s] = goal, wristV[s] = in.vel;
        float tone = act[s] == Act::Limp ? 0.05f * awake : awake * (1 - 0.35f * m.phys[STIFFNESS]);
        bool quick = quickAct(act[s]);
        float K = (quick ? 5200.f : 1500.f) * tone, D = 1.25f * std::sqrt(std::max(K, 1.f)) + 2.2f;
        vec3 &x = wristP[s], &v = wristV[s];
        for (int i = 0; i < N; i++) {
            v += ((goal - x) * K - (v - in.vel) * D + vec3{0, -9.81f * (1 - tone), 0}) * h;
            x += v * h;
            vec3 d = x - S;
            float l = length(d);
            if (l > L) {                                             // the arm is only that long
                d = d * (1 / l), x = S + d * L;
                float out = dot(v - in.vel, d);
                if (out > 0) v -= d * out;
            }
            // Not through its own body, not through the ground, the glass, a neighbour or the other hand: wrist, palm and fingertips.
            const float reach[3] = {0, 0.0040f, 0.0085f * (1 - 0.5f * bend[s])}, rad[3] = {0.0021f, 0.0020f, 0.0012f};
            for (int j = 0; j < 3; j++) {
                vec3 p = x + along[s] * reach[j], n;
                float deep = 0;
                {   // its own body, bent as it is
                    vec3 q = body::toLocal(posed, p);
                    float h0 = clampf(q.y, e.lo.y, e.hi.y);
                    vec3 c = body::pose(posed, {0, h0, 0});
                    h0 = clampf(h0 + (q.y - c.y), e.lo.y, e.hi.y), c = body::pose(posed, {0, h0, 0});
                    const float r = rad[j] * 1000, dx = q.x - c.x, dz = q.z - c.z, ex = body::HX + 0.4f + r - std::fabs(dx), ez = body::HZ + 0.4f + r - std::fabs(dz), ey = e.hi.y + r - h0 - (q.y - c.y);
                    if (ex > 0 && ez > 0 && ey > 0 && q.y > e.lo.y) {
                        if (ey < std::min(ex, ez) && h0 > e.hi.y - 8) deep = ey * 0.001f, n = body::dirWorld(posed, {0, 1, 0});
                        else if (ex < ez) deep = ex * 0.001f, n = body::dirWorld(posed, {dx >= 0 ? 1.f : -1.f, 0, 0});
                        else deep = ez * 0.001f, n = body::dirWorld(posed, {0, 0, dz >= 0 ? 1.f : -1.f});
                    }
                }
                if (deep > 0) hit(x, v, n, deep), p = x + along[s] * reach[j];
                for (int k = 0; k < in.nears; k++) {
                    const phys::Box& b = in.near[k];
                    const vec3 d = p - b.c;
                    const float a0 = dot(d, b.r.c[0]), a1 = dot(d, b.r.c[1]), a2 = dot(d, b.r.c[2]);
                    const float e0 = b.h.x + rad[j] - std::fabs(a0), e1 = b.h.y + rad[j] - std::fabs(a1), e2 = b.h.z + rad[j] - std::fabs(a2);
                    if (e0 <= 0 || e1 <= 0 || e2 <= 0) continue;
                    if (e0 <= e1 && e0 <= e2) hit(x, v, b.r.c[0] * sgn(a0), e0);
                    else if (e2 <= e1) hit(x, v, b.r.c[2] * sgn(a2), e2);
                    else hit(x, v, b.r.c[1] * sgn(a1), e1);
                    p = x + along[s] * reach[j];
                }
                if (p.y < in.floor + rad[j]) hit(x, v, {0, 1, 0}, in.floor + rad[j] - p.y), v.x *= 0.9f, v.z *= 0.9f;
            }
            if (s == 1 && e.arm[0].cut > 0.8f && e.arm[1].cut > 0.8f) {
                vec3 d = (x + along[1] * 0.0035f) - (wristP[0] + along[0] * 0.0035f);
                const float l2 = length(d), want = 0.0043f;
                if (l2 < want) {
                    d = l2 > 1e-5f ? d * (1 / l2) : vec3{-1, 0, 0};
                    hit(x, v, d, 0.5f * (want - l2)), hit(wristP[0], wristV[0], -d, 0.5f * (want - l2));
                    shown[0].wrist = body::toLocal(g, wristP[0]);
                }
            }
        }
        vec3 q = body::toLocal(g, x), lag = q - hand[s].wrist;
        if (!std::isfinite(q.x + q.y + q.z)) { x = goal, v = in.vel; continue; }
        shown[s].wrist = q;
        // the hand itself trails behind the wrist; a dangling one points away from the shoulder
        vec3 out = normalize(q - vec3{14.4f * side, body::SHOULDER_Y, 0.4f} + vec3{0, 0, 1e-3f});
        shown[s].fwd = normalize(lerp(hand[s].fwd - lag * 0.045f, out, 0.8f * (1 - tone)));
        if (std::fabs(dot(shown[s].fwd, shown[s].back)) > 0.93f) shown[s].back = normalize(cross(shown[s].fwd, vec3{side, 0.2f, 0.3f}));
    }
    wristOn = true;
    elbows(e, posed, in);
}

// The elbow goes round whatever is in its way: of all the ways to bend, one that touches nothing and is near the last one.
// Where there is none, in a crowd or underneath its own body, the whole hand is drawn back to where there is room.
void Anim::elbows(const Eraser& e, const EraserGpu& posed, const In& in) {
    if (in.boxed) return;
    for (int s = 0; s < 2; s++) {
        if (e.arm[size_t(s)].cut < 0.25f) continue;
        const float side = s ? -1.f : 1.f;
        struct Bend { vec3 S, W, foot, p, q; float r = 0; };
        auto bend = [&](const body::HandPose& h) {
            ArmGpu a{};
            a.len = e.arm[size_t(s)].len;
            body::solveArm(posed, side, h, a);
            Bend b;
            const vec3 d = a.w - a.s, u = d * (1 / std::max(length(d), 1e-5f));
            b.S = a.s, b.W = a.w, b.foot = a.s + u * dot(a.e - a.s, u);
            const vec3 out = a.e - b.foot;
            b.r = length(out), b.p = b.r > 1e-5f ? out * (1 / b.r) : normalize(cross(u, vec3{0.3f, 1, 0.2f})), b.q = cross(u, b.p);
            return b;
        };
        auto cost = [&](const Bend& b, float phi) {                 // millimetres of arm inside of something
            const vec3 E = b.foot + (b.p * std::cos(phi) + b.q * std::sin(phi)) * b.r;
            const vec3 at[6] = {lerp(b.S, E, 0.45f), lerp(b.S, E, 0.75f), E, lerp(E, b.W, 0.35f), lerp(E, b.W, 0.7f), b.W};
            float c = 0;
            for (int j = 0; j < 6; j++) {
                const float rad = j < 1 ? 0.0004f : 0.0014f;
                for (int k = 0; k < in.nears; k++) {
                    const phys::Box& x = in.near[k];
                    const vec3 d = at[j] - x.c;
                    c += std::max(0.f, std::min({x.h.x + rad - std::fabs(dot(d, x.r.c[0])), x.h.y + rad - std::fabs(dot(d, x.r.c[1])), x.h.z + rad - std::fabs(dot(d, x.r.c[2]))}));
                }
                c += std::max(0.f, in.floor + rad - at[j].y);
                const vec3 o = body::toLocal(posed, at[j]);
                if (o.y > e.lo.y && o.y < e.hi.y) c += 0.001f * std::max(0.f, std::min(body::HX - std::fabs(o.x), body::HZ - std::fabs(o.z)));
            }
            return c * 1000;
        };
        auto turn = [](float x) { return x - 2 * PI * std::round(x / (2 * PI)); };
        auto least = [&](const Bend& b, float& phi) {               // the best way to bend towards this place
            float low = cost(b, 0);
            phi = 0;
            if (low < 0.3f && std::fabs(swivel[s]) < 0.02f) return low;
            low += 0.12f * std::fabs(swivel[s]);
            float real = low;
            for (int i = 1; i < 12; i++) {
                const float f = (i & 1 ? 1.f : -1.f) * float((i + 1) / 2) * (PI / 6), c = cost(b, f), w = c + 0.25f * std::fabs(f) + 0.12f * std::fabs(turn(f - swivel[s]));
                if (w < low) low = w, real = c, phi = f;
            }
            return real;
        };
        const vec3 rooms[4] = {{side * 9, body::SHOULDER_Y - 13, body::HZ + 4}, {side * 9, body::SHOULDER_Y - 13, -body::HZ - 4}, {side * (body::HX + 4), body::SHOULDER_Y - 17, 0}, {side * 6, body::SHOULDER_Y + 14, body::HZ + 4}};
        body::HandPose h = shown[s];
        const vec3 wrist = h.wrist;
        float phi = 0, bad = least(bend(h), phi);
        if (bad > 0.9f || tuckTo[s] >= 0) {
            if (bad > 0.9f && (tuckTo[s] < 0 || tuck[s] < 0.02f)) {
                float low = bad - 0.4f;
                tuckTo[s] = -1;
                for (int i = 0; i < 4; i++) {
                    float f = 0;
                    h.wrist = rooms[i];
                    if (const float c = least(bend(h), f) + 0.15f * float(i); c < low) low = c, tuckTo[s] = int8_t(i);
                }
            }
            tuck[s] = approach(tuck[s], bad > 0.9f && tuckTo[s] >= 0 ? 1.f : 0.f, bad > 0.9f ? 22.f : 5.f, in.dt);
            if (tuckTo[s] >= 0) h.wrist = lerp(wrist, rooms[size_t(tuckTo[s])], tuck[s]);
            if (tuck[s] < 0.02f && bad <= 0.9f) tuckTo[s] = -1, h.wrist = wrist;
            // on its way there it does not pass through anybody either, itself included
            for (int again = 0; again < 2; again++) {
                vec3 w = body::toWorld(posed, h.wrist);
                for (int k = 0; k < in.nears; k++) {
                    const phys::Box& x = in.near[k];
                    const vec3 d = w - x.c, l{dot(d, x.r.c[0]), dot(d, x.r.c[1]), dot(d, x.r.c[2])}, in_ = x.h + vec3{0.002f, 0.002f, 0.002f} - vabs(l);
                    if (in_.x <= 0 || in_.y <= 0 || in_.z <= 0) continue;
                    if (in_.x < in_.y && in_.x < in_.z) w += x.r.c[0] * (sgn(l.x) * in_.x);
                    else if (in_.z < in_.y) w += x.r.c[2] * (sgn(l.z) * in_.z);
                    else w += x.r.c[1] * (sgn(l.y) * in_.y);
                }
                w.y = std::max(w.y, in.floor + 0.0021f);
                vec3 o = body::toLocal(posed, w);
                if (const float ex = body::HX + 2 - std::fabs(o.x), ez = body::HZ + 2 - std::fabs(o.z); ex > 0 && ez > 0 && o.y > e.lo.y && o.y < e.hi.y + 2) (ex < ez ? o.x += (o.x < 0 ? -ex : ex) : o.z += o.z < 0 ? -ez : ez);
                h.wrist = o;
            }
            shown[s].wrist = h.wrist;
        }
        const Bend b = bend(h);
        const float now = cost(b, swivel[s]);
        float to = 0;
        least(b, to);
        swivel[s] = turn(swivel[s] + turn(to - swivel[s]) * (1 - std::exp(-(now > 0.8f ? 50.f : 12.f) * in.dt)));
        if (std::fabs(swivel[s]) < 0.004f) swivel[s] = 0;
        else shown[s].elbow = body::dirLocal(posed, b.p * std::cos(swivel[s]) + b.q * std::sin(swivel[s]));
    }
}

// The part of it that is nailed down stays exactly where it is, and everything else bends about it.
static void hold(EraserGpu& g) {
    const vec3 rest{0, 11, 0}, m = body::mould(g, rest);
    const vec3 p = body::pose(g, m), x = normalize(body::pose(g, m + vec3{6, 0, 0}) - body::pose(g, m - vec3{6, 0, 0}));
    vec3 z = body::pose(g, m + vec3{0, 0, 5}) - body::pose(g, m - vec3{0, 0, 5});
    z = normalize(z - x * dot(x, z));
    const vec3 y = cross(z, x), stay = body::toWorld(g, m);
    const vec3 a = g.r0, b = g.r1, c = g.r2;
    g.r0 = a * x.x + b * y.x + c * z.x, g.r1 = a * x.y + b * y.y + c * z.y, g.r2 = a * x.z + b * y.z + c * z.z;
    const vec3 off = stay - body::toWorld(g, p);
    g.tx += off.x, g.ty += off.y, g.tz += off.z;
}
void Anim::finish(const Eraser& e, EraserGpu& g, ArmGpu arms[2], const vec3* nail, const float* how) const {
    g.pose0 = pose0, g.pose1 = pose1;
    const vec3 ax = g.r0, ay = g.r1, az = g.r2;            // as it stands against the board
    if (nail) hold(g);
    g.skinB.y = blush, g.skinB.z = sweat;
    g.heart = {1.9f, 36, 2.8f}, g.beat = pulse * e.organs.pump;
    const Mind& m = e.mind;
    for (int s = 0; s < 2; s++) {
        const Limb& l = e.arm[size_t(s)];
        ArmGpu& a = arms[s];
        a = ArmGpu{};
        a.len = l.len;
        a.r = 1;
        a.cut = l.cut, a.healed = l.healed, a.fresh = l.fresh;
        a.seed = seedFloat(e.seed * 5 + uint64_t(s));
        body::HandPose h = wristOn ? shown[s] : hand[s];
        body::solveArm(g, s ? -1.f : 1.f, h, a);
        // a body bent low takes its shoulder with it: the hand still stays on top of the ground
        if (a.w.y < floorY + 0.0021f) h.wrist = body::toLocal(g, {a.w.x, floorY + 0.0032f, a.w.z}), body::solveArm(g, s ? -1.f : 1.f, h, a);
        // an elbow that would dip into the ground points up instead
        if (a.e.y < floorY + 0.0024f) {
            h.elbow = body::dirLocal(g, {0, 1, 0}) + vec3{s ? -0.35f : 0.35f, 0, 0};
            body::solveArm(g, s ? -1.f : 1.f, h, a);
        }
        if (nail && how[s] > 0 && l.cut > 0.97f) {         // flat against the board, a needle through the palm; the fingers cramp
            const float side = s ? -1.f : 1.f, k = how[s], t = pulse * 6 + float(s) * 2.1f;
            const vec3 fwd = normalize(ax * (0.50f * side) + ay * 0.86f), back = az;
            const vec3 w = nail[s] - fwd * (0.0028f * a.r);
            h.wrist = lerp(h.wrist, body::toLocal(g, w), k), h.fwd = normalize(lerp(h.fwd, body::dirLocal(g, fwd), k)), h.back = normalize(lerp(h.back, body::dirLocal(g, back), k));
            for (int i = 0; i < 5; i++) h.curl[i] = lerp(h.curl[i], 0.34f + 0.26f * m.show(PANIC) + 0.12f * std::sin(t + float(i) * 1.3f), k);
            h.elbow = lerp(h.elbow, vec3{0.45f * side, -0.85f, 0.25f}, k);
            body::solveArm(g, side, h, a);
            if (k >= 1) a.w = w;
        }
        a.tint = {e.look.tint, std::max(l.grey, e.grey)};
        a.mark = {std::max(l.dirt, e.dirt), l.blood, l.dried, sat(l.sore + 0.25f * m.show(RAGE))};
        a.rot = e.rot;
    }
}
