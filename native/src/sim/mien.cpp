#include "sim/mien.h"

#include "sim/anim.h"

using namespace mind;
#define V(x) int(Voice::x)
#define H2(a, b) {Act::a, Act::b}
static const MienDef DEF[] = {
    // name, mood, eyes {open, lower, tilt, squint}, brows {lift, inner, furrow, arch}, mouth {open, width, smile, pucker}, {sneer, clench, tongue, lip}, {crooked, wink, one brow, tremble}, {gaze, free}, {bend, crouch, rock, jerk}, hands, voice
    {"calm", Mood::Calm, {.74f, .10f, 0, 0}, {0, 0, 0, .25f}, {0, .55f, .06f, 0}, {0, 0, 0, 0}, {.1f, 0, 0, 0}, {0, 1}, {0, 0, 0, 0}, {H2(Hang, Hang), H2(Hang, Hang), H2(HandOnChest, Hang)}, V(None)},
    {"bored", Mood::Calm, {.45f, .05f, 0, 0}, {-.12f, 0, 0, .15f}, {0, .45f, -.12f, .28f}, {0, 0, 0, .1f}, {.15f, 0, .2f, 0}, {-.1f, 1}, {.05f, 0, 0, 0}, {H2(Crossed, Crossed), H2(DrumFingers, DrumFingers), H2(ChinRub, ChinRub)}, V(Sigh)},
    {"curious", Mood::Calm, {.95f, .05f, 0, 0}, {.55f, .1f, 0, .7f}, {.10f, .5f, .12f, .15f}, {0, 0, 0, 0}, {0, 0, .6f, 0}, {.05f, 1}, {.07f, 0, 0, 0}, {H2(ChinRub, ChinRub), H2(Hang, Hang), H2(HandOnChest, Hang)}, V(None)},
    {"sleepy", Mood::Calm, {.22f, .1f, -.1f, 0}, {-.1f, .1f, 0, .1f}, {.12f, .45f, -.05f, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {-.35f, .3f}, {.14f, .01f, .05f, 0}, {H2(Hang, Hang), H2(PalmsUpLimp, PalmsUpLimp), H2(HandsLap, HandsLap)}, V(Sigh)},
    {"thinking", Mood::Calm, {.60f, .15f, .1f, .1f}, {.05f, -.1f, .25f, .4f}, {0, .5f, 0, .25f}, {0, 0, 0, .1f}, {.2f, 0, .4f, 0}, {.35f, .6f}, {.06f, 0, 0, 0}, {H2(ChinRub, ChinRub), H2(Steeple, Steeple), H2(DrumFingers, DrumFingers)}, V(Mutter)},

    {"smile", Mood::Joy, {.66f, .35f, -.05f, .1f}, {.12f, .1f, 0, .3f}, {.06f, .75f, .62f, 0}, {0, 0, 0, 0}, {.1f, 0, 0, 0}, {0, 1}, {-.03f, 0, .02f, 0}, {H2(Hang, Hang), H2(HandOnChest, Hang), H2(RubHands, RubHands)}, V(Happy)},
    {"beam", Mood::Joy, {.62f, .55f, -.05f, .2f}, {.3f, .1f, 0, .45f}, {.42f, .95f, .95f, 0}, {0, 0, .1f, 0}, {0, 0, 0, 0}, {.1f, 1}, {-.06f, 0, .07f, .1f}, {H2(Cheer, Cheer), H2(HandOnChest, HandOnChest), H2(Dance, Dance)}, V(Happy)},
    {"laugh", Mood::Joy, {.24f, .75f, 0, .55f}, {.25f, .05f, .05f, .4f}, {.72f, 1, 1, 0}, {.1f, 0, .25f, 0}, {.1f, 0, 0, 0}, {.2f, .4f}, {-.12f, 0, .10f, .35f}, {H2(HoldSides, HoldSides), H2(Cheer, Cheer), H2(SlowClap, SlowClap)}, V(Laugh)},
    {"hopeful", Mood::Joy, {.92f, .15f, -.15f, 0}, {.45f, .45f, 0, .5f}, {.12f, .6f, .35f, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {.1f, 1}, {.08f, 0, .02f, 0}, {H2(Clasp, Clasp), H2(RubHands, RubHands), H2(HandOnChest, HandOnChest)}, V(Happy)},
    {"relieved", Mood::Joy, {.30f, .25f, -.15f, 0}, {.2f, .4f, 0, .25f}, {.22f, .6f, .30f, .1f}, {0, 0, 0, 0}, {0, 0, 0, 0}, {.2f, .4f}, {.06f, .02f, 0, 0}, {H2(WipeBrow, WipeBrow), H2(HandOnChest, Hang), H2(Hang, Hang)}, V(Sigh)},
    {"tender", Mood::Joy, {.60f, .30f, -.25f, 0}, {.2f, .55f, 0, .3f}, {.03f, .6f, .38f, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {-.1f, 1}, {.08f, 0, .02f, 0}, {H2(HandOnChest, Hang), H2(Hang, Hang), H2(Wave, Wave)}, V(Sigh)},
    {"proud", Mood::Joy, {.50f, .15f, .05f, .05f}, {.3f, -.05f, 0, .6f}, {0, .6f, .35f, .1f}, {0, 0, 0, .15f}, {.1f, 0, .2f, 0}, {.1f, 1}, {-.14f, -.01f, 0, 0}, {H2(ChestThump, ChestThump), H2(HandsHips, HandsHips), H2(Crossed, Crossed)}, V(Boast)},

    {"smug", Mood::Cheek, {.46f, .3f, .1f, .12f}, {.1f, -.15f, 0, .75f}, {0, .65f, .45f, 0}, {.1f, 0, 0, 0}, {.75f, 0, .75f, 0}, {-.05f, 1}, {-.11f, 0, 0, 0}, {H2(HandsHips, HandsHips), H2(Crossed, Crossed), H2(Shrug, Shrug)}, V(Taunt)},
    {"sneer", Mood::Cheek, {.42f, .3f, .25f, .2f}, {-.1f, -.3f, .25f, .5f}, {.08f, .7f, .15f, 0}, {.75f, .1f, 0, 0}, {.9f, 0, .6f, 0}, {.05f, 1}, {-.09f, 0, 0, 0}, {H2(Flick, Flick), H2(Crossed, Crossed), H2(Shrug, Shrug)}, V(Taunt)},
    {"tongue out", Mood::Cheek, {.62f, .2f, 0, .1f}, {.3f, -.1f, 0, .6f}, {.50f, .75f, .45f, 0}, {0, 0, 2, 0}, {.3f, .15f, .5f, 0}, {0, 1}, {.10f, 0, .09f, 0}, {H2(Akanbe, Akanbe), H2(Dance, Dance), H2(Beckon, Beckon)}, V(Laugh)},
    {"wink", Mood::Cheek, {.66f, .3f, 0, .1f}, {.2f, 0, 0, .6f}, {.12f, .75f, .60f, 0}, {0, 0, .3f, 0}, {.6f, 1, .6f, 0}, {0, 1}, {-.04f, 0, .02f, 0}, {H2(FingerWag, FingerWag), H2(Beckon, Beckon), H2(HandsHips, HandsHips)}, V(Taunt)},
    {"gloat", Mood::Cheek, {.40f, .5f, .3f, .35f}, {-.05f, -.35f, .1f, .6f}, {.50f, 1, .90f, 0}, {.25f, .5f, 0, 0}, {.3f, 0, .4f, 0}, {0, 1}, {-.09f, 0, .04f, .15f}, {H2(PointLaugh, PointLaugh), H2(SlowClap, SlowClap), H2(RubHands, RubHands)}, V(Laugh)},
    {"greedy", Mood::Cheek, {.72f, .5f, .15f, .3f}, {.2f, -.1f, 0, .7f}, {.25f, .9f, .75f, 0}, {.1f, .3f, .8f, 0}, {.2f, 0, .3f, 0}, {-.1f, 1}, {.11f, 0, .02f, 0}, {H2(MoneyRub, MoneyRub), H2(RubHands, RubHands), H2(Beckon, Beckon)}, V(Happy)},
    {"innocent", Mood::Cheek, {1, .1f, -.2f, 0}, {.7f, .55f, 0, .6f}, {0, .4f, .15f, .55f}, {0, 0, 0, 0}, {.2f, 0, 0, 0}, {.55f, .2f}, {-.04f, 0, .06f, 0}, {H2(HandsBehind, HandsBehind), H2(Shrug, Shrug), H2(HandOnChest, HandOnChest)}, V(Hum)},
    {"high", Mood::Cheek, {1.1f, .4f, 0, 0}, {.7f, 0, 0, .8f}, {.65f, 1.05f, 1, 0}, {0, 0, 1.6f, 0}, {.4f, .2f, .6f, 0}, {.1f, .4f}, {-.05f, 0, .16f, .4f}, {H2(Dance, Dance), H2(Cheer, Cheer), H2(PointLaugh, PointLaugh)}, V(Laugh)},
    {"scornful", Mood::Cheek, {.36f, .1f, .1f, .05f}, {.25f, -.2f, .05f, .5f}, {0, .5f, -.35f, .1f}, {.35f, 0, 0, .35f}, {.4f, 0, .5f, 0}, {-.35f, .6f}, {-.16f, 0, 0, 0}, {H2(Crossed, Crossed), H2(Flick, Flick), H2(HandsHips, HandsHips)}, V(Taunt)},
    {"scheming", Mood::Cheek, {.40f, .35f, .35f, .35f}, {-.15f, -.4f, .4f, .5f}, {.02f, .75f, .40f, 0}, {.2f, .1f, 0, 0}, {.7f, 0, .4f, 0}, {-.2f, 1}, {.12f, .01f, 0, 0}, {H2(Steeple, Steeple), H2(RubHands, RubHands), H2(ChinRub, ChinRub)}, V(Mutter)},

    {"annoyed", Mood::Anger, {.55f, .3f, .35f, .15f}, {-.3f, -.45f, .5f, .2f}, {0, .5f, -.30f, .2f}, {.2f, .2f, 0, .1f}, {.3f, 0, .2f, 0}, {0, 1}, {0, 0, 0, 0}, {H2(Crossed, Crossed), H2(DrumFingers, DrumFingers), H2(HandsHips, HandsHips)}, V(Angry)},
    {"glare", Mood::Anger, {.66f, .45f, .65f, .2f}, {-.6f, -.8f, .9f, .1f}, {0, .5f, -.40f, 0}, {.25f, .6f, 0, 0}, {.1f, 0, 0, 0}, {-.05f, 1}, {.07f, 0, 0, 0}, {H2(Fists, Fists), H2(Rigid, Rigid), H2(HandsHips, HandsHips)}, V(Angry)},
    {"furious", Mood::Anger, {.75f, .45f, .7f, .15f}, {-.65f, -.95f, 1, .1f}, {.40f, .95f, -.25f, 0}, {.9f, .85f, 0, 0}, {.1f, 0, 0, .2f}, {0, 1}, {.10f, 0, .02f, .35f}, {H2(Fists, Fists), H2(ShakeFist, ShakeFist), H2(PoundGround, PoundGround)}, V(Angry)},
    {"roar", Mood::Anger, {.85f, .35f, .6f, .1f}, {-.5f, -.9f, 1, .1f}, {.95f, 1, -.10f, 0}, {1, .4f, .3f, 0}, {.1f, 0, 0, .15f}, {.1f, 1}, {.16f, -.01f, .02f, .5f}, {H2(Fists, Fists), H2(ShakeFist, ShakeFist), H2(ClawHead, ClawHead)}, V(Angry)},
    {"grudge", Mood::Anger, {.50f, .5f, .55f, .3f}, {-.55f, -.75f, .95f, .1f}, {0, .6f, -.45f, 0}, {.45f, .9f, 0, 0}, {.3f, 0, 0, .25f}, {-.15f, 1}, {.15f, .01f, 0, 0}, {H2(Fists, Fists), H2(WringHands, WringHands), H2(Rigid, Rigid)}, V(Mutter)},
    {"jealous", Mood::Anger, {.55f, .35f, .3f, .25f}, {-.25f, -.3f, .45f, .3f}, {0, .4f, -.30f, .3f}, {.3f, .3f, 0, .3f}, {.4f, 0, .2f, 0}, {-.05f, 1}, {.05f, 0, 0, 0}, {H2(NibbleNails, NibbleNails), H2(Crossed, Crossed), H2(TugCollar, TugCollar)}, V(Angry)},

    {"uneasy", Mood::Fear, {.82f, .1f, -.2f, 0}, {.3f, .45f, .15f, .2f}, {.04f, .45f, -.20f, .1f}, {0, .1f, 0, 0}, {.15f, 0, 0, .15f}, {0, 1}, {.05f, .01f, .02f, 0}, {H2(WringHands, WringHands), H2(RubArm, RubArm), H2(TugCollar, TugCollar)}, V(Whimper)},
    {"nervous", Mood::Fear, {.90f, .15f, -.25f, 0}, {.4f, .5f, .2f, .2f}, {.06f, .6f, -.25f, 0}, {.1f, .45f, 0, 0}, {.1f, 0, 0, .35f}, {0, 1}, {.06f, .02f, .02f, .1f}, {H2(NibbleNails, NibbleNails), H2(TugCollar, TugCollar), H2(WringHands, WringHands)}, V(Whimper)},
    {"wary", Mood::Fear, {.70f, .3f, -.05f, .2f}, {.1f, .2f, .4f, .2f}, {0, .45f, -.30f, .1f}, {.1f, .3f, 0, 0}, {0, 0, .2f, .1f}, {0, 1}, {-.07f, .02f, 0, 0}, {H2(HugSelf, HugSelf), H2(PalmsOut, PalmsOut), H2(Rigid, Rigid)}, V(Whimper)},
    {"dread", Mood::Fear, {1, .15f, -.35f, 0}, {.7f, .75f, .35f, .2f}, {.20f, .55f, -.50f, 0}, {.1f, .1f, 0, 0}, {0, 0, 0, .5f}, {0, 1}, {.05f, .04f, .02f, .1f}, {H2(BiteFingers, BiteFingers), H2(CoverMouth, CoverMouth), H2(HugSelf, HugSelf)}, V(Whimper)},
    {"terror", Mood::Fear, {1.14f, .05f, -.35f, 0}, {.95f, .85f, .3f, .2f}, {.60f, .8f, -.55f, 0}, {.15f, 0, 0, 0}, {0, 0, 0, .8f}, {0, 1}, {-.10f, .05f, 0, .3f}, {H2(PalmsOut, PalmsOut), H2(ClaspOverhead, ClaspOverhead), H2(Shield, Shield)}, V(Scream)},
    {"panic", Mood::Fear, {1.15f, 0, -.3f, 0}, {1, .7f, .4f, .1f}, {.95f, .95f, -.40f, 0}, {.35f, 0, .2f, 0}, {.1f, 0, 0, .7f}, {0, 1}, {0, .02f, .05f, .8f}, {H2(Flail, Flail), H2(CoverEars, CoverEars), H2(ClawHead, ClawHead)}, V(Scream)},
    {"frozen", Mood::Fear, {1.12f, .05f, -.15f, 0}, {.85f, .6f, .2f, .2f}, {.25f, .4f, -.25f, .1f}, {0, 0, 0, 0}, {0, 0, 0, .25f}, {0, .15f}, {-.03f, .03f, 0, 0}, {H2(FrozenHands, FrozenHands), H2(Rigid, Rigid), H2(FrozenHands, FrozenHands)}, V(Gasp)},
    {"begging", Mood::Fear, {.95f, .3f, -.6f, 0}, {.6f, 1, .3f, .1f}, {.35f, .7f, -.35f, 0}, {0, .1f, 0, .2f}, {0, 0, 0, .6f}, {.15f, 1}, {.22f, .03f, .05f, 0}, {H2(Beg, Beg), H2(Supplicate, Supplicate), H2(Clasp, Clasp)}, V(Beg)},
    {"cower", Mood::Fear, {.20f, .6f, -.4f, .6f}, {.2f, .8f, .5f, .1f}, {.15f, .75f, -.55f, 0}, {.1f, .6f, 0, 0}, {0, 0, 0, .7f}, {-.4f, .5f}, {.36f, .08f, .02f, .1f}, {H2(ArmOverBrow, ArmOverBrow), H2(ClaspOverhead, ClaspOverhead), H2(CoverEyes, CoverEyes)}, V(Whimper)},
    {"horror", Mood::Fear, {1.15f, 0, -.3f, 0}, {.95f, .7f, .1f, .3f}, {.80f, .45f, -.30f, .35f}, {0, 0, 0, 0}, {0, 0, 0, .3f}, {0, .8f}, {-.11f, .02f, 0, 0}, {H2(DragCheeks, DragCheeks), H2(CoverMouth, CoverMouth), H2(CoverEars, CoverEars)}, V(Gasp)},

    {"bashful", Mood::Shame, {.42f, .3f, -.3f, .1f}, {.15f, .55f, .05f, .2f}, {.03f, .4f, .10f, .4f}, {0, 0, 0, .1f}, {.2f, 0, 0, .1f}, {-.6f, .3f}, {.10f, .01f, .04f, 0}, {H2(HideBody, HideBody), H2(WringHands, WringHands), H2(HandsBehind, HandsBehind)}, V(Shy)},
    {"mortified", Mood::Shame, {.30f, .5f, -.5f, .45f}, {.3f, .9f, .4f, .1f}, {.10f, .7f, -.40f, 0}, {.1f, .7f, 0, 0}, {0, 0, 0, .5f}, {-.4f, .3f}, {.26f, .04f, 0, .1f}, {H2(HideBody, HideBody), H2(CoverEyes, CoverEyes), H2(FaceBuried, FaceBuried)}, V(Shy)},
    {"indignant", Mood::Shame, {.80f, .35f, .45f, .1f}, {-.2f, -.5f, .7f, .3f}, {.35f, .7f, -.35f, .1f}, {.4f, .3f, 0, 0}, {.2f, 0, .3f, .2f}, {0, 1}, {.10f, 0, 0, .2f}, {H2(HideBody, HideBody), H2(HoldSleeve, HoldSleeve), H2(HideBody, HideBody)}, V(Angry)},

    {"disgusted", Mood::Disgust, {.40f, .55f, .1f, .4f}, {-.15f, .1f, .55f, .2f}, {.20f, .6f, -.60f, 0}, {1, .2f, .6f, .4f}, {.2f, 0, 0, 0}, {0, 1}, {-.10f, 0, 0, 0}, {H2(Scratch, Scratch), H2(Flick, Flick), H2(CoverMouth, CoverMouth)}, V(Disgust)},
    {"queasy", Mood::Disgust, {.42f, .4f, -.3f, .25f}, {.1f, .7f, .4f, .1f}, {.06f, .4f, -.50f, .1f}, {.3f, .2f, 0, .2f}, {0, 0, 0, .2f}, {-.4f, .4f}, {.26f, .02f, .05f, 0}, {H2(CoverMouth, CoverMouth), H2(GripBelly, GripBelly), H2(ClutchThroat, ClutchThroat)}, V(Disgust)},

    {"sad", Mood::Sad, {.50f, .2f, -.5f, 0}, {.1f, .85f, .15f, .1f}, {0, .45f, -.60f, 0}, {0, 0, 0, .6f}, {0, 0, 0, .2f}, {-.35f, .6f}, {.18f, .02f, 0, 0}, {H2(HandOnChest, HandOnChest), H2(RubArm, RubArm), H2(HandsLap, HandsLap)}, V(Sigh)},
    {"weeping", Mood::Sad, {.30f, .55f, -.55f, .4f}, {.25f, 1, .4f, .1f}, {.50f, .85f, -.75f, 0}, {.2f, .3f, 0, .4f}, {0, 0, 0, .7f}, {-.3f, .4f}, {.24f, .03f, .03f, .15f}, {H2(WipeTears, WipeTears), H2(FaceBuried, FaceBuried), H2(CoverEyes, CoverEyes)}, V(Sob)},
    {"bawling", Mood::Sad, {.06f, .75f, -.45f, .95f}, {.45f, 1, .75f, .1f}, {1.18f, .95f, -.85f, 0}, {.45f, 0, .15f, .8f}, {0, 0, 0, 1}, {.45f, .1f}, {-.20f, .05f, .10f, .55f}, {H2(BawlRub, BawlRub), H2(BawlSky, BawlSky), H2(BawlRub, BawlSky)}, V(Sob)},
    {"grief", Mood::Sad, {.35f, .45f, -.6f, .4f}, {.35f, 1, .5f, .1f}, {.80f, .8f, -.70f, 0}, {.3f, .1f, 0, .2f}, {0, 0, 0, .5f}, {.2f, .3f}, {.10f, .02f, .10f, .1f}, {H2(ArmsToHeaven, ArmsToHeaven), H2(HeadInHands, HeadInHands), H2(PoundGround, PoundGround)}, V(Sob)},
    {"despair", Mood::Sad, {.90f, .1f, -.5f, 0}, {.3f, .9f, .5f, .1f}, {.45f, .5f, -.60f, 0}, {0, 0, 0, .3f}, {0, 0, 0, .3f}, {-.2f, .2f}, {.32f, .04f, .05f, .1f}, {H2(ClawHead, ClawHead), H2(PoundGround, PoundGround), H2(HeadInHands, HeadInHands)}, V(Moan)},
    {"hollow", Mood::Numb, {.62f, .05f, -.3f, 0}, {.05f, .4f, .1f, .15f}, {.18f, .42f, -.35f, 0}, {0, 0, 0, .1f}, {0, 0, 0, 0}, {-.05f, .05f}, {.16f, .02f, .02f, 0}, {H2(ReachNothing, ReachNothing), H2(SlowDrop, SlowDrop), H2(PalmsUpLimp, PalmsUpLimp)}, V(Sigh)},
    {"resigned", Mood::Numb, {.26f, .1f, -.35f, 0}, {0, .6f, .1f, .1f}, {0, .5f, -.30f, 0}, {0, 0, 0, .2f}, {0, 0, 0, 0}, {-.5f, .2f}, {.22f, .03f, 0, 0}, {H2(HandsLap, HandsLap), H2(PalmsUpLimp, PalmsUpLimp), H2(SlowDrop, SlowDrop)}, V(Sigh)},
    {"lifeless", Mood::Numb, {.34f, .02f, -.25f, 0}, {-.1f, .2f, 0, .1f}, {.14f, .42f, -.25f, 0}, {0, 0, 0, .1f}, {0, 0, 0, 0}, {-.55f, 0}, {.42f, .05f, .01f, 0}, {H2(DangleForward, DangleForward), H2(TrailingArm, TrailingArm), H2(Limp, Limp)}, V(None)},
    {"forlorn", Mood::Sad, {.70f, .1f, -.45f, 0}, {.2f, .8f, .05f, .2f}, {0, .4f, -.35f, .2f}, {0, 0, 0, .4f}, {0, 0, 0, .1f}, {0, .7f}, {.10f, .02f, .03f, 0}, {H2(HugSelf, HugSelf), H2(RubArm, RubArm), H2(HandsLap, HandsLap)}, V(Hum)},

    {"wince", Mood::Pain, {.28f, .55f, -.05f, .65f}, {-.1f, .25f, .6f, .1f}, {.12f, .85f, -.15f, 0}, {.3f, .75f, 0, 0}, {.2f, 0, 0, .1f}, {-.2f, .6f}, {.10f, .02f, 0, .1f}, {H2(RubSpot, Hang), H2(RubSpot, RubSpot), H2(HugSelf, HugSelf)}, V(Yelp)},
    {"one eye shut", Mood::Pain, {.55f, .5f, 0, .3f}, {0, .2f, .55f, .3f}, {.10f, .8f, -.10f, 0}, {.35f, .7f, 0, 0}, {.5f, 1, .2f, .1f}, {-.1f, 1}, {.10f, .01f, 0, .1f}, {H2(RubSpot, RubSpot), H2(ShakeHand, ShakeHand), H2(RubSpot, Hang)}, V(Yelp)},
    {"ouch", Mood::Pain, {.90f, .1f, -.2f, 0}, {.6f, .5f, .3f, .2f}, {.45f, .3f, 0, .7f}, {0, 0, 0, 0}, {0, 0, 0, .1f}, {-.2f, .8f}, {.05f, 0, .02f, .15f}, {H2(RubSpot, RubSpot), H2(ShakeHand, ShakeHand), H2(HoldWound, HoldWound)}, V(Yelp)},
    {"flinch", Mood::Pain, {.12f, .6f, -.1f, .7f}, {.1f, .4f, .6f, .1f}, {.05f, .7f, -.35f, 0}, {.2f, .9f, 0, 0}, {.1f, 0, 0, .1f}, {-.3f, .4f}, {.14f, .07f, 0, .1f}, {H2(Shield, Shield), H2(HugSelf, HugSelf), H2(ArmOverBrow, ArmOverBrow)}, V(Gasp)},
    {"grimace", Mood::Pain, {.35f, .6f, .15f, .6f}, {-.3f, -.1f, .9f, .1f}, {.25f, 1, -.20f, 0}, {.7f, .95f, 0, 0}, {.2f, .2f, 0, .3f}, {-.1f, .7f}, {.20f, .03f, .02f, .15f}, {H2(GripBelly, GripBelly), H2(HoldWound, Fists), H2(Rigid, Rigid)}, V(Effort)},
    {"through teeth", Mood::Pain, {.20f, .6f, .2f, .75f}, {-.35f, -.2f, 1, .1f}, {.10f, 1, -.10f, 0}, {.55f, 1, 0, 0}, {.1f, 0, 0, .5f}, {-.1f, .5f}, {.15f, .03f, 0, .1f}, {H2(HoldWound, HoldWound), H2(Rigid, Rigid), H2(PressWound, PressWound)}, V(Effort)},
    {"groan", Mood::Pain, {.25f, .4f, -.35f, .45f}, {.1f, .7f, .6f, .1f}, {.40f, .55f, -.45f, .1f}, {.1f, 0, .1f, .2f}, {.1f, 0, 0, .2f}, {-.3f, .3f}, {.28f, .04f, .07f, 0}, {H2(GripBelly, GripBelly), H2(RubSpot, HugSelf), H2(HugSelf, HugSelf)}, V(Moan)},
    {"winded", Mood::Pain, {1.05f, .1f, -.25f, 0}, {.7f, .6f, .4f, .2f}, {.65f, .35f, -.10f, .45f}, {0, 0, .2f, 0}, {0, 0, 0, .2f}, {-.1f, .3f}, {.32f, .05f, 0, .1f}, {H2(HandOnChest, GripBelly), H2(GripBelly, GripBelly), H2(ClutchThroat, ClutchThroat)}, V(Gasp)},
    {"held breath", Mood::Pain, {.85f, .3f, 0, .15f}, {.1f, .3f, .8f, .1f}, {0, .35f, -.20f, .35f}, {0, .5f, 0, .2f}, {0, 0, 0, .4f}, {-.1f, .3f}, {.18f, .02f, 0, .05f}, {H2(PressWound, PressWound), H2(GripBelly, GripBelly), H2(Rigid, Rigid)}, V(None)},
    {"scream", Mood::Pain, {.50f, .5f, -.2f, .45f}, {.35f, .7f, .9f, .1f}, {1.1f, .95f, -.45f, 0}, {.5f, .1f, .3f, 0}, {.1f, 0, 0, .5f}, {.2f, .2f}, {-.18f, 0, .02f, .9f}, {H2(Thrash, Thrash), H2(ClawWound, ClawWound), H2(TearHead, TearHead)}, V(Scream)},
    {"howl", Mood::Pain, {.10f, .5f, -.5f, .7f}, {.5f, 1, .7f, .1f}, {1.05f, .7f, -.60f, 0}, {.2f, 0, .2f, 0}, {0, 0, 0, .5f}, {.5f, .1f}, {-.34f, -.02f, .05f, .4f}, {H2(ClutchStump, ClutchStump), H2(ArchFists, ArchFists), H2(SlapFloor, SlapFloor)}, V(Scream)},
    {"agony, eyes shut", Mood::Pain, {.04f, .8f, -.1f, 1}, {-.1f, .6f, 1, .1f}, {.55f, 1, -.50f, 0}, {.8f, 1, 0, 0}, {.2f, 0, 0, .8f}, {-.2f, .1f}, {.42f, .06f, .03f, .4f}, {H2(ClawWound, ClawWound), H2(WringSelf, WringSelf), H2(ClawFloor, ClawFloor)}, V(Moan)},
    {"agony, eyes wide", Mood::Pain, {1.15f, .1f, -.2f, 0}, {.7f, .9f, .8f, .1f}, {.85f, .6f, -.50f, 0}, {.2f, 0, .3f, 0}, {0, 0, 0, .6f}, {.1f, .1f}, {.10f, .03f, 0, .5f}, {H2(ArchFists, ArchFists), H2(Whirl, Whirl), H2(ClutchStump, ClutchStump)}, V(Scream)},
    {"contorted", Mood::Pain, {.30f, .7f, .3f, .7f}, {-.1f, .7f, 1, .1f}, {.75f, 1, -.35f, 0}, {.9f, .6f, .4f, 0}, {.8f, .7f, .6f, .6f}, {0, .2f}, {.12f, .02f, .04f, .7f}, {H2(BeatHead, BeatHead), H2(BiteArm, BiteArm), H2(Convulse, Convulse)}, V(Scream)},
    {"eyes rolled up", Mood::Pain, {.55f, .05f, -.1f, 0}, {.4f, .5f, .1f, .1f}, {.50f, .5f, -.20f, 0}, {0, 0, .4f, 0}, {.1f, 0, 0, .3f}, {1.25f, 0}, {-.22f, .02f, .02f, .3f}, {H2(Convulse, Convulse), H2(Limp, Limp), H2(FrozenHands, FrozenHands)}, V(Moan)},
    {"swooning", Mood::Pain, {.25f, .05f, -.3f, 0}, {.3f, .6f, .1f, .1f}, {.30f, .4f, -.20f, 0}, {0, 0, .1f, .1f}, {0, 0, 0, .1f}, {.7f, 0}, {.05f, .04f, .18f, 0}, {H2(WipeBrow, Limp), H2(Limp, Limp), H2(DangleForward, DangleForward)}, V(Sigh)},
    {"shivering", Mood::Pain, {.60f, .35f, -.4f, .15f}, {.3f, .85f, .5f, .1f}, {.12f, .8f, -.40f, 0}, {.1f, .8f, 0, 0}, {0, 0, 0, 1}, {-.2f, .4f}, {.27f, .06f, .02f, .2f}, {H2(HugSelf, HugSelf), H2(ClutchStump, ClutchStump), H2(Clasp, Clasp)}, V(Whimper)},
    {"choking", Mood::Pain, {1, .2f, -.2f, .1f}, {.5f, .6f, .7f, .1f}, {.90f, .6f, -.40f, 0}, {.1f, 0, 1.3f, 0}, {.1f, 0, 0, .5f}, {.3f, .2f}, {.30f, .02f, .03f, .6f}, {H2(ClutchThroat, ClutchThroat), H2(ClutchThroat, ClutchThroat), H2(GripBelly, GripBelly)}, V(Gasp)},
    {"spitting blood", Mood::Pain, {.40f, .4f, -.1f, .5f}, {0, .5f, .8f, .1f}, {.70f, .6f, -.35f, .2f}, {.3f, 0, .6f, 0}, {.1f, 0, 0, .3f}, {-.4f, .2f}, {.40f, .04f, .03f, .4f}, {H2(WipeMouth, WipeMouth), H2(GripBelly, GripBelly), H2(HandOnChest, GripBelly)}, V(Moan)},
    {"delirious", Mood::Pain, {.50f, .1f, -.2f, 0}, {.1f, .5f, .2f, .2f}, {.35f, .5f, -.10f, 0}, {0, 0, .5f, 0}, {.2f, 0, .2f, .2f}, {.25f, .05f}, {.10f, .03f, .13f, 0}, {H2(ReachNothing, ReachNothing), H2(PalmsUpLimp, PalmsUpLimp), H2(Limp, Limp)}, V(Mutter)},

    {"dazed", Mood::Daze, {.60f, .05f, -.05f, 0}, {.3f, .2f, .1f, .4f}, {.30f, .5f, -.10f, 0}, {0, 0, .4f, 0}, {.3f, 0, .5f, .1f}, {0, .1f}, {.04f, .02f, .16f, 0}, {H2(HeadInHands, HeadInHands), H2(Hang, Hang), H2(RubSpot, Limp)}, V(Moan)},
    {"shocked", Mood::Daze, {1.1f, .05f, -.1f, 0}, {.8f, .5f, .1f, .3f}, {.50f, .4f, -.10f, .3f}, {0, 0, 0, 0}, {0, 0, 0, .1f}, {0, .4f}, {-.08f, .02f, 0, 0}, {H2(FrozenHands, FrozenHands), H2(Hang, Hang), H2(CoverMouth, Hang)}, V(Gasp)},
    {"unconscious", Mood::Off, {.03f, 0, -.1f, 0}, {0, .1f, 0, .1f}, {.20f, .45f, -.15f, 0}, {0, 0, .2f, 0}, {.1f, 0, 0, 0}, {.4f, 0}, {.10f, .03f, 0, 0}, {H2(Limp, Limp), H2(Limp, Limp), H2(Limp, Limp)}, V(None)},
    {"asleep", Mood::Off, {0, .05f, 0, 0}, {0, 0, 0, .15f}, {.06f, .45f, .04f, .05f}, {0, 0, 0, 0}, {.1f, 0, 0, 0}, {-.3f, 0}, {.08f, .02f, 0, 0}, {H2(HandsLap, HandsLap), H2(Limp, Limp), H2(HandsLap, HandsLap)}, V(None)},
};
static_assert(sizeof(DEF) / sizeof(DEF[0]) == size_t(Mien::Count));
static_assert(int(Mien::Unconscious) >= 60);
#undef V
#undef H2
const MienDef& mienDef(Mien m) { return DEF[size_t(m) < size_t(MIENS) ? size_t(m) : 0]; }

// The course each kind of pain takes across the face. Ends with Count.
struct Course { Ache kind; float from, to; bool seconds; Mien m[6]; };      // seconds: from/to are seconds, otherwise shares of the span
static const Course COURSE[] = {
    {Ache::Bump, 0, .25f, true, {Mien::Flinch, Mien::Ouch, Mien::OneEye, Mien::Count}},
    {Ache::Bump, .1f, 1, false, {Mien::Wince, Mien::OneEye, Mien::Annoyed, Mien::Count}},
    {Ache::Blow, 0, .28f, true, {Mien::Flinch, Mien::Shocked, Mien::Winded, Mien::Count}},
    {Ache::Blow, .1f, .55f, false, {Mien::Grimace, Mien::OneEye, Mien::Groan, Mien::Teeth, Mien::Count}},
    {Ache::Blow, .5f, 1, false, {Mien::Groan, Mien::Glare, Mien::Sad, Mien::Wince, Mien::Dazed, Mien::Count}},
    {Ache::Crash, 0, .45f, true, {Mien::Winded, Mien::Shocked, Mien::AgonyWide, Mien::Count}},
    {Ache::Crash, .08f, .5f, false, {Mien::Groan, Mien::AgonyShut, Mien::Dazed, Mien::Grimace, Mien::HeldBreath, Mien::Count}},
    {Ache::Crash, .45f, 1, false, {Mien::Dazed, Mien::Groan, Mien::Shivering, Mien::SpitBlood, Mien::Count}},
    {Ache::Sting, 0, .22f, true, {Mien::Flinch, Mien::Ouch, Mien::AgonyWide, Mien::Count}},
    {Ache::Sting, .06f, .5f, false, {Mien::Teeth, Mien::OneEye, Mien::Scream, Mien::Grimace, Mien::Count}},
    {Ache::Sting, .45f, 1, false, {Mien::Groan, Mien::Wince, Mien::Teeth, Mien::Count}},
    {Ache::Scrape, 0, .6f, false, {Mien::Grimace, Mien::Teeth, Mien::Scream, Mien::Contorted, Mien::AgonyShut, Mien::Count}},
    {Ache::Scrape, .5f, 1, false, {Mien::Groan, Mien::Wince, Mien::Shivering, Mien::Count}},
    {Ache::Stretch, 0, 1, false, {Mien::Contorted, Mien::Teeth, Mien::Scream, Mien::HeldBreath, Mien::Grimace, Mien::Count}},
    {Ache::Stab, 0, .35f, true, {Mien::Winded, Mien::AgonyWide, Mien::Shocked, Mien::Count}},
    {Ache::Stab, .03f, .38f, false, {Mien::Scream, Mien::AgonyShut, Mien::Contorted, Mien::HeldBreath, Mien::Count}},
    {Ache::Stab, .33f, .72f, false, {Mien::Teeth, Mien::HeldBreath, Mien::Groan, Mien::SpitBlood, Mien::AgonyShut, Mien::Count}},
    {Ache::Stab, .68f, 1, false, {Mien::Groan, Mien::Shivering, Mien::Delirious, Mien::Count}},
    {Ache::Crush, 0, .35f, true, {Mien::AgonyWide, Mien::HeldBreath, Mien::Count}},
    {Ache::Crush, .02f, .42f, false, {Mien::Choking, Mien::Scream, Mien::RolledEyes, Mien::SpitBlood, Mien::Count}},
    {Ache::Crush, .38f, .74f, false, {Mien::SpitBlood, Mien::Groan, Mien::AgonyShut, Mien::Count}},
    {Ache::Crush, .7f, 1, false, {Mien::Shivering, Mien::Delirious, Mien::Swooning, Mien::Count}},
    {Ache::Maim, 0, .42f, true, {Mien::AgonyWide, Mien::Shocked, Mien::Count}},
    {Ache::Maim, .02f, .38f, false, {Mien::Scream, Mien::Howl, Mien::Contorted, Mien::AgonyShut, Mien::AgonyWide, Mien::Count}},
    {Ache::Maim, .34f, .68f, false, {Mien::AgonyShut, Mien::Groan, Mien::Weeping, Mien::RolledEyes, Mien::Teeth, Mien::Count}},
    {Ache::Maim, .64f, 1, false, {Mien::Shivering, Mien::Groan, Mien::Delirious, Mien::Hollow, Mien::Count}},
};

void weigh(const Inner& x, float s[MIENS]) {
    for (int i = 0; i < MIENS; i++) s[i] = 0;
    auto M = [&](Mien m) -> float& { return s[size_t(m)]; };
    auto hump = [](float v, float c, float w) { return std::exp(-sq((v - c) / w)); };
    using N = Mind::Nerve;
    const float ill = sat(1.2f * x.sick), neg = std::max({x.F, x.P, x.A, x.R, x.pain, x.S, x.Sa, x.De}), good = 1 - 0.85f * neg;
    const float run = x.nerve == N::Run, stone = x.nerve == N::Freeze, limp = x.nerve == N::GiveUp;
    const float scared = std::max(x.F, x.P) * (1 - 0.75f * x.De);

    M(Mien::Calm) = 0.22f;
    M(Mien::Bored) = (1.05f * x.B - 0.05f) * (1 - neg);
    M(Mien::Curious) = (0.95f * x.I - 0.06f) * (1 - 0.6f * neg);
    M(Mien::Sleepy) = 0.95f * x.tired + 0.8f * (1 - x.awake) - 0.38f;
    M(Mien::Thinking) = 0.55f * x.plot * (1 - x.scum) + 0.12f * x.I;

    M(Mien::Smile) = (0.85f * x.J + 0.25f * x.H) * (1 - 0.5f * x.scum) * good;
    M(Mien::Beam) = (1.35f * x.J - 0.36f) * good;
    M(Mien::Laugh) = (1.5f * x.J - 0.78f + 0.35f * x.humour * x.J) * good;
    M(Mien::Hopeful) = 1.05f * x.H * (1 - 0.7f * neg) - 0.08f;
    M(Mien::Relieved) = 1.2f * x.Re - 0.12f;
    M(Mien::Tender) = 0.85f * x.fond * good;
    M(Mien::Proud) = 1.0f * x.Sw * (1 - 0.6f * x.scum) * good - 0.08f;

    M(Mien::Smug) = (0.95f * x.Sw + 0.28f * x.scum) * (0.35f + 0.85f * x.scum) * good - 0.03f;
    M(Mien::Sneer) = (0.9f * x.C + 0.35f * x.A) * (0.35f + 0.9f * x.scum) * (1 - 0.7f * scared) - 0.05f;
    M(Mien::TongueOut) = x.scum * (0.75f * x.C + 0.55f * x.high + 0.4f * x.humour) * good - 0.24f;
    M(Mien::Wink) = x.scum * (0.55f * x.Sw + 0.55f * x.J + 0.2f * x.H) * good - 0.12f;
    M(Mien::Gloat) = x.scum * (1.25f * x.gloat + 0.7f * x.C * x.J) * (1 - 0.6f * scared) - 0.05f;
    M(Mien::Greedy) = 1.15f * x.Cr * (0.45f + 0.65f * x.greed) * good - 0.05f;
    M(Mien::Innocent) = x.scum * 1.1f * x.guilt * (1 - x.P) - 0.05f;
    M(Mien::High) = 1.7f * x.high - 0.30f;
    M(Mien::Scornful) = 0.95f * x.C * (0.35f + 0.65f * x.pride) * (1 - 0.7f * scared) - 0.10f;
    M(Mien::Scheming) = x.plot * (0.35f + 0.85f * x.scum);

    M(Mien::Annoyed) = 1.15f * x.A - 0.75f * x.A * x.A + 0.1f * x.temper * x.A;
    M(Mien::Glare) = 1.05f * x.A + 0.2f * x.R - 0.16f;
    M(Mien::Furious) = 1.25f * x.R + 0.35f * x.A - 0.22f;
    M(Mien::Roar) = 1.55f * x.R - 0.62f + 0.25f * x.arousal * x.R;
    M(Mien::Grudge) = 0.85f * x.hate * (1 - 0.5f * scared) + 0.35f * x.A - 0.14f;
    M(Mien::Jealous) = 1.15f * x.E * (1 - 0.5f * neg) - 0.08f;

    M(Mien::Uneasy) = 0.60f * hump(scared, 0.22f, 0.14f);
    M(Mien::Nervous) = 0.66f * hump(scared, 0.36f, 0.15f) * (0.7f + 0.5f * x.jumpy);
    M(Mien::Wary) = 0.64f * hump(scared, 0.42f, 0.17f) * (0.55f + 0.6f * x.near) * (1.25f - 0.6f * x.coward);
    M(Mien::Dread) = 0.90f * hump(scared, 0.62f, 0.20f);
    M(Mien::Terror) = 1.25f * scared - 0.30f + 0.10f * run - 0.25f * x.P;
    M(Mien::Panic) = 1.55f * x.P * (1 - 0.7f * x.De) - 0.30f + 0.18f * run - 0.25f * stone;
    M(Mien::Frozen) = (stone > 0 ? 1.30f * scared - 0.16f : 0.f) + (x.frozen ? 1.1f : 0.f);
    M(Mien::Begging) = (0.85f * scared) * (0.40f + 0.75f * x.coward) * (0.45f + 0.7f * x.near) * (1 - 0.8f * x.A) + 0.38f * x.plea * (1 - x.R) * (1 - x.De);
    M(Mien::Cower) = 1.05f * scared * (0.25f + 0.85f * x.coward) * (0.45f + 0.6f * x.near) - 0.12f * run;
    M(Mien::Horror) = x.witness * (0.45f + 0.85f * scared) * (1 - 0.8f * x.gloat);

    M(Mien::Bashful) = 0.95f * x.S - 0.45f * x.S * x.S;
    M(Mien::Mortified) = 1.25f * x.S - 0.38f + (x.naked ? 0.15f * x.S : 0.f);
    M(Mien::Indignant) = 2.1f * x.S * std::max(x.A, x.R) + (x.naked ? 0.45f * x.S * x.temper : 0.f);

    M(Mien::Disgusted) = 1.1f * x.G * (1 - 0.5f * scared) - 0.12f;
    M(Mien::Queasy) = 1.05f * ill + 0.25f * x.G - 0.18f;

    M(Mien::Sad) = 0.95f * x.Sa * (1 - 0.4f * x.R) - 0.08f;
    M(Mien::Weeping) = 1.35f * x.tears + 0.35f * x.Sa - 0.32f;
    M(Mien::Bawling) = 2.6f * x.tears + 0.25f * std::max(x.S, x.Sa) - 1.40f;          // when it can hold nothing back any more
    M(Mien::Grief) = 1.3f * x.Gr - 0.20f;
    M(Mien::Despair) = (1.25f * x.De - 0.25f) * (0.55f + 0.5f * x.arousal + 0.4f * x.F) * (1 - 0.45f * limp);
    M(Mien::Hollow) = 1.15f * x.De * (1 - 0.6f * scared) - 0.28f;
    M(Mien::Resigned) = 0.9f * x.De * (1 - 0.5f * x.arousal) + 0.22f * limp * std::max(scared, x.De) - 0.16f;
    M(Mien::Lifeless) = 1.4f * x.De * x.De * (1 - 0.5f * x.R) + 0.30f * limp * std::max(x.F, x.De) + (x.away ? 1.2f : 0.f) - 0.12f;
    M(Mien::Forlorn) = 0.75f * x.Lo * (1 - x.J) - 0.12f;

    M(Mien::Groan) = 1.05f * x.pain - 0.24f;
    M(Mien::Wince) = 0.85f * x.pain - 0.16f;
    M(Mien::Teeth) = 0.95f * x.pain * (0.6f + 0.4f * x.temper) - 0.20f;
    M(Mien::Grimace) = 1.0f * x.pain - 0.26f;
    M(Mien::Shivering) = 0.55f * x.pain * (1 - x.arousal) + 0.3f * scared * x.pain;
    M(Mien::Dazed) = 1.15f * x.dizzy;
    M(Mien::SpitBlood) = 1.1f * x.mouthBlood;
    M(Mien::Choking) = 0.95f * x.mouthBlood * x.arousal;

    // the present pain runs its course
    if (x.ordeal.kind != Ache::None) {
        const Ordeal& o = x.ordeal;
        const float u = o.t / std::max(o.span, 0.01f), force = (0.42f + 0.24f * float(o.tier())) * (0.55f + 0.45f * o.force) * (1 - 0.45f * u);
        for (const Course& c : COURSE) {
            if (c.kind != o.kind || !(c.seconds ? o.t >= c.from && o.t < c.to : u >= c.from && u < c.to && o.t > 0.2f)) continue;
            for (Mien m : c.m) {
                if (m == Mien::Count) break;
                float w = force + (c.seconds ? 0.5f : 0.f);
                if (m == Mien::Annoyed || m == Mien::Glare) w *= 0.4f + 1.0f * x.temper;
                if (m == Mien::Sad || m == Mien::Weeping) w *= 0.55f + x.tears;
                M(m) = std::max(M(m), w + 0.10f * (seedFloat(x.seed * 13 + uint64_t(m)) - 0.5f));
            }
        }
    }
    // hands that are busy want a face that goes with it
    auto only = [&](std::initializer_list<Mien> ok, float k) {
        for (int i = 0; i < MIENS; i++) {
            bool in = false;
            for (Mien m : ok) in |= int(m) == i;
            if (in) s[i] += 0.45f * k; else if (DEF[i].mood != Mood::Pain && DEF[i].mood != Mood::Off) s[i] -= 0.35f * k;
        }
    };
    const float k = sat(x.urge);
    switch (x.order) {
        case Act::Punch: case Act::Stab: case Act::Swat: case Act::Blow: case Act::Aim:
            if (x.scum > 0.45f && x.R < 0.5f) only({Mien::Gloat, Mien::Sneer, Mien::Furious, Mien::Glare}, k);
            else only({Mien::Furious, Mien::Roar, Mien::Glare, Mien::Grudge, Mien::Teeth}, k);
            break;
        case Act::Push: only({Mien::Furious, Mien::Glare, Mien::Scheming, Mien::Gloat, Mien::Terror, Mien::Teeth}, k); break;
        case Act::Eat: only({Mien::Greedy, Mien::Smile, Mien::Calm, Mien::Curious, Mien::High}, 0.8f * k); break;
        case Act::HandsKnees: only({Mien::Winded, Mien::HeldBreath, Mien::Groan, Mien::Uneasy, Mien::Teeth}, k); break;
        case Act::Rip: case Act::Knead: only({Mien::Teeth, Mien::Annoyed, Mien::Uneasy, Mien::Thinking, Mien::Grimace}, 0.8f * k); break;
        case Act::Wrap: case Act::LickHand: only({Mien::Uneasy, Mien::Tender, Mien::Wince, Mien::Teeth, Mien::Dread, Mien::Sad}, 0.8f * k); break;
        case Act::CoverEye: only({Mien::OneEye, Mien::AgonyShut, Mien::Contorted, Mien::Howl, Mien::Groan, Mien::Weeping}, k); break;
        case Act::Reload: case Act::Scribble: only({Mien::Thinking, Mien::Scheming, Mien::Curious, Mien::Glare}, k); break;
        case Act::CrackFists: only({Mien::Glare, Mien::Sneer, Mien::Smug, Mien::Scheming}, k); break;
        case Act::Grip: only({Mien::Dread, Mien::Horror, Mien::Furious, Mien::Glare, Mien::Weeping, Mien::Teeth, Mien::Panic}, 0.8f * k); break;
        case Act::LiftLid: only({Mien::Dread, Mien::Uneasy, Mien::Horror, Mien::Sad}, k); break;
        case Act::StrokeHead: case Act::HoldHand: only({Mien::Tender, Mien::Sad, Mien::Weeping, Mien::Grief, Mien::Hollow, Mien::Forlorn}, k); break;
        case Act::PeekFingers: case Act::NapeCover: only({Mien::Terror, Mien::Cower, Mien::Dread, Mien::Panic, Mien::Horror}, k); break;
        case Act::PointTremble: only({Mien::Horror, Mien::Terror, Mien::Shocked, Mien::Dread}, k); break;
        case Act::Grovel: only({Mien::Begging, Mien::Weeping, Mien::Dread, Mien::Bashful, Mien::Sad}, k); break;
        case Act::BiteFist: case Act::HugLow: only({Mien::Weeping, Mien::Grief, Mien::Groan, Mien::Dread, Mien::Sad, Mien::Shivering}, k); break;
        case Act::BawlRub: case Act::BawlSky: only({Mien::Bawling, Mien::Howl}, 1.2f * k); break;
        case Act::Thrash: case Act::SlapFloor: case Act::ClawWound: case Act::TearHead: case Act::BeatHead: case Act::Whirl: only({Mien::Scream, Mien::Howl, Mien::Contorted, Mien::AgonyShut, Mien::AgonyWide}, k); break;
        case Act::ReachOut: only({Mien::Begging, Mien::Howl, Mien::AgonyWide, Mien::Scream}, k); break;
        case Act::BiteArm: case Act::ArchFists: case Act::WringSelf: only({Mien::AgonyShut, Mien::Teeth, Mien::Contorted, Mien::Grimace}, k); break;
        case Act::SmearEyes: only({Mien::Weeping, Mien::Bawling, Mien::Sad, Mien::Wince, Mien::OneEye}, 0.8f * k); break;
        case Act::Stretch: only({Mien::Sleepy, Mien::Calm, Mien::Relieved, Mien::Smile}, k); break;
        case Act::Pat: only({Mien::Tender, Mien::Smile, Mien::Uneasy, Mien::Sad}, k); break;
        case Act::Tend: case Act::Hug: only({Mien::Tender, Mien::Uneasy, Mien::Sad, Mien::Dread, Mien::Weeping}, k); break;
        case Act::Wave: only({Mien::Smile, Mien::Beam, Mien::Tender}, k); break;
        case Act::Cheer: only({Mien::Beam, Mien::Laugh, Mien::High, Mien::Smile}, k); break;
        case Act::Beg: case Act::Supplicate: only({Mien::Begging, Mien::Weeping, Mien::Dread}, k); break;
        case Act::Point: only({Mien::Sneer, Mien::Gloat, Mien::Scornful, Mien::Curious, Mien::Glare, Mien::Horror}, 0.7f * k); break;
        case Act::HighFive: case Act::Clap: case Act::Sway: case Act::FistPump: only({Mien::Beam, Mien::Laugh, Mien::Smile, Mien::High}, k); break;
        case Act::ThumbUp: case Act::Flex: only({Mien::Smug, Mien::Proud, Mien::Wink, Mien::Beam}, k); break;
        case Act::Salute: only({Mien::Proud, Mien::Calm, Mien::Smile, Mien::Tender}, k); break;
        case Act::ShooAway: case Act::ElbowOut: only({Mien::Annoyed, Mien::Glare, Mien::Scornful, Mien::Sneer}, k); break;
        case Act::TapHead: only({Mien::Scornful, Mien::Sneer, Mien::Annoyed, Mien::Smug}, k); break;
        case Act::Listen: only({Mien::Curious, Mien::Thinking, Mien::Wary, Mien::Calm}, 0.8f * k); break;
        case Act::Peer: only({Mien::Curious, Mien::Hopeful, Mien::Wary, Mien::Thinking}, 0.8f * k); break;
        case Act::KnockUp: only({Mien::Uneasy, Mien::Panic, Mien::Dread, Mien::Annoyed, Mien::Nervous}, k); break;
        case Act::CountFingers: only({Mien::Thinking, Mien::Curious, Mien::Bored}, k); break;
        case Act::YawnCover: only({Mien::Sleepy, Mien::Bored}, k); break;
        case Act::Haul: case Act::PinDown: if (x.scum > 0.45f) only({Mien::Gloat, Mien::Teeth, Mien::Roar, Mien::Furious}, 1.2f * k); else only({Mien::Furious, Mien::Roar, Mien::Teeth, Mien::Grudge}, 1.2f * k); break;
        case Act::HoldNose: case Act::Fan: only({Mien::Disgusted, Mien::Annoyed, Mien::Wince, Mien::Queasy}, k); break;
        case Act::Sneeze: only({Mien::OneEye, Mien::Wince, Mien::Queasy}, 1.2f * k); break;
        case Act::BlowNose: only({Mien::Sad, Mien::Queasy, Mien::Sleepy, Mien::Annoyed}, k); break;
        case Act::Bow: only({Mien::Calm, Mien::Tender, Mien::Bashful, Mien::Resigned}, k); break;
        case Act::Bless: only({Mien::Tender, Mien::Proud, Mien::High, Mien::Calm}, k); break;
        case Act::Conduct: case Act::March: only({Mien::Proud, Mien::Beam, Mien::Smile, Mien::Teeth}, 0.8f * k); break;
        case Act::Telescope: case Act::TipToe: only({Mien::Curious, Mien::Hopeful, Mien::Wary}, k); break;
        case Act::HeartArms: case Act::WaveBoth: case Act::BellyDrum: case Act::Juggle: case Act::Swim: only({Mien::Beam, Mien::Laugh, Mien::Smile, Mien::Wink}, k); break;
        case Act::Balance: only({Mien::HeldBreath, Mien::Teeth, Mien::Uneasy, Mien::Smile}, 0.8f * k); break;
        case Act::ShadowBox: only({Mien::Teeth, Mien::Glare, Mien::Proud, Mien::Smug}, k); break;
        case Act::ThumbDown: only({Mien::Scornful, Mien::Sneer, Mien::Annoyed}, k); break;
        case Act::Cradle: case Act::Offer: only({Mien::Tender, Mien::Smile, Mien::Bashful, Mien::Calm}, k); break;
        case Act::Hush: only({Mien::Wary, Mien::Uneasy, Mien::Scheming, Mien::Annoyed}, k); break;
        case Act::HoldIt: only({Mien::HeldBreath, Mien::Teeth, Mien::Nervous, Mien::Panic}, k); break;
        case Act::Facepalm: only({Mien::Annoyed, Mien::Resigned, Mien::Bored, Mien::Sad}, 0.8f * k); break;
        case Act::Limp: only({Mien::Lifeless, Mien::Resigned, Mien::Sleepy, Mien::Hollow}, k); break;
        case Act::Scratch: only({Mien::Disgusted, Mien::Annoyed, Mien::Bored, Mien::Calm, Mien::Teeth}, 0.6f * k); break;
        default: break;
    }
    if (x.wish != Mien::Count) M(x.wish) += 0.55f * (1 - 0.7f * scared) * (1 - 0.8f * x.pain);
    // everyone has faces it makes more readily than others
    for (int i = 0; i < MIENS; i++) s[i] += s[i] > 0.05f ? 0.16f * (seedFloat(x.seed * 97 + uint64_t(i) * 31) - 0.5f) : 0;
    if (x.awake < 0.12f) M(Mien::Unconscious) = 9;
    else if (x.awake < 0.3f) M(Mien::Swooning) = std::max(M(Mien::Swooning), 0.9f);
}
