// What one of them takes another one to be after (REQUIREMENTS 535). It is made of what has been seen of him, of what he has done as far as
// it knows, and of what it has done to him: never of what really goes on in his head, and so it can be wrong. minds.cpp
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/math.h"

struct Reads {
    enum Aim : uint8_t { Nothing, Harm, Rob, Help, Company, Beg, Flee, AIMS };
    int who = -2;                              // -1: the inspector
    double at = -1e9, went = -1e9;             // when it last asked itself; when it last went through all it knows of him
    std::array<float, AIMS> life{}, aim{};     // what he has been like so far; what he will do next, as it looks from here: together 1
    float sure = 0;                            // how much there is to go by
    Aim top() const { int k = 0; for (int i = 1; i < AIMS; i++) if (aim[size_t(i)] > aim[size_t(k)]) k = i; return Aim(k); }
};

// What the ways of its own have made of it so far (REQUIREMENTS 541-556, will::Mark). Which of them are strong in it is in will::Will::mark;
// whoever has none of them never gets here. marks.cpp
struct Ways {
    // ---- something it has decided against its own interest, or that weighs heavily: a sign before, the moment itself, and its reason afterwards
    struct Choice { uint8_t deed = 255, state = 0; bool paid = false; int32_t who = -1; float t = 0; } choice;      // state: 1 before it 2 done, not told yet
    float grave = 0, pay = 0;                  // until it makes such a thing of a decision again; until it goes without for its wish again
    int began = -1;                            // Will::done, when it last looked what it is doing
    uint8_t was = 255;
    // ---- two faces
    float hide = 0, leak = 0, hideWait = 0;    // for so long it wears a face it does not mean; for so long the true one still shows
    uint8_t face = 0;                          // Mien
    float hands = 0;                           // until they say something else than the face again
    // ---- its corner
    vec3 seat;
    uint8_t seatSite = 255, settled = 0;       // settled: how often it has been there
    float seatT = 0, seatSay = 0;
    // ---- let out on the wrong one
    int32_t ventOn = -1;
    float ventT = 0, ventWait = 0;
    // ---- the human put to the test
    float test = 0, testWait = 45, testTrust = 0;
    uint8_t tests = 0;
    // ---- what is said of it: 1 it knows, 2 it asks round, 3 it knows who
    struct Smear { uint8_t state = 0, what = 0, denied = 0; int32_t by = -1; float t = 0; } smear;
    struct Bears { int32_t of = -1, by = -1; float t = 0; } bears;      // what it has heard said of a friend, and by whom
    // ---- sitting side by side without a word
    int32_t with = -1;
    float silence = 0, silenceWait = 20;
    float excuse = 0, lull = 0;                // until it explains itself away again; so long it takes before it answers that
    // ---- what has grown between two of them, and what it will never be rid of
    struct Custom { int32_t with = -1; uint8_t word = 0, hand = 0; float grown = 0; double at = -1e9; };
    struct Regret { int32_t who = -1; uint8_t site = 0; bool told = false; vec3 at; uint32_t born = 0; float weight = 0; };
    std::vector<Custom> customs;
    std::vector<Regret> regrets;
    double shunned = -1e9;
    float think = 1;
    template <class A> void io(A& a) { a(customs)(regrets)(seat)(seatSite)(settled)(tests); }
};
