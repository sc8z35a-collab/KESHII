// What the arms can say. Every gesture is a pose of one hand over time.
#pragma once
#include "sim/body.h"

enum class Act : uint8_t {
    Hang, Shield, CoverMouth, CoverEyes, Beg, PushAway, Cling, Punch, Fists, RubHands, HideBody, HoldSleeve, HoldWound, WipeTears, Point, Cheer,
    Reach, Crawl, Brace, Flail, Limp, Scratch, Eat, Swat, Hug, HeadInHands, Crossed, Climb, Stab, Wave, Clutch,
    // fear and unease
    PalmsOut, HugSelf, BiteFingers, CoverEars, ClaspOverhead, ArmOverBrow, DragCheeks, FrozenHands, Rigid, Clasp, WringHands, RubArm, TugCollar, DrumFingers, NibbleNails,
    // despair
    ClawHead, PoundGround, ArmsToHeaven, FaceBuried, ReachNothing, Supplicate,
    // no strength left for anything
    DangleForward, PalmsUpLimp, TrailingArm, SlowDrop, HandsLap,
    // pain
    RubSpot, ClutchStump, GripBelly, ShakeHand, ClawFloor, PressWound, Convulse, ClutchThroat, WipeMouth,
    // cheek
    Shrug, Flick, HandsHips, SlowClap, Beckon, PointLaugh, FingerWag, MoneyRub, ChestThump, Akanbe, HoldSides, Dance, HandsBehind, Steeple,
    // the rest
    ChinRub, HandOnChest, ShakeFist, WipeBrow, Push, Tend, SwingArms, LeapArms, Prop, Count
};
constexpr int ACTS = int(Act::Count);

// Everything is described for the arm at x>0; target and down are given in that arm's mirrored frame.
// side +1 leads, -1 follows. vig: 0..1 liveliness; for SwingArms and LeapArms the phase of the stride, -1..1.
body::HandPose gesture(Act a, int side, float t, float vig, vec3 target, vec3 down, uint32_t seed);
// Needs quick muscles; needs a target; both hands are where the pain is.
bool quickAct(Act a);
