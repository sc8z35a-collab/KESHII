// What one of them takes another one to be after (REQUIREMENTS 535). It is made of what has been seen of him, of what he has done as far as
// it knows, and of what it has done to him: never of what really goes on in his head, and so it can be wrong. minds.cpp
#pragma once
#include <array>
#include <cstdint>

struct Reads {
    enum Aim : uint8_t { Nothing, Harm, Rob, Help, Company, Beg, Flee, AIMS };
    int who = -2;                              // -1: the inspector
    double at = -1e9, went = -1e9;             // when it last asked itself; when it last went through all it knows of him
    std::array<float, AIMS> life{}, aim{};     // what he has been like so far; what he will do next, as it looks from here: together 1
    float sure = 0;                            // how much there is to go by
    Aim top() const { int k = 0; for (int i = 1; i < AIMS; i++) if (aim[size_t(i)] > aim[size_t(k)]) k = i; return Aim(k); }
};
