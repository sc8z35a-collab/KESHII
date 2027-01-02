// Names shared by the game and the mixer.
#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

#include "core/math.h"

namespace voice { struct Line; }

enum class Snd : uint8_t {
    Thud, Slap, Clank, Splat, Drip, Squish, Rip, SleeveSlide, SleevePop, Snip, Blade, Slice, Rub, Wipe, Crush, Creak, Steam, Gate, Deny, Accept, Coin, Tape, Card, CardBurst,
    Knock, Crunch, Step, Door, Tap, Swish, Pour, Click, Camera, Stamp, Flap, Sting,
    GlassTap, GlassKnock, Rattle, Latch, Cloth, PowerOff, PowerOn, Bounce, Needle, Ladder, Punch, Stab, Bag, Phone, Beat, Lick, Fall, Shot, Ricochet, Gulp,
    // the body's own noises, what hands do, floors and small things
    Fart, FartLong, FartSqueak, Pee, PeeDrip, Burp, Growl, Munch, Sniff, Spurt, Shiver, HandClap, Pat, Scratch, Hug, Grab, SetDown, Whoosh, Guard, BodyFall,
    Drum, ChestThump, Paper, StepCard, StepMetal, StepGlass, Straw, Juice, Snap, Sweep, Sizzle, GunCock, LeadSnap, Ping, Count
};
// Continuous layers, each with a level the game sets every frame.
enum class Loop : uint8_t { Line, Room, Pit, Home, Belt, Hydraulics, Flies, Heart, Drone, Tension, Rub, Lift, Suction, Outside, Count };

struct SoundReq {
    Snd id = Snd::Count;       // Count: a voice
    int clip = -1;             // which recording, when it is a voice
    vec3 at;
    float gain = 1, pitch = 1;
    int who = -1;              // speaker
    float rasp = 0, tremble = 0;        // how rough, and how much it shakes
    float wall = 0;            // 0 open air, 1 behind glass, 2 inside cardboard
    float from = 0;            // seconds of it that are over already
    float reach = 0.55f;       // metres at which half of it is left: what small bodies do is heard near by; cars, shutters and people farther off
    std::shared_ptr<const voice::Line> line;       // what is said, when it is words: they are spoken there and then
};

// What a mouth is doing just now: how loud, in which shape (voice::Lips), and whether this is the syllable that carries the word.
struct Mouth { float level = 0; uint8_t lips = 0; float beat = 0; };

// What two small loudspeakers can tell apart: the same effect does not start twice within a moment, and of many at once the loudest stay.
class SoundGate {
  public:
    void pass(std::vector<SoundReq>& q, float dt) {
        t_ += double(dt);
        while (!past_.empty() && t_ - past_.front().at > 0.30) past_.erase(past_.begin());
        auto knock = [](Snd s) { return s == Snd::Thud || s == Snd::Slap || s == Snd::Clank || s == Snd::Bounce || s == Snd::Punch || s == Snd::Fall || s == Snd::Tap || s == Snd::Knock || s == Snd::GlassKnock; };
        std::vector<size_t> order;
        for (size_t i = 0; i < q.size(); i++) if (q[i].id != Snd::Count) order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return q[a].gain > q[b].gain; });
        std::vector<bool> drop(q.size());
        for (size_t i : order) {
            const SoundReq& r = q[i];
            int all = 0, knocks = 0;
            bool twin = false;
            for (const Past& p : past_) {
                all++, knocks += knock(p.id);
                twin |= p.id == r.id && t_ - p.at < 0.055 && r.gain < 1.6f * p.gain;
            }
            if (twin || all >= 14 || (knock(r.id) && knocks >= 5)) drop[i] = true;
            else past_.push_back({r.id, r.gain, t_});
        }
        size_t n = 0;
        for (size_t i = 0; i < q.size(); i++) if (!drop[i]) { if (n != i) q[n] = q[i]; n++; }
        q.resize(n);
    }

  private:
    struct Past { Snd id; float gain; double at; };
    std::vector<Past> past_;
    double t_ = 0;
};
