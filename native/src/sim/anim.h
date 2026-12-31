// From an inner state to a visible one: face, gaze, arms, posture, voice.
#pragma once
#include "audio/sounds.h"
#include "audio/topics.h"
#include "sim/eraser.h"
#include "sim/gesture.h"
#include "sim/mien.h"
#include "sim/physics.h"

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
    vec3 lean{};                   // the body goes along: forward, sideways, twist (rad)
    float ph = -1;                 // course of a blow
    Swing style = Swing::Jab;
    int arm = 0;                   // which one leads: 1 its left, -1 its right, 0 whichever is nearer
};

struct Anim {
    // smoothed outputs
    FaceGpu face{};
    body::HandPose hand[2];
    vec4 pose0, pose1;
    float blush = 0, sweat = 0;
    // internals
    Mien mien = Mien::Calm;        // the face it is making; the hands follow it
    float mienT = 0, mienHold = 0, mienScore = 0;
    int pairI = 0, lead = 1;       // which of its gestures, which arm leads
    float pairT = 0;
    Act act[2] = {Act::Hang, Act::Hang};
    float actT[2] = {0, 0}, dwell[2] = {0, 0};
    float tempo[2] = {1, 1}, reach[2] = {1, 1}, spell[2] = {1, 1}, pause[2] = {};      // how fast, how wide, and when a hand rests in the middle of it
    float gore = 0;                // blood in its mouth, seconds
    float crouch = 0, floorY = -1e9f, tall = 0, tallV = 0;
    int leadNow_ = 1;
    float dizzy = 0;
    vec2 gaze, gazeTo;
    float gazeHold = 0, blink = 1, blinkWait = 1.5f;
    float breath = 0, beat = 0, t = 0;
    vec3 sway, swayV;              // bend spring: x forward, y sideways, z twist
    vec3 lastV;                    // for inertia
    float pulse = 0;
    float eyeRed = 0, swell = 0;
    float flush = 0;               // blood that has run to the head because it hangs lower than the heart
    Mouth mouth;                   // what is really heard from it at this moment; the lips form it
    float voiceLevel = 0;          // the same, how loud
    float talk = 0, stress = 0;    // it is in the middle of a sentence; the syllable that carries the word
    vec3 lipsNow;                  // open, wide, pursed
    float voiceWait = 0.5f;
    Voice say = Voice::None;       // request, consumed by the world each frame
    Topic about = Topic::Count;    // the same in words, if it has any
    float sayForce = 0, words = 0; // how loud; how likely it finds words
    float reel = 0;                // shaken after an impact
    float poker = 0;
    float chew = 0, lick = 0;
    // the hands have weight: they are pulled to where they want to be, lag behind, swing past, and dangle when let go
    body::HandPose shown[2];
    vec3 wristP[2], wristV[2];
    bool wristOn = false;
    float wiggle = 0;              // external: joy bounce, struggling
    int glance = 0;                // what the eyes are after: 0 idle, 1 threat, 2 person of interest
    Rng rng;

    struct In {
        const bool* may = nullptr;              // for every face whether it goes with what it feels (heart::faces)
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
        float neckY = 42, neck = 0, belly = 0;
        Order order;
        bool quietTime = false;    // asleep
        int armed = -1;            // the hand that holds a blade
        float floor = -1e9f;       // height of whatever it stands or lies on
        bool talking = false;      // in the middle of a sentence
        mind::Place place = mind::AT_BELT;
        float stride = 0;          // -1..1: the swing of its steps, or how far a leap has gone
        const phys::Box* near = nullptr;      // what is around it: neither hands nor head may enter
        int nears = 0;
        Mien wish = Mien::Count;   // the face its present doing calls for
        float guilt = 0, plot = 0, gloat = 0, hate = 0, fond = 0;
        bool pinned = false;
        float poker = 0;           // hides what it feels behind a smile, 0..1
    };
    void start(const Eraser& e);
    // g must already hold the transform and the static shape (Eraser::toGpu).
    void update(Eraser& e, EraserGpu& g, const In& in);
    // nail: where its palms are nailed down, how: 0 free .. 1 fast.
    void finish(const Eraser& e, EraserGpu& g, ArmGpu arms[2], const vec3* nail = nullptr, const float* how = nullptr) const;
    void utter(Voice v, float force, Topic t = Topic::Count, float w = 0.6f) {
        if (force > sayForce) say = v, sayForce = force, about = t, words = t == Topic::Count ? 0.f : w;
    }
    // Immediate, unconsidered reactions to an event.
    void jolt(const Eraser& e, const mind::Event& ev);

  private:
    void chooseMien(const Eraser& e, const In& in);
    void chooseActs(const Eraser& e, const EraserGpu& g, const In& in);
    void elbows(const Eraser& e, const EraserGpu& posed, const In& in);
    float swivel[2] = {}, tuck[2] = {};      // how far the elbow has turned aside; how far the hand is drawn back
    int8_t tuckTo[2] = {-1, -1};
    void clear(const Eraser& e, const EraserGpu& posed, const In& in);
    void swing(const Eraser& e, const EraserGpu& g, const In& in);
    void faceTargets(const Eraser& e, const In& in, FaceGpu& f) const;
    void speak(const Eraser& e, const In& in);
};
