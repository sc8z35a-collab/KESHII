// Written by tools/world/poi.py: places worth a journey, and the net of ways that ties them together. x right, y up, z towards the viewer; metres.
#pragma once
#include <cstdint>

#include "core/math.h"

namespace poi {
struct Poi { uint8_t spot, site; vec3 p, look; };      // life::Spot; where one stands, and what there is to see
enum Way : uint8_t { WALK, CLIMB, SLIP };
struct Edge { uint16_t a, b; uint8_t way; };
constexpr int OUTSIDE = 350, INSIDE = 50, WORKS = 12, CELLAR = 4, COUNT = 416, NODES = 1996, EDGES = 4392, DRAINS = 30, TABLE_NODE = 1498, DOOR_NODE = 1493;
extern const Poi ALL[COUNT];
extern const vec3 NODE[NODES];
extern const Edge EDGE[EDGES];
extern const uint16_t DRAIN[DRAINS];
}  // namespace poi
