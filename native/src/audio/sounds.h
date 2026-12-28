// Names shared by the game and the mixer.
#pragma once
#include <cstdint>

#include "core/math.h"

enum class Snd : uint8_t {
    Thud, Slap, Clank, Splat, Drip, Squish, Rip, SleeveSlide, SleevePop, Snip, Blade, Slice, Rub, Wipe, Crush, Creak, Steam, Gate, Deny, Accept, Coin, Tape, Card, CardBurst,
    Knock, Crunch, Step, Door, Tap, Swish, Pour, Click, Camera, Stamp, Flap, Sting, Count
};
// Continuous layers, each with a level the game sets every frame.
enum class Loop : uint8_t { Line, Room, Pit, Home, Belt, Hydraulics, Flies, Heart, Drone, Tension, Rub, Lift, Count };

struct SoundReq {
    Snd id = Snd::Count;       // Count: a voice
    uint8_t voice = 0;         // Voice
    vec3 at;
    float gain = 1, pitch = 1;
    int who = -1;              // speaker
    int throat = 0;
    float rasp = 0;
};
