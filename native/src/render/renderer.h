// Draws one frame of a scene description. Knows nothing about game rules.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "gfx/vk.h"
#include "render/gpu_types.h"
#include "render/stains.h"
#include "render/world.h"

struct Camera {
    vec3 pos;
    vec3 right{1, 0, 0}, up{0, 1, 0}, fwd{0, 0, -1};
    float tanX = 0.5f;  // half width of the view at distance 1
    void look(float yaw, float pitch, float roll) {
        // yaw to the right, pitch upward
        float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
        fwd = {sy * cp, sp, -cy * cp};
        right = normalize(vec3{cy, 0, sy});
        up = cross(right, fwd);
        if (roll != 0) {
            float c = std::cos(roll), s = std::sin(roll);
            vec3 r = right * c + up * s;
            up = up * c - right * s;
            right = r;
        }
    }
};

struct EraserDraw {
    bool inHand = false;
    EraserGpu g{};
    FaceGpu face{};
    bool showFace = false, showBody = true, showSleeve = true;
    int filmTile = -1;
    BoxGpu box;      // for shadows on others; excluded from its own list
    int boxId = -1;  // filled by the renderer
};
struct ArmDraw {
    ArmGpu g{};
    int owner = -1;  // eraser index whose neighbourhood of occluders it shares
};
// Onto the skin of an eraser.
struct Splat {
    int tile = -1;
    vec2 uv;        // centre, 0..1 within the tile
    vec2 size;      // half extent as a fraction of the width of the tile, both axes
    float rot = 0;
    int kind = 0;   // as Lay::kind
    vec4 amount;    // blood mm, water mm, dried, dirt
    float seed = 0;
};
// Airborne liquid or debris: a cone with rounded ends. kind 0 blood, 1 clear, 2 white crumb, 3 graphite crumb.
// pad, for what sits on a surface: the way the surface faces (Fluids::beads packs it) and how deep below it the middle of a lies.
struct Strand { vec3 a; float ra; vec3 b; float rb; float kind = 0, seed = 0, pad[2] = {}; };
static_assert(sizeof(Strand) == 48);

// mesh: Renderer::mesh(name). kind 0 rigid, 1 cloth, 2 bulging card, 3 wing, 4 tape; clear 0 solid, else drawn after everything as glass.
struct PropDraw {
    int mesh = -1;
    mat4 m;
    vec4 tint{1, 1, 1, 1};
    vec4 par;                        // blood, dirt, variant, glass type (0 acrylic 1 wing 2 jar)
    vec4 ext;
    int kind = 0;
    bool clear = false;
    float seed = 0;
    int skipBox = -1;                // extraBoxes index that belongs to this prop itself
};

struct SceneView {
    Camera cam;
    vec3 origin;                     // where in the world the stage stands, whose coordinates everything here has
    float time = 0, dt = 1.f / 60;
    float exposure = 1, age = 0, fear = 0;
    float adapt = 1;                 // how far the eye follows the light of the place: 1 as eyes do, 0 not at all
    float vignette = 0.35f, grain = 0.025f, bloom = 0.05f;
    vec4 fade;
    vec3 focusPoint;
    // ---- what shines at this hour (render/daylight.cpp)
    world::Lit lit[world::SECTORS];
    vec3 sunDir{0, 1, 0}, sunCol;    // black: it does not shine
    struct Sky { int a = 0, b = 0, sheet = 0; float mix = 0, cover = 0; vec3 ga{1, 1, 1}, gb{1, 1, 1}, clouds{1, 1, 1}; vec2 drift; } sky;
    struct Pose { std::string name; mat4 m; };
    std::vector<Pose> parts;         // doors and the like: how they stand in the world
    // ---- who and what is there
    std::vector<living::Figure> figures;
    std::vector<EraserDraw> erasers;
    std::vector<ArmDraw> arms;
    std::vector<BoxGpu> extraBoxes;
    vec4 lamp{0, 0, 0, 0};           // the inspector's own light: position, strength
    struct Glow { vec3 p, col; float r = 0.02f; };
    vec4 ring{0, 0, 0, 9};           // where a drop has just fallen, and how long ago
    std::vector<Glow> glows;         // small lights that are part of the scene: heater, candle, screen
    vec3 shove;                      // how far the glass house has been pushed about, with the stains on its floors
    float beside = 0;                // where the second house stands; 0: there is none
    vec3 podDown{0, -1, 0};          // which way is down for what sticks to the little room (Lay::anchor 3)
    int handBox = -1;                // which of them is the hand; it does not darken what it holds
    std::vector<PropDraw> props;
    std::vector<Splat> splats;
    std::vector<Lay> lays;           // onto the world, in its coordinates
    std::vector<Strand> strands;
    std::vector<Strand> puffs;       // kind: Puff::Kind; pad: density, age
    std::vector<int> clearTiles;     // body tiles to blank before anything else
    struct TileFlow { int tile; vec3 down; float seed; };
    std::vector<TileFlow> tileFlow;  // body tiles with wet liquid: direction of gravity in the eraser's axes
    bool unstained = false;          // as it was before anything was spilt
    float filmDt = 0;                // seconds of drying and flow to apply this frame
    float dryRate = 1;
    bool filmOnly = false;           // advance the liquids without drawing anything
    std::vector<UiQuad> ui;
};
constexpr int BODY_TILES = 100;

