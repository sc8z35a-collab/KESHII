// Draws one frame of a scene description. Knows nothing about game rules.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "gfx/vk.h"
#include "render/gpu_types.h"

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
// Splat into a scene film patch (patch>=0) or a body tile (tile>=0).
struct Splat {
    int patch = -1, tile = -1;
    vec2 uv;        // centre, 0..1 within patch/tile
    vec2 size;      // half extent as a fraction of the patch width, both axes
    float rot = 0;
    int kind = 0;   // 0 drop 1 smear 2 spray 3 knuckles 4 hand 5 welling 6 grime 7 even veil, 8+ wipe (amount = fraction removed)
    vec4 amount;    // blood mm, water mm, dried, dirt
    float seed = 0;
};
// Airborne liquid or debris: a cone with rounded ends. kind 0 blood, 1 clear, 2 white crumb, 3 graphite crumb.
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
    int scene = 0;  // 0 factory, 1 pit, 2 home
    float time = 0, dt = 1.f / 60;
    vec3 gain{1, 1, 1};
    float exposure = 1, age = 0, fear = 0;
    float focus = 0.5f, aperture = 0, vignette = 0.55f, grain = 0.035f, bloom = 0.06f;
    vec4 haze;
    vec4 fade;
    vec3 focusPoint;
    std::vector<EraserDraw> erasers;
    std::vector<ArmDraw> arms;
    std::vector<BoxGpu> extraBoxes;
    vec4 lamp{0, 0, 0, 0};         // the inspector's own light: position, strength
    vec3 shove;                    // how far the glass house has been pushed about, with the stains on its floors
    float beside = 0;              // where the second house stands; 0: there is none
    int handBox = -1;              // which of them is the hand; it does not darken what it holds
    std::vector<PropDraw> props;
    std::vector<Splat> splats;
    std::vector<Strand> strands;
    std::vector<Strand> puffs;       // kind: Puff::Kind; pad: density, age
    std::vector<int> clearTiles;    // body tiles to blank before anything else
    struct TileFlow { int tile; vec3 down; float seed; };
    std::vector<TileFlow> tileFlow;  // body tiles with wet liquid: direction of gravity in the eraser's axes
    bool unstained = false;          // as it was before anything was spilt
    bool sceneFlow = false;          // scene patches hold wet liquid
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
struct ScenePlates {
    std::string name;
    bool around = false;             // one panorama and a close-up of the desk instead of plates
    vec3 panoAt;
    gfx::Image wide[4];                            // clean, its light shares, aged, its light shares
    vec4 desk;                       // width, depth, height
    gfx::Image pano, panoLg, deskT, deskLg;
    bool loaded = false;
    float dust = 0;
    int plates = 0;
    gfx::Image img[2][4];
    mat4 vp[2];
    vec3 eye;
    std::vector<RectLightGpu> rects;
    std::vector<int> rectGroup;
    std::vector<vec4> ptPos, ptCol;
    std::vector<int> ptGroup;
    struct Probe { std::string name; vec3 pos; float sh[3][27]; gfx::Image cube; };
    std::vector<Probe> probes;
    Mesh proxy;
    std::vector<FilmPatchGpu> film;  // rect in texels
    struct Flow { vec2 g; vec2 sink; };
    std::vector<Flow> flow;
    uint32_t filmW = 0, filmH = 0;
};

class Renderer {
  public:
    void init(gfx::Device& dev);
    void destroy();
    void loadScene(int scene);
    // Internal resolution of the 3D view.
    void resize(uint32_t w, uint32_t h);
    // Records everything; the final image goes to the swapchain or to `offscreen`.
    void draw(const SceneView& s, VkImageView target, VkImage targetImage, VkExtent2D ext, const float rot[4], VkFormat fmt);
    uint32_t width() const { return w_; }
    uint32_t height() const { return h_; }
    const ScenePlates& scene(int i) const { return scenes_[i]; }
    uint32_t texture(const std::string& name);  // bindless id, loads on first use
    int mesh(const char* name) const;
    const PropMesh& propMesh(int i) const { return props_[size_t(i)]; }
    // Persistent stains of a scene, 8 bits per channel; empty when the scene has none.
    Bytes saveFilm(int scene);
    void restoreFilm(int scene, const Bytes& b);
    void resetFilm(int scene, float age);
    // Pictures have been shown without trouble, or the player left: the present programs can be trusted.
    void settle();
    // Translates one more program for this graphics chip; true when none is left. The first start takes a few seconds.
    bool prepare(VkFormat out);
    void drawProgress(VkImageView target, VkImage image, VkExtent2D ext, const float rot[4], VkFormat fmt);

  private:
    struct Tile { vec4 rect; };
    void buildMeshes();
    void loadProps();
    void planPipelines(VkFormat out);
    void makeTargets();
    void drawFilm(VkCommandBuffer c, const SceneView& s, VkDeviceAddress frame);
    void makeSceneFilm(int idx);
    VkPipeline pipe(const char* vs, const char* fs, gfx::PipeDesc d);
    void makeNoise();
    void readSteps();
    void writeSteps(const std::string& trying);
    void bindIndex(VkCommandBuffer c, const Mesh& m) { vkCmdBindIndexBuffer(c, m.i.h, 0, VK_INDEX_TYPE_UINT32); }

    gfx::Device* d_ = nullptr;
    uint32_t w_ = 0, h_ = 0;
    gfx::Image colorMs_, depthMs_, color_, depth_, preN_, preD_, occ_, faceA_, faceB_, bloom_[6], dof_;
    gfx::Image bodyFilm_[2], film_[3][2];  // [0] is sampled, [1] is scratch for the flow step
    ScenePlates scenes_[3];
    Mesh body_[2], sleeve_[2], arm_[2], propBuf_;
    std::vector<PropMesh> props_;
    uint32_t miscTex_ = 0;
    std::map<std::string, gfx::Image> tex_;
    gfx::Image noise_;
    std::map<std::string, int> steps_;     // which stand-in of every program this driver accepts
    uint64_t stepsKey_ = 0;
    int shown_ = 0;
    VkFormat outFmt_ = VK_FORMAT_UNDEFINED;
    VkPipeline pPre_{}, pOcc_{}, pPlate_{}, pBody_{}, pSleeve_{}, pArm_{}, pFace_{}, pBloomD_{}, pBloomU_{}, pDof_{}, pPost_{}, pUi_{};
    VkPipeline pFilm_{}, pSplat_{}, pWipe_{}, pDrop_{}, pPuff_{}, pProp_{}, pGlass_{}, pHome_{}, pWound_{};
    std::vector<VkPipeline> all_;
    std::vector<std::function<void()>> todo_;
    size_t done_ = 0;
    double filmAcc_ = 0;
};
