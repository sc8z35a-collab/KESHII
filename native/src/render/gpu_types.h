// CPU mirrors of the scalar-layout structs in shaders/*.glsl. Sizes are asserted; keep both sides in step.
#pragma once
#include <cstddef>
#include <cstdint>

#include "core/math.h"

struct uvec4 { uint32_t x = 0, y = 0, z = 0, w = 0; };

struct RectLightGpu { vec3 p; float key; vec3 ux; float hx; vec3 uy; float hy; vec3 n; float pad; vec3 rad; float pad2; };
struct BoxGpu { vec3 c; float pad = 0; vec3 ax{1, 0, 0}; float hx = 0; vec3 ay{0, 1, 0}; float hy = 0; vec3 az{0, 0, 1}; float hz = 0; };

struct FrameGpu {
    mat4 vp, ivp, view;
    vec3 cam; float time;
    vec4 res;
    vec3 camR; float tanX;
    vec3 camU; float aspect;
    vec3 camF; float dt;
    float exposure; int32_t nRect, nPoint; uint32_t nStain;
    RectLightGpu rect[6];
    vec4 ptPos[4];
    vec4 ptCol[4];
    vec4 sh[9];
    vec4 envL, envS;
    uint32_t cubeL, cubeS, occTex, filmTex;
    uint32_t faceA, faceB, bodyFilm, detailTex;
    uint32_t sleeveTex, wearTex, miscTex, pad0;
    float age, fear, keySoft, seed;
    vec4 focus;
    vec4 ring;
    vec3 sunDir; float sunOn;
    vec3 sunCol; float skyMix;
    vec3 keyCol; float indoors;
    vec3 origin; float pad1;
    vec3 roomAt; float pad2;
    vec3 roomLo; float pad3;
    vec3 roomHi; float pad4;
    vec3 shove; float beside;
    mat4 sunVP[3];
    vec3 sunTex; float pad5;
    uvec4 skyTex;
    vec4 skyA, skyB, cloud, cloud2;
    struct { vec4 gloss, base, tex; } mat[17];      // what the materials of the props are like
    vec4 stain[2048];                               // Stains::table
    float anatCell[336][16];                        // sim/anatomy.h, one number each
    struct { vec4 a, b; float tissue, shape, pad0, pad1; } anatPart[240];
};
static_assert(sizeof(RectLightGpu) == 80 && sizeof(BoxGpu) == 64);
static_assert(offsetof(FrameGpu, rect) == 192 + 16 * 6 && offsetof(FrameGpu, envL) == 288 + 480 + 128 + 144 && offsetof(FrameGpu, sunDir) == 1040 + 32 + 48 + 48 && offsetof(FrameGpu, mat) == 1168 + 128 + 192 + 96 && sizeof(FrameGpu) == offsetof(FrameGpu, mat) + 816 + 21504 + 11520 + 32768);

struct EraserGpu {
    vec3 r0; float tx; vec3 r1; float ty; vec3 r2; float tz;
    vec4 def0;
    vec4 cut[4];
    vec4 cutI[4];
    vec4 bite[6];
    vec4 biteI[6];
    vec4 pose0, pose1;
    vec4 press[2];
    vec4 pressN[2];
    vec4 skinA, skinB, tint, faceRect, filmRect;
    float seed; float faceTexel; uint32_t flags; uint32_t nBox;
    vec4 sleeve, sleeveB;
    vec4 rim;                   // mm lost from the upper edge, holes in use, a strip: how soaked, unused
    vec4 hole[6];               // through the sleeve: centre mm, radius
    uint32_t boxIdx[4];
    vec3 heart; float beat;
    vec4 dent[6], dentN[6];     // where it is pushed in: middle, radius; direction, depth mm
    vec4 gash[6], gashT[6], gashN[6], gashI[6];      // slits: middle, half length; along, depth; outward, half width; rawness, healed, grey, freshness
};
static_assert(sizeof(EraserGpu) == 48 + 16 + 128 + 192 + 32 + 64 + 80 + 16 + 32 + 16 + 96 + 16 + 16 + 576);

struct FaceGpu {
    vec2 gaze[2];
    vec4 lid[2];
    vec4 brow[2];
    vec4 eye[2];
    vec4 mouth0, mouth1, mouth2;
    vec4 skin0, skin1;
    vec4 iris;
    vec4 geo, geo2;
    vec3 view; float time;
    vec3 tint; float seed;
    vec4 mark;
    vec4 gore;                  // blood in the mouth, in either eye, from the nose
};
static_assert(sizeof(FaceGpu) == 16 + 96 + 48 + 32 + 48 + 48 + 16);

struct ArmGpu {
    vec3 s; float r = 1;
    vec3 e; float cut = 1;
    vec3 w; float from = 0;
    vec3 hx; float side = 1;
    vec3 hy; float len = 1;
    vec3 hz; float fresh = 1;
    float curl[5] = {}; float spread = 0; float grip = 0; float healed = 0;
    vec4 tint{1, 1, 1, 0};
    vec4 mark;
    float seed = 0; uint32_t boxIdx = 0; uint32_t nBox = 0; float rot = 0;
};
static_assert(sizeof(ArmGpu) == 96 + 32 + 32 + 16);

struct PropGpu {
    vec4 r0, r1, r2, tint, par, ext;
    uint32_t boxIdx[4] = {};
    uint32_t nBox = 0, kind = 0;
    float seed = 0;
    uint32_t pad = 0;
};
static_assert(sizeof(PropGpu) == 128);

struct UiQuad {
    vec4 rect, uv, col, par;
    uint32_t tex = 0, mode = 0;
    float rot = 0, pad = 0;
};
static_assert(sizeof(UiQuad) == 80);
