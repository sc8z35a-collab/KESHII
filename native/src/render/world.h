// The world one walks through: the flat, the town, the factory, the streets and fields round the town. Built by tools/world, written by tools/world/pack_world.py.
// Coordinates: metres, y up, origin on the table of the flat.
#pragma once
#include <set>
#include <string>
#include <vector>

#include "gfx/vk.h"
#include "render/gpu_types.h"
#include "render/living.h"

namespace world {
enum Sector { FLAT, TOWN, PLANT, OUTER, SECTORS };         // OUTER: what lies round the town (tools/world/outer.py), lit as the town is
inline bool open(int s) { return s == TOWN || s == OUTER; }
// the blocks of the town itself; everything farther out belongs to what lies round it
inline Sector under(vec3 p) { return p.x > -112.6f && p.x < 46.f && p.z > -62.f && p.z < 48.f ? TOWN : OUTER; }
enum Kind : uint32_t { WALL, FLOOR, CEILING, WOOD, SOFT, METAL, GLASS, RAIL };
struct Solid { vec3 c; mat3 r; vec3 h; uint32_t kind; };
struct Light { vec3 c; uint32_t kind; vec3 ux; float hx; vec3 uz; float hy; vec3 n; float rad; vec3 col; uint32_t group; };      // kind 0 rectangle 1 bulb 2 window
struct Probe { vec3 at, lo, hi; char name[24]; };
struct Chunk { vec3 lo; uint32_t first; vec3 hi; uint32_t count, cls, part, probe; float reach; };                              // cls 0 solid 1 with holes 2 glass 3 mark
static_assert(sizeof(Solid) == 64 && sizeof(Light) == 80 && sizeof(Probe) == 60 && sizeof(Chunk) == 48);
struct Place {
    std::vector<Solid> solids;
    std::vector<Light> lights;
    std::vector<Probe> probes;
    std::vector<Chunk> chunks;
    std::vector<std::string> parts;
    struct Sh { float c[3][27] = {}; };          // lamps, daylight, the rest: irradiance / pi
    std::vector<Sh> sh;
    float top[3] = {1, 1, 1};
    vec3 lo, hi;
};
// Without a graphics chip; read once.
const Place& place(Sector s);
int probeAt(Sector s, vec3 at);

// What lights a sector at this hour: colours that the three shares of its light map are multiplied by, w: brightness of what glows in them.
struct Lit { vec4 g[3]; };
}  // namespace world

struct SceneView;
struct WorldGpu;      // see world.cpp

class WorldDraw {
  public:
    void init(gfx::Device& d);
    void destroy();
    // One slice of loading; true when all is there.
    bool load();
    float progress() const { return total_ ? float(done_) / float(total_) : 0; }
    struct Frustum { vec4 p[5]; int n = 5; };
    struct Item { uint32_t chunk; float d; };
    struct List { std::vector<Item> v[world::SECTORS]; };
    static constexpr uint32_t ALL = 0xf;
    void cull(const mat4& vp, vec3 shift, vec3 eye, uint32_t classes, float far, bool all, List& out, const std::vector<vec4>* near = nullptr, float least = 0) const;
    // Today's light and where moving parts are; once per frame.
    void prepare(const SceneView& s);
    void draw(VkCommandBuffer c, VkDeviceAddress frame, const List& l, uint32_t cls, const mat4* sun = nullptr) const;
    // Those who move about: only the ones inside the picture (or within the reach of a lamp's map).
    void drawLiving(VkCommandBuffer c, VkDeviceAddress frame, const std::vector<living::Figure>& all, const mat4& vp, vec3 shift, vec3 eye, uint32_t cls, const mat4* sun = nullptr) const;
    const gfx::Image& cube(world::Sector s, int probe, bool sky) const { return s_[s].cube[size_t(probe) * 2 + (sky ? 1 : 0)]; }
    uint32_t sky(int i) const { return sky_[i].id; }                 // day dusk night cloudy, then nine sheets of clouds
    size_t drawn() const { return drawn_; }

  private:
    struct Gpu {
        gfx::Buffer v, i, m, c;
        gfx::Image lma, lmb;
        std::vector<gfx::Image> cube;
        VkDeviceAddress frame = 0, probes = 0, parts = 0;       // today's constants
    } s_[world::SECTORS];
    struct Living { gfx::Buffer v, i, m; VkDeviceAddress who = 0, bones = 0; } live_;
    gfx::Device* d_ = nullptr;
    std::vector<gfx::Image> tex_;
    gfx::Image sky_[13];
    size_t done_ = 0, total_ = 0;
    int nTex_ = 0;
    std::set<int> wanted_;                                                                     // the pictures that some surface names
    mutable size_t drawn_ = 0;
};