struct Mesh {
    gfx::Buffer v, i;
    uint32_t count = 0;
};
struct PropMesh { std::string name; uint32_t firstV, nV, firstI, nI; vec3 lo, hi; };
enum : uint32_t { W_WORLD = 1, W_BODY = 2, W_FACE = 4, W_THINGS = 8, W_SUN = 16, W_SHADE = 32, W_GLOW = 64, W_WET = 128 };
class Renderer {
  public:
    void init(gfx::Device& dev);
    void destroy();
    // Internal resolution of the 3D view.
    void resize(uint32_t w, uint32_t h);
    // Records everything; the final image goes to the swapchain or to `offscreen`.
    void draw(const SceneView& s, VkImageView target, VkImage targetImage, VkExtent2D ext, const float rot[4], VkFormat fmt);
    uint32_t width() const { return w_; }
    uint32_t height() const { return h_; }
    uint32_t texture(const std::string& name);  // bindless id, loads on first use
    int mesh(const char* name, bool perhaps = false) const;
    const PropMesh& propMesh(int i) const { return props_[size_t(i)]; }
    // Persistent stains of a part of the world (Stains::zoneOf), 8 bits per channel; empty when there are none.
    Bytes saveFilm(int zone);
    Bytes saveSkins();                                     // what is on everybody's skin
    void restoreSkins(const Bytes& b);
    void restoreFilm(int zone, const Bytes& b);
    void resetFilm(int zone) { stains_.clear(zone); }
    const Stains& stains() const { return stains_; }
    // How much liquid lies on a page or on a body tile, mm^3 of blood and of water. Slow: for tests.
    vec2 measure(int page, int tile);
    float exposureNow() const { return exp_; }
    // Pictures have been shown without trouble, or the player left: the present programs can be trusted.
    void settle();
    static inline int least = 0;               // for looking at the simpler versions: none better than this one
    std::vector<int> lowered() const;
    // What is left out of a picture, to learn what it costs (Game::gauge): see W_ below.
    uint32_t without = 0;
    // Translates one more program for this graphics chip; true when none is left. The first start takes a few seconds.
    bool prepare(VkFormat out);
    void drawProgress(VkImageView target, VkImage image, VkExtent2D ext, const float rot[4], VkFormat fmt);

  private:
    void buildMeshes();
    void loadProps();
    void planPipelines(VkFormat out);
    void makeTargets();
    void drawFilm(VkCommandBuffer c, const SceneView& s, VkDeviceAddress frame);
    void drawSun(VkCommandBuffer c, const SceneView& s, FrameGpu* F, VkDeviceAddress frame);
    void light(const SceneView& s, FrameGpu* F);
    void tables(FrameGpu& f) const;
    VkPipeline pipe(const char* vs, const char* fs, gfx::PipeDesc d);
    void makeNoise();
    void readSteps();
    void writeSteps(const std::string& trying);
    void bindIndex(VkCommandBuffer c, const Mesh& m) { vkCmdBindIndexBuffer(c, m.i.h, 0, VK_INDEX_TYPE_UINT32); }

    gfx::Device* d_ = nullptr;
    uint32_t w_ = 0, h_ = 0;
    gfx::Image colorMs_, depthMs_, color_, depth_, preN_, preD_, occ_, near_[2], faceA_, faceB_, bloom_[6];
    gfx::Image bodyFilm_[2], film_[2];     // [0] is sampled, [1] is scratch for the flow step
    Stains stains_;
    WorldDraw world_;
    WorldDraw::List seen_, sunSeen_, low_;
    struct Cascade { gfx::Image map, live; mat4 m; vec3 at, dir; bool good = false; } sun_[3];
    std::vector<mat4> stood_;              // how the doors stood when the shadows were drawn
    float exp_ = 0, sunAt_ = 0;            // the eye's setting; how much sun falls on what is looked at
    vec4 sh_[9];
    int room_ = -1;
    Mesh body_[2], sleeve_[2], arm_[2], propBuf_;
    std::vector<PropMesh> props_;
    uint32_t miscTex_ = 0;
    std::map<std::string, gfx::Image> tex_;
    gfx::Image noise_;
    std::map<std::string, int> steps_;     // which stand-in of every program this driver accepts
    uint64_t stepsKey_ = 0;
    int shown_ = 0;
    VkFormat outFmt_ = VK_FORMAT_UNDEFINED;
    VkPipeline pPre_{}, pOcc_{}, pWorld_{}, pCut_{}, pMark_{}, pPane_{}, pSky_{}, pSun_{}, pSunCut_{}, pBody_{}, pSleeve_{}, pArm_{}, pFace_{}, pBloomD_{}, pNear_{}, pBloomU_{}, pPost_{}, pUi_{};
    VkPipeline pFilm_{}, pSplat_{}, pWipe_{}, pDrop_{}, pPuff_{}, pProp_{}, pGlass_{}, pWound_{};
    std::vector<VkPipeline> all_;
    std::vector<std::function<void()>> todo_;
    size_t done_ = 0;
    double filmAcc_ = 0;
};
