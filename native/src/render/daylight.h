// What the hour, the weather and the switches make of the light in the three parts of the world.
#pragma once
#include "render/renderer.h"

struct Daylight {
    float hour = 12, day = 90;       // 0..24 in a year of 365 days that begins on the first of January
    float cloud = 0.2f;              // 0 not one .. 1 closed
    int sheet = 0;                   // which of the nine photographs of clouds drifts over
    float home = 0, plant = 1, town = -1;      // lamps in the flat and in the factory 0..1; in the streets by themselves (-1)
    float gust = 0;                  // seconds: how far the clouds have drifted
};
// Toward the sun; y negative: it is below the horizon. 35 degrees north, balcony to the south (+z).
vec3 sunAt(float hour, float day);
// Fills lit, sunDir, sunCol, sky and haze.
void daylight(const Daylight& d, SceneView& v);
// How much light comes from the sky at this hour, 1 at noon: for those who live by it.
float brightness(float hour, float day);
