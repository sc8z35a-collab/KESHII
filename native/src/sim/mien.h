// Expressions. Each is one picture of a face together with what hands, posture and voice do in it, so that they never contradict each other.
#pragma once
#include "sim/eraser.h"
#include "sim/gesture.h"

enum class Mien : uint8_t {
    Calm, Bored, Curious, Sleepy, Thinking,
    Smile, Beam, Laugh, Hopeful, Relieved, Tender, Proud,
    Smug, Sneer, TongueOut, Wink, Gloat, Greedy, Innocent, High, Scornful, Scheming,
    Annoyed, Glare, Furious, Roar, Grudge, Jealous,
    Uneasy, Nervous, Wary, Dread, Terror, Panic, Frozen, Begging, Cower, Horror,
    Bashful, Mortified, Indignant,
    Disgusted, Queasy,
    Sad, Weeping, Bawling, Grief, Despair, Hollow, Resigned, Lifeless, Forlorn,
    Wince, OneEye, Ouch, Flinch, Grimace, Teeth, Groan, Winded, HeldBreath, Scream, Howl, AgonyShut, AgonyWide, Contorted, RolledEyes, Swooning, Shivering, Choking,
    SpitBlood, Delirious,
    Dazed, Shocked, Unconscious, Asleep,
    Count
};
constexpr int MIENS = int(Mien::Count);
enum class Mood : uint8_t { Calm, Joy, Cheek, Anger, Fear, Shame, Disgust, Sad, Numb, Pain, Daze, Off };

struct MienDef {
    const char* name;
    Mood mood;
    float eye[4];        // open, lower lid, tilt (+ angry), squint
    float brow[4];       // lift, inner (+ sad, - angry), furrow, arch
    float mouth[4];      // open, width, smile, pucker
    float more[4];       // sneer, clench, tongue (above 1: out), lower lip
    float odd[4];        // crooked mouth, one eye shut, one brow up, trembling
    float look[2];       // where the eyes drift (up +), how freely they still follow things
    float body[4];       // bend forward, crouch, rocking, jerking
    Act pair[3][2];      // leading and following hand
    int voice;           // Voice, or -1
};
const MienDef& mienDef(Mien m);

// What an expression is chosen by.
struct Inner {
    float F = 0, P = 0, A = 0, R = 0, S = 0, G = 0, Sa = 0, Gr = 0, J = 0, H = 0, Sw = 0, C = 0, B = 0, I = 0, Cr = 0, E = 0, De = 0, Re = 0, Lo = 0;
    float pain = 0, scum = 0, coward = 0, temper = 0, jumpy = 0, greed = 0, pride = 0, humour = 0;
    float near = 0, tears = 0, sick = 0, tired = 0, awake = 1, high = 0, arousal = 0, dizzy = 0, mouthBlood = 0;
    float guilt = 0, plot = 0, gloat = 0, hate = 0, fond = 0, witness = 0, plea = 0;
    bool naked = false, frozen = false, away = false;      // away: dissociated
    mind::Mind::Nerve nerve = mind::Mind::Nerve::Run;
    mind::Ordeal ordeal;
    Act order = Act::Count;      // what the hands are busy with
    float urge = 0;
    Mien wish = Mien::Count;     // what its present doing asks for
    uint64_t seed = 0;
};
// Fills score[]; the highest is what the face would like to show.
void weigh(const Inner& x, float score[MIENS]);
