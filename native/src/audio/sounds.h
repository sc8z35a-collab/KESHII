// Names shared by the game and the mixer.
#pragma once
#include <cstdint>

#include "core/math.h"

enum class Snd : uint8_t {
    Thud, Slap, Clank, Splat, Drip, Squish, Rip, SleeveSlide, SleevePop, Snip, Blade, Slice, Rub, Wipe, Crush, Creak, Steam, Gate, Deny, Accept, Coin, Tape, Card, CardBurst,
    Knock, Crunch, Step, Door, Tap, Swish, Pour, Click, Camera, Stamp, Flap, Sting,
    GlassTap, GlassKnock, Rattle, Latch, Cloth, PowerOff, PowerOn, Bounce, Needle, Ladder, Punch, Stab, Bag, Phone, Beat, Lick, Fall, Shot, Ricochet, Gulp, Count
};
// Continuous layers, each with a level the game sets every frame.
enum class Loop : uint8_t { Line, Room, Pit, Home, Belt, Hydraulics, Flies, Heart, Drone, Tension, Rub, Lift, Suction, Outside, Count };

struct SoundReq {
    Snd id = Snd::Count;       // Count: a voice
    int clip = -1;             // which recording, when it is a voice
    vec3 at;
    float gain = 1, pitch = 1;
    int who = -1;              // speaker
    float rasp = 0;
    float wall = 0;            // 0 open air, 1 behind glass, 2 inside cardboard
};
