// What one of them makes of another. Nobody can look into anybody's head: there is only what can be seen and heard (a face, a wound, how it
// stands, what it is doing and to whom, a sob from behind the wall), taken in by eyes and ears that may be poor, and read by somebody who may
// be mistaken. Whatever is decided about another starts from here and never from what goes on inside that other one (REQUIREMENTS 588, 591, 598).
#pragma once
#include "core/math.h"

struct Glimpse {
    enum Doing : uint8_t { Stands, Sleeps, Lies, Attacks, Quarrels, Flees, Cares, Talks, Eats, Begs, Works, Plays, Mourns, DOINGS };
    int who = -1;
    double at = -1e9;                            // when it was last seen or heard
    double eyed = -1e9, asked = -1e9, kept = -1e9, called = -1e9;      // when I last looked it over, asked after it, kept out of its way, called others for it
    float sure = 0;                              // how well I have it before me, 0..1
    vec3 where;
    float wound = 0, hurt = 0, sad = 0, afraid = 0, angry = 0, scorn = 0, glad = 0, weak = 0, hungry = 0;        // as it looks to me, 0..1
    float threat = 0;                            // what it might do to me
    Doing doing = Stands;
    int on = -1;                                 // to whom
    bool bare = false, armed = false, tied = false, dead = false, still = false;       // still: lies there and does not move
    bool judged = false;                         // I have made up my mind what sort it is
    // how badly off it seems to be
    float plight() const;
    bool fresh(double now) const { return who >= 0 && now - at < 2.5; }
};
