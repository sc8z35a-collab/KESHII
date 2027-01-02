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
    ChinRub, HandOnChest, ShakeFist, WipeBrow, Push, Tend, SwingArms, LeapArms, Prop,
    // blows in all their kinds (Swing), one after the other from wind-up to recoil
    Blow,
    // out of breath; tearing cloth; tying it round; licking what bleeds; a pat; a hand on what was an eye
    HandsKnees, Rip, Wrap, LickHand, Pat, CoverEye,
    // weapons
    Aim, Reload, CrackFists,
    // another body in its hands: gripped and shaken, a lid lifted, a head stroked, a hand held
    Grip, LiftLid, StrokeHead, HoldHand,
    // fear, shame and grief once more
    PeekFingers, Grovel, NapeCover, PointTremble, BiteFist, HugLow, SmearEyes,
    // by itself
    Knead, Scribble, Stretch, Dust,
    // in company: talking with the hands, greeting, showing off, and what hands do to somebody who lies there
    HighFive, Clap, Salute, ThumbUp, ShooAway, Listen, Peer, ArmsWide, FistPump, ElbowOut, KnockUp, CountFingers,
    TalkHands, TalkSelf, TapHead, YawnCover, Flex, Sway, Haul, PinDown, Facepalm,
    // air that stinks, a nose that runs; manners; leading others; keeping watch; play; and holding on to what must be held on to
    HoldNose, Fan, Sneeze, BlowNose, Bow, Bless, Conduct, March, Telescope, HeartArms, Balance, ShadowBox, Dig, ThumbDown, Cradle, WaveBoth, BellyDrum, Hush, Juggle, Offer, CatchLow, Swim, HoldIt, TipToe,
    // pain beyond bearing, and crying with the whole body
    Thrash, SlapFloor, ClawWound, TearHead, BeatHead, ReachOut, BiteArm, ArchFists, Whirl, WringSelf, BawlRub, BawlSky,
    Count
};
constexpr int ACTS = int(Act::Count);

// How a blow is dealt. CONTACT: at which part of its course it lands.
enum class Swing : uint8_t { Jab, Cross, Hook, Uppercut, Hammer, BodyBlow, Slap, Backhand, Headbutt, Charge, DoubleFist, Elbow, Spin, Stomp, Pummel, Throttle, Count };
constexpr float CONTACT = 0.42f;
inline bool twoHanded(Swing s) { return s == Swing::Hammer || s == Swing::Headbutt || s == Swing::Charge || s == Swing::DoubleFist || s == Swing::Stomp || s == Swing::Pummel || s == Swing::Throttle; }

// Everything is described for the arm at x>0; target and down are given in that arm's mirrored frame.
// side +1 leads, -1 follows. vig: 0..1 liveliness; for SwingArms and LeapArms the phase of the stride, -1..1.
// For Act::Blow t is the course of the blow, 0..1, and style its Swing.
body::HandPose gesture(Act a, int side, float t, float vig, vec3 target, vec3 down, uint32_t seed, int style = 0);
// Needs quick muscles; needs a target; both hands are where the pain is.
bool quickAct(Act a);
