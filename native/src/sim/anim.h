// From an inner state to a visible one: face, gaze, arms, posture, voice.
#pragma once
#include "audio/topics.h"
#include "sim/eraser.h"

enum class Act : uint8_t {
    Hang, Shield, CoverMouth, CoverEyes, Beg, PushAway, Cling, Punch, Fists, RubHands, HideBody, HoldSleeve, HoldWound, WipeTears, Point, Cheer,
    Reach, Crawl, Brace, Flail, Limp, Scratch, Eat, Swat, Hug, HeadInHands, Crossed, Climb, Stab, Wave, Clutch, Count
};

// What it wants to utter; the audio side picks a recording that fits its throat.
enum class Voice : uint8_t {
    None, Scream, Yelp, Whimper, Sob, Plead, Angry, Taunt, Laugh, Happy, Sigh, Effort, Gasp, Hum, Disgust, Shy, Moan, Death, Chew, Mutter, Beg, Boast, Count
};
constexpr int VOICES = int(Voice::Count);

struct Order {                     // something deliberate the world has decided it is doing
    Act act = Act::Count;          // Count: nothing in particular
    vec3 target;                   // world
    float urge = 0;                // against its feelings, 0..1.5
    float left = 0;                // seconds
    vec3 target2;                  // for the other hand, when `two`
    bool two = false;
};

struct Anim {
    // smoothed outputs
    FaceGpu face{};
    body::HandPose hand[2];
    vec4 pose0, pose1;
    float blush = 0, sweat = 0;
    // internals
    Act act[2] = {Act::Hang, Act::Hang};
    float actT[2] = {0, 0}, dwell[2] = {0, 0};
    vec2 gaze, gazeTo;
    float gazeHold = 0, blink = 1, blinkWait = 1.5f;
    float breath = 0, beat = 0, t = 0;
    vec3 sway, swayV;              // bend spring: x forward, y sideways, z twist
    vec3 lastV;                    // for inertia
    float pulse = 0;
    float eyeRed = 0, swell = 0;
    float voiceLevel = 0;          // mouth follows the sound actually played
    float voiceWait = 0.5f;
    Voice say = Voice::None;       // request, consumed by the world each frame
    Topic about = Topic::Count;    // the same in words, if it has any
    float sayForce = 0, words = 0; // how loud; how likely it finds words
    float reel = 0;                // shaken after an impact
    float chew = 0, lick = 0;
    // the hands have weight: they are pulled to where they want to be, lag behind, swing past, and dangle when let go
    body::HandPose shown[2];
    vec3 wristP[2], wristV[2];
    bool wristOn = false;
    float wiggle = 0;              // external: joy bounce, struggling
    int glance = 0;                // what the eyes are after: 0 idle, 1 threat, 2 person of interest
    Rng rng;

    struct In {
        float dt = 1.f / 60;
        vec3 eye;                  // the player's eye, world
        vec3 look;                 // what draws its attention, world
        float lookPull = 0;        // 0 idle glance .. 1 cannot look away
        vec3 hand;                 // the inspector's fingertip, world
        float handNear = 0;        // 0 far .. 1 touching
        bool held = false, lying = false, airborne = false, boxed = false;
        float sleeveTug = 0;
        vec3 vel;                  // of the body
        float stretch = 0;         // forced by the fingers, plus neck
        float neckY = 42, neck = 0;
        Order order;
        bool quietTime = false;    // asleep
        int armed = -1;            // the hand that holds a blade
        float floor = -1e9f;       // height of whatever it stands or lies on
        bool talking = false;      // in the middle of a sentence
        mind::Place place = mind::AT_BELT;
    };
    void start(const Eraser& e);
    // g must already hold the transform and the static shape (Eraser::toGpu).
    void update(Eraser& e, EraserGpu& g, const In& in);
    void finish(const Eraser& e, EraserGpu& g, ArmGpu arms[2]) const;
    void utter(Voice v, float force, Topic t = Topic::Count, float w = 0.6f) {
        if (force > sayForce) say = v, sayForce = force, about = t, words = t == Topic::Count ? 0.f : w;
    }
    // Immediate, unconsidered reactions to an event.
    void jolt(const Eraser& e, const mind::Event& ev);

  private:
    void chooseActs(const Eraser& e, const EraserGpu& g, const In& in);
    void swing(const Eraser& e, const EraserGpu& g, const In& in);
    void faceTargets(const Eraser& e, const In& in, FaceGpu& f) const;
    void speak(const Eraser& e, const In& in);
};
body::HandPose gesture(Act a, int side, float t, float vigour, vec3 target, vec3 down, uint32_t seed);
