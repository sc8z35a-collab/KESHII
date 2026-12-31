// Bodies that move about in the world: people, the inspector's own, cars. Built by tools/living, in the coordinates of the world.
#pragma once
#include <string>
#include <vector>

#include "gfx/vk.h"
#include "render/gpu_types.h"

namespace living {
struct Bone { int up; vec3 head, tail; };
struct Model { std::string name; std::vector<Bone> bones; vec3 lo, hi; };
struct Piece { uint32_t first, count, cls, model; };                 // cls 0 solid 1 with holes 2 glass
const std::vector<Model>& models();                                   // without a graphics chip; read once
int model(const char* name);                                          // -1: there is none

// The file as it was read; the graphics chip takes its points, triangles and materials from here and then lets go of them.
struct Head { char tag[4]; uint32_t version, nV, nI, nC, nM, nB, pad; };
struct Read { std::vector<Model> m; std::vector<Piece> p; Bytes raw; Head h{}; size_t at[3] = {}; bool there = false; };
Read& read();

// One of them as it stands now: where each bone has carried what hangs on it.
struct Figure {
    int model = 0, sector = 1, probe = 0;
    vec3 at; float r = 1;                                              // a ball round it
    std::vector<mat4> bones;                                           // from the coordinates of the model to those of the world
    vec3 paint{1, 1, 1};
    bool shade = true;                                                 // whether it throws a shadow of its own
};
}  // namespace living
