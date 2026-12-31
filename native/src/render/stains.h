// The liquids and the dirt on the world. The picture is cut into pages of 8 cm that exist only where something was spilt:
// on floors, walls, ceilings, panes, anything. A page belongs to a place, not to a view, so it is there from wherever one looks.
#pragma once
#include <unordered_map>
#include <vector>

#include "core/util.h"
#include "render/gpu_types.h"

struct Lay {
    vec3 p, n{0, 1, 0};            // a place on a surface of the world, and which way that surface faces
    vec3 along{1, 0, 0};           // the long side of the mark
    float r = 0.01f, asp = 1;      // half its length in metres, width by length
    int kind = 0;                  // 0 drop 1 smear 2 spray 3 knuckles 4 hand 5 welling 6 grime 7 even 8 wiping 9 slanting drop 10 line
    vec4 amount;                   // blood mm, water mm, dried, dirt; wiping: the share that comes off
    float seed = 0;
    int anchor = 0;                // 0 the world; 1, 2 the glass houses, which can be pushed about
    vec4 dom{-1e6f, -1e6f, 1e6f, 1e6f};       // how far the surface reaches along the two axes of its pages
};
struct SplatGpu { vec4 rect, ax, amt; vec2 at; int32_t kind; float seed; };       // ax: half axes of the mark inside the tile
static_assert(sizeof(SplatGpu) == 64);

class Stains {
  public:
    static constexpr int TX = 128, IN = 126, NX = 16, NY = 26, N = NX * NY;
    static constexpr float SIDE = 0.08f, DEEP = 0.02f;
    struct Page {
        bool on = false, born = false;
        int cx = 0, cy = 0, cz = 0, side = 0, anchor = 0, zone = 0;
        vec3 n;
        float depth = 0;
        vec4 dom;
        double laid = 0;           // when something last came to it
        float owed = 0;            // seconds its liquids have not been moved yet
        int nb[4] = {-1, -1, -1, -1};         // -u +u -v +v
    };
    Page page[N];
    std::vector<SplatGpu> add, wipe;          // for the pages, until taken
    void lay(const Lay& l);
    void tick(float dt) { now_ += dt; }
    // Pages whose liquids move in this step, and for how long.
    std::vector<std::pair<int, float>> flowing(float dt);
    // Places to pages, as stainAt() in common.glsl looks them up. Returns the size of the table.
    static constexpr uint32_t ROWS = 2048;
    uint32_t table(vec4* rows) const;
    void clear(int zone);                     // 0 home and town, 1 the hall, 2 the pit
    int count(int zone = -1) const;
    bool any() const { return count() > 0; }
    static int zoneOf(vec3 w);
    static int sideOf(vec3 n);
    static void axes(int side, vec3& U, vec3& V, vec3& D);
    // Without the pictures: everything needed to find the pages again.
    struct Kept { int32_t cx, cy, cz, side, anchor; vec3 n; float depth; vec4 dom; };
    Kept keep(int i) const { const Page& p = page[i]; return {p.cx, p.cy, p.cz, p.side, p.anchor, p.n, p.depth, p.dom}; }
    int restore(const Kept& k);

  private:
    static uint64_t key(int cx, int cy, int cz, int side, int anchor) {
        const uint32_t lo = (uint32_t(cx) & 0xffffu) | (uint32_t(cy) << 16), hi = (uint32_t(cz) & 0xffffffu) | (uint32_t(side | (anchor << 3)) << 24);
        return uint64_t(hi) << 32 | lo;
    }
    int find(uint64_t k) const { auto i = at_.find(k); return i == at_.end() ? -1 : i->second; }
    int make(int cx, int cy, int cz, int side, int anchor, vec3 n, float depth, vec4 dom, vec3 w);
    void link(int i);
    void drop(int i);
    std::unordered_map<uint64_t, int> at_;
    double now_ = 0;
};
