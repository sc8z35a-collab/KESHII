#include "render/renderer.h"

#include <cstring>
#include <functional>
#include <sstream>

#include "render/shaders.h"
#include "sim/anatomy.h"

using namespace gfx;

static const VkFormat HDR = VK_FORMAT_B10G11R11_UFLOAT_PACK32, DEP = VK_FORMAT_D32_SFLOAT;
static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT;
static const VkFormat FILM = VK_FORMAT_R16G16B16A16_SFLOAT;
static const VkImageUsageFlags FILM_USE =
    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
constexpr uint32_t FACE_ATLAS = 2048;
constexpr uint32_t SUN_MAP = 2048;
constexpr uint32_t TILE_W = 192, TILE_H = 176, TILES_X = 10, TILES_Y = 10;

// A graphics driver may refuse a program or even crash while translating it. Every program therefore has simpler versions, and
// the one that works is remembered from the first start on. A line that begins with "?" was being tried when the game ended.
static constexpr int LAST_STEP = 5;            // 0 full, 1 lite, 2 lite without the driver's optimiser, 3 plain, 4 bare, 5 left out

void Renderer::readSteps() {
    uint64_t k = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { k = (k ^ v) * 1099511628211ull; };
    mix(d_->props.driverVersion), mix(d_->props.deviceID), mix(d_->props.vendorID);
    for (const char* n : {"body.vert", "body.frag", "wound.frag", "sleeve.vert", "sleeve.frag", "drop.vert", "prop.vert", "arm.vert", "arm.frag", "face.frag", "film.frag", "world.vert", "world.frag", "sky.frag", "prop.frag", "post.frag"}) {
        auto c = shaderCode(n);
        for (size_t i = 0; i < c.second / 4; i++) mix(c.first[i]);
    }
    stepsKey_ = k;
    Bytes b;
    if (!readFile(g_dataDir + "/programs.txt", b)) return;
    std::istringstream in(std::string(b.begin(), b.end()));
    std::string line;
    if (!std::getline(in, line) || line != std::to_string(k)) return;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        std::string n;
        int v = 0;
        l >> n;
        const bool died = n == "?";
        if (died) l >> n;
        if (l >> v) steps_[n] = std::clamp(v + (died ? 1 : 0), 0, LAST_STEP);
        if (died) logf("the last start ended at %s %d", n.c_str(), v);
    }
}
void Renderer::writeSteps(const std::string& trying) {
    std::string o = std::to_string(stepsKey_) + "\n";
    for (auto& [n, v] : steps_) o += (n == trying ? "? " : "") + n + " " + std::to_string(v) + "\n";
    writeFileAtomic(g_dataDir + "/programs.txt", o.data(), o.size());
}
// Which programs run in a simpler version, as number * 10 + step: shown on the pause screen, so that a picture of it tells what the driver did.
std::vector<int> Renderer::lowered() const {
    std::vector<int> v;
    for (auto& [n, s] : steps_) if (s > 0 && n != "pictures") v.push_back(atoi(n.c_str()) * 10 + s);
    std::sort(v.begin(), v.end());
    return v;
}
void Renderer::settle() {
    if (todo_.empty() || done_ < todo_.size() || shown_ < 0) return;
    shown_ = -1;
    writeSteps("");
}

VkPipeline Renderer::pipe(const char* vs, const char* fs, PipeDesc p) {
    const std::string name = std::to_string(all_.size()) + ":" + (fs ? fs : vs);
    const bool known = steps_.count(name) > 0;
    int& step = steps_[name];
    VkPipeline r = VK_NULL_HANDLE;
    for (step = std::max({step, least, std::min(steps_["pictures"], 1)}); step < LAST_STEP; step++) {
        if (!known || step) writeSteps(name);
        auto code = [&](const char* n) { return shaderCode(((step == 4 ? "bare/" : step == 3 ? "plain/" : step ? "lite/" : "") + std::string(n)).c_str()); };
        auto v = code(vs);
        p.vs = v.first, p.vsBytes = v.second;
        // the simple steps ask for nothing special of the pipeline itself either: no coverage from alpha, no missing fragment program
        if (step >= 3) p.alphaToCoverage = false;
        if (const char* fn = fs ? fs : step >= 3 ? "wshadow.frag" : nullptr) {
            auto f = code(fn);
            p.fs = f.first, p.fsBytes = f.second;
        }
        p.flags = step == 2 ? VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT : 0;
        double t0 = nowSeconds();
        r = d_->graphics(p);
        if (nowSeconds() - t0 > 0.4) logf("%s: %.2f s", name.c_str(), nowSeconds() - t0);
        if (r) break;
        logf("%s: step %d refused", name.c_str(), step);
    }
    if (!r) {
        // draws nothing, so that everything else goes on
        auto v = shaderCode("none.vert");
        PipeDesc q = p;
        q.vs = v.first, q.vsBytes = v.second, q.fs = nullptr, q.fsBytes = 0, q.flags = 0, q.colorWrite = false, q.alphaToCoverage = false;
        r = d_->graphics(q);
        if (!r) fatal("no version of %s works", name.c_str());
    }
    all_.push_back(r);
    return r;
}

// What never changes: the materials of the props. A program that carries such tables itself, or follows an
// address it finds in memory, is refused by the driver of the Adreno 825; so they travel with the frame.
void Renderer::tables(FrameGpu& f) const {
    //                                card edge steel stl2 red plas clth papr rust grn sheet crumb fly dark tape glow noodle
    static constexpr int TEX[17] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1, -1, 5, -1, -1, -1};
    static constexpr float SCALE[17] = {3.6f, 7.0f, 6.0f, 8.0f, 9.0f, 14.0f, 13.0f, 9.0f, 6.0f, 5.0f, 1.0f, 1.0f, 1.0f, 14.0f, 1.0f, 1.0f, 1.0f};
    static const vec4 GLOSS[17] = {          // roughness scale, offset, metal, normal strength
        {0.9f, 0.15f, 0, 0.8f}, {0.9f, 0.2f, 0, 1.0f}, {0.75f, 0.05f, 1, 0.5f}, {0.9f, 0.10f, 1, 0.6f}, {0.8f, 0.12f, 0, 0.7f}, {0.7f, 0.08f, 0, 0.5f},
        {0.6f, 0.5f, 0, 1.4f}, {0.9f, 0.1f, 0, 0.5f}, {1, 0, 0.4f, 1.0f}, {0.9f, 0.05f, 0.1f, 0.8f}, {1, 0, 0, 0}, {0, 0.85f, 0, 0}, {0, 0.26f, 0, 0},
        {0.6f, 0.25f, 0, 0.5f}, {0, 0.20f, 0, 0}, {0, 0.5f, 0, 0}, {0, 0.30f, 0, 0}};
    static const vec3 BASE[17] = {{0.80f, 0.79f, 0.80f}, {0.72f, 0.70f, 0.68f}, {1.05f, 1.05f, 1.05f}, {1, 1, 1}, {1.35f, 0.12f, 0.085f}, {1, 1, 1}, {1.5f, 1.35f, 1.2f}, {0.95f, 0.95f, 0.95f},
        {1, 1, 1}, {1.5f, 1.9f, 1.6f}, {1, 1, 1}, {0.80f, 0.78f, 0.735f}, {1, 1, 1}, {0.028f, 0.028f, 0.028f}, {0.40f, 0.27f, 0.13f}, {1, 1, 1}, {0.86f, 0.70f, 0.40f}};
    for (int m = 0; m < 17; m++) f.mat[m] = {GLOSS[m], {BASE[m], SCALE[m]}, {TEX[m] < 0 ? -1.f : float(miscTex_ + uint32_t(TEX[m]) * 2), 0, 0, 0}};
}

static uint16_t half(float f) {
    if (!(f > 6e-5f)) return 0;
    int e;
    float m = std::frexp(std::min(f, 60000.f), &e);
    return uint16_t(((e + 14) << 10) | int((m * 2 - 1) * 1023.5f));
}
// The table behind vnoise() in common.glsl. It has to be the first texture of all.
void Renderer::makeNoise() {
    constexpr uint32_t N = 256;
    auto at = [](uint32_t x, uint32_t y) {
        uint32_t h = (x % N) * 374761393u + (y % N) * 668265263u + 144665u;
        h = (h ^ (h >> 13)) * 1274126177u;
        h = (h ^ (h >> 16)) * 2246822519u;
        return half(float((h ^ (h >> 15)) >> 8) / 16777216.f);
    };
    std::vector<uint16_t> t(N * N * 2);
    for (uint32_t y = 0; y < N; y++)
        for (uint32_t x = 0; x < N; x++) t[(y * N + x) * 2] = at(x, y), t[(y * N + x) * 2 + 1] = at(x + 37, y + 239);
    noise_ = d_->image({N, N, VK_FORMAT_R16G16_SFLOAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT});
    if (noise_.id != 0) fatal("the noise table is not the first texture");
    VkBufferImageCopy r{};
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    r.imageExtent = {N, N, 1};
    d_->uploadImage(noise_, t.data(), t.size() * 2, {r});
}

void Renderer::loadProps() {
    // surface sets sit in consecutive slots: the shader finds them by material number
    const char* sets[11] = {"card", "edge", "steel", "steel2", "paint", "plastic", "cloth", "paper", "rust", "green", "sheet"};
    for (int i = 0; i < 11; i++) {
        uint32_t a = texture(std::string("prop_") + sets[i]);
        if (!i) miscTex_ = a;
        uint32_t b = i < 10 ? texture(std::string("prop_") + sets[i] + "_n") : a + 1;
        if (a != miscTex_ + uint32_t(i) * 2 || b != a + 1) fatal("prop textures are not consecutive");
    }
    Bytes f = readAsset("props.kmsh");
    uint32_t h[4];
    memcpy(h, f.data(), 16);
    const uint8_t* q = f.data() + 16;
    for (uint32_t i = 0; i < h[1]; i++, q += 64) {
        PropMesh m;
        char nm[25] = {};
        memcpy(nm, q, 24);
        m.name = nm;
        memcpy(&m.firstV, q + 24, 16);
        memcpy(static_cast<void*>(&m.lo), q + 40, 24);
        props_.push_back(m);
    }
    propBuf_.v = d_->buffer(size_t(h[2]) * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    propBuf_.i = d_->buffer(size_t(h[3]) * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, false);
    d_->uploadBuffer(propBuf_.v, q, size_t(h[2]) * 32);
    d_->uploadBuffer(propBuf_.i, q + size_t(h[2]) * 32, size_t(h[3]) * 4);
}
int Renderer::mesh(const char* name, bool perhaps) const {
    for (size_t i = 0; i < props_.size(); i++)
        if (props_[i].name == name) return int(i);
    if (!perhaps) logf("no mesh %s", name);
    return -1;
}

void Renderer::init(Device& dev) {
    d_ = &dev;
    makeNoise();
    loadProps();
    buildMeshes();
    ImageDesc a{FACE_ATLAS, FACE_ATLAS, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT};
    faceA_ = dev.image(a);
    a.fmt = VK_FORMAT_R16G16B16A16_SFLOAT;
    faceB_ = dev.image(a);
    ImageDesc f{TILE_W * TILES_X, TILE_H * TILES_Y, FILM, FILM_USE};
    for (auto& i : bodyFilm_) i = dev.image(f);
    f.w = Stains::NX * Stains::TX, f.h = Stains::NY * Stains::TX;
    for (auto& i : film_) i = dev.image(f);
    for (int i = 0; i < 3; i++) {
        const VkImageUsageFlags u = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        sun_[i].map = dev.image({SUN_MAP, SUN_MAP, DEP, u | VK_IMAGE_USAGE_TRANSFER_SRC_BIT});
        if (i < 2) sun_[i].live = dev.image({SUN_MAP, SUN_MAP, DEP, u | VK_IMAGE_USAGE_TRANSFER_DST_BIT});
    }
    world_.init(dev);
    dev.immediate([&](VkCommandBuffer c) {
        for (auto& q : sun_) {
            toDepth(c, q.map);
            { auto p = beginPass(c, SUN_MAP, SUN_MAP, {}, {&q.map, VK_ATTACHMENT_LOAD_OP_CLEAR}); }
            toRead(c, q.map);
        }
        for (Image* i : {&bodyFilm_[0], &bodyFilm_[1], &film_[0], &film_[1]}) {
            toColor(c, *i);
            { auto p = beginPass(c, i->w, i->hgt, {{i, VK_ATTACHMENT_LOAD_OP_CLEAR}}); }
            toRead(c, *i);
        }
        for (Image* i : {&faceA_, &faceB_}) {
            toColor(c, *i);
            { auto p = beginPass(c, i->w, i->hgt, {{i, VK_ATTACHMENT_LOAD_OP_CLEAR}}); }
            toRead(c, *i);
        }
    });
}

uint32_t Renderer::texture(const std::string& name) {
    auto it = tex_.find(name);
    if (it == tex_.end()) it = tex_.emplace(name, loadKtex(*d_, readAsset((name + ".ktex").c_str()))).first;
    return it->second.id;
}

static float unhalf(uint16_t h) {
    int e = (h >> 10) & 31, m = h & 1023;
    float f = e == 0 ? std::ldexp(float(m), -24) : std::ldexp(float(m + 1024), e - 25);
    return h & 0x8000 ? -f : f;
}
static const float FILM_SCALE[4] = {1.f, 1.f, 1.5f, 2.f};

// Texels of some pages, one after another.
static Bytes readPages(Device& d, Image& img, const std::vector<int>& which) {
    const VkDeviceSize one = VkDeviceSize(Stains::TX) * Stains::TX * 8, size = one * which.size();
    Buffer b = d.buffer(size, 0, true);
    d.immediate([&](VkCommandBuffer c) {
        barrier(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        std::vector<VkBufferImageCopy> r;
        for (size_t i = 0; i < which.size(); i++) {
            VkBufferImageCopy q{};
            q.bufferOffset = one * i, q.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            q.imageOffset = {which[i] % Stains::NX * Stains::TX, which[i] / Stains::NX * Stains::TX, 0}, q.imageExtent = {uint32_t(Stains::TX), uint32_t(Stains::TX), 1};
            r.push_back(q);
        }
        vkCmdCopyImageToBuffer(c, img.h, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b.h, uint32_t(r.size()), r.data());
        barrier(c, img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, nullptr, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT};
        VkDependencyInfo di{};
        di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        di.memoryBarrierCount = 1, di.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(c, &di);
    });
    Bytes o(size);
    memcpy(o.data(), b.map, size);
    d.destroyBuffer(b);
    return o;
}
// Page after page: where it is, then its texels, 8 bits each, equal ones in a row written once.
Bytes Renderer::saveFilm(int zone) {
    std::vector<int> w;
    for (int i = 0; i < Stains::N; i++) if (stains_.page[i].on && !stains_.page[i].born && stains_.page[i].zone == zone) w.push_back(i);
    Bytes o;
    if (w.empty()) return o;
    d_->waitIdle();
    const Bytes raw = readPages(*d_, film_[0], w);
    constexpr size_t N = size_t(Stains::TX) * Stains::TX;
    for (size_t k = 0; k < w.size(); k++) {
        const auto* h = reinterpret_cast<const uint16_t*>(raw.data() + k * N * 8);
        std::vector<uint32_t> t(N);
        bool any = false;
        for (size_t i = 0; i < N; i++) {
            uint32_t v = 0;
            for (int q = 0; q < 4; q++) v |= uint32_t(sat(std::sqrt(std::max(unhalf(h[i * 4 + size_t(q)]), 0.f) / FILM_SCALE[q])) * 255.f + 0.5f) << (8 * q);
            t[i] = v, any |= v != 0;
        }
        if (!any) continue;
        const Stains::Kept kept = stains_.keep(w[k]);
        const auto* b = reinterpret_cast<const uint8_t*>(&kept);
        o.insert(o.end(), b, b + sizeof kept);
        for (size_t i = 0; i < N;) {
            size_t e = i + 1;
            while (e < N && e - i < 65535 && t[e] == t[i]) e++;
            const uint16_t n = uint16_t(e - i);
            const uint8_t* a = reinterpret_cast<const uint8_t*>(&n);
            o.insert(o.end(), a, a + 2), a = reinterpret_cast<const uint8_t*>(&t[i]), o.insert(o.end(), a, a + 4);
            i = e;
        }
    }
    return o;
}

void Renderer::restoreFilm(int zone, const Bytes& b) {
    stains_.clear(zone);
    constexpr size_t N = size_t(Stains::TX) * Stains::TX;
    std::vector<uint16_t> all;
    std::vector<VkBufferImageCopy> rg;
    for (size_t at = 0; at + sizeof(Stains::Kept) < b.size();) {
        Stains::Kept k;
        memcpy(static_cast<void*>(&k), b.data() + at, sizeof k), at += sizeof k;
        std::vector<uint32_t> t;
        while (t.size() < N && at + 6 <= b.size()) {
            uint16_t n;
            uint32_t v;
            memcpy(&n, b.data() + at, 2), memcpy(&v, b.data() + at + 2, 4), at += 6;
            if (!n || t.size() + n > N) return;                       // not one of ours
            t.insert(t.end(), n, v);
        }
        if (t.size() != N) return;
        const int i = stains_.restore(k);
        if (i < 0) continue;
        VkBufferImageCopy r{};
        r.bufferOffset = all.size() * 2, r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        r.imageOffset = {i % Stains::NX * Stains::TX, i / Stains::NX * Stains::TX, 0}, r.imageExtent = {uint32_t(Stains::TX), uint32_t(Stains::TX), 1};
        rg.push_back(r);
        for (uint32_t v : t) for (int q = 0; q < 4; q++) all.push_back(half(sq(float(v >> (8 * q) & 255) / 255.f) * FILM_SCALE[q]));
    }
    if (rg.empty()) return;
    d_->waitIdle();
    d_->uploadImage(film_[0], all.data(), all.size() * 2, rg);
}

Bytes Renderer::saveSkins() {
    d_->waitIdle();
    return d_->readImage(bodyFilm_[0], 8);
}
void Renderer::restoreSkins(const Bytes& b) {
    Image& i = bodyFilm_[0];
    if (b.size() != size_t(i.w) * i.hgt * 8) return;
    VkBufferImageCopy r{};
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {i.w, i.hgt, 1};
    d_->waitIdle();
    d_->uploadImage(i, b.data(), b.size(), {r});
}

vec2 Renderer::measure(int page, int tile) {
    d_->waitIdle();
    vec2 v;
    if (page >= 0) {
        const Bytes raw = readPages(*d_, film_[0], {page});
        const auto* h = reinterpret_cast<const uint16_t*>(raw.data());
        for (int y = 1; y < Stains::TX - 1; y++) for (int x = 1; x < Stains::TX - 1; x++) v.x += unhalf(h[(y * Stains::TX + x) * 4]), v.y += unhalf(h[(y * Stains::TX + x) * 4 + 1]);
        return v * sq(Stains::SIDE * 1000 / Stains::IN);
    }
    const Bytes raw = d_->readImage(bodyFilm_[0], 8);
    const auto* h = reinterpret_cast<const uint16_t*>(raw.data());
    const uint32_t W = TILE_W * TILES_X, x0 = uint32_t(tile) % TILES_X * TILE_W, y0 = uint32_t(tile) / TILES_X * TILE_H;
    for (uint32_t y = y0; y < y0 + TILE_H; y++) for (uint32_t x = x0; x < x0 + TILE_W; x++) if (y - y0 >= 140 || (x - x0 >= 4 && x - x0 < 188)) v.x += unhalf(h[(y * W + x) * 4]), v.y += unhalf(h[(y * W + x) * 4 + 1]);
    return v * 0.25f;
}

// Liquids: new splashes and wiping first, then one step of flow on every page and every skin that is still wet.
void Renderer::drawFilm(VkCommandBuffer c, const SceneView& s, VkDeviceAddress frame) {
    std::vector<SplatGpu> add, mul;
    for (const Splat& x : s.splats) {
        if (x.tile < 0) continue;
        SplatGpu g{};
        g.rect = {float(uint32_t(x.tile) % TILES_X) / TILES_X, float(uint32_t(x.tile) / TILES_X) / TILES_Y, 1.f / TILES_X, 1.f / TILES_Y};
        const float asp = 96.f / 88.f, cs = std::cos(x.rot), sn = std::sin(x.rot);
        g.ax = {cs * x.size.x, sn * x.size.x * asp, -sn * x.size.y, cs * x.size.y * asp};
        g.at = x.uv, g.amt = x.amount, g.kind = x.kind, g.seed = x.seed;
        (x.kind == 8 ? mul : add).push_back(g);
    }
    auto pc = [&](const void* p, uint32_t n) { vkCmdPushConstants(c, d_->layout, VK_SHADER_STAGE_ALL, 0, n, p); };
    std::vector<int> born;
    for (int i = 0; i < Stains::N; i++) if (stains_.page[i].on && stains_.page[i].born) stains_.page[i].born = false, born.push_back(i);
    for (int b = 0; b < 2; b++) {
        auto& A = b ? stains_.add : add;
        auto& M = b ? stains_.wipe : mul;
        const auto& fresh = b ? born : s.clearTiles;
        if (A.empty() && M.empty() && fresh.empty()) continue;
        Image& img = b ? film_[0] : bodyFilm_[0];
        toColor(c, img, false);
        {
            auto p = beginPass(c, img.w, img.hgt, {{&img, VK_ATTACHMENT_LOAD_OP_LOAD}});
            for (int t : fresh) {
                const uint32_t w = b ? Stains::TX : TILE_W, h = b ? Stains::TX : TILE_H, nx = b ? Stains::NX : TILES_X;
                VkClearAttachment a{VK_IMAGE_ASPECT_COLOR_BIT, 0, {}};
                VkClearRect r{{{int32_t(uint32_t(t) % nx * w), int32_t(uint32_t(t) / nx * h)}, {w, h}}, 0, 1};
                vkCmdClearAttachments(c, 1, &a, 1, &r);
            }
            for (int m = 0; m < 2; m++) {
                const auto& v = m ? M : A;
                if (v.empty()) continue;
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, m ? pWipe_ : pSplat_);
                VkDeviceAddress k[2] = {frame, d_->push(v.data(), v.size() * sizeof(SplatGpu))};
                pc(k, sizeof k);
                vkCmdDraw(c, 4, uint32_t(v.size()), 0, 0);
            }
        }
        toRead(c, img);
    }
    stains_.add.clear(), stains_.wipe.clear();
    stains_.tick(s.filmDt);
    filmAcc_ = std::min(filmAcc_ + double(s.filmDt), 1.0 / 20);
    if (filmAcc_ < 1.0 / 75) return;
    const float dt = float(filmAcc_);
    filmAcc_ = 0;
    const auto pages = s.unstained ? std::vector<std::pair<int, float>>{} : stains_.flowing(dt);
    for (int b = 0; b < 2; b++) {
        const size_t n = b ? pages.size() : s.tileFlow.size();
        if (!n) continue;
        Image& src = b ? film_[0] : bodyFilm_[0];
        Image& tmp = b ? film_[1] : bodyFilm_[1];
        std::vector<VkImageCopy> rg;
        toColor(c, tmp);
        {
            auto p = beginPass(c, tmp.w, tmp.hgt, {{&tmp}});
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFilm_);
            struct K { VkDeviceAddress f; uint32_t src; int32_t mode; vec4 rect; int32_t nb[4]; vec3 g; float dt; vec4 dom; vec2 off; float cell, dry, seed, pad; } k{};
            static_assert(sizeof(K) == 104);
            k.f = frame, k.src = src.id, k.mode = b, k.dry = s.dryRate;
            for (size_t i = 0; i < n; i++) {
                VkOffset3D o;
                VkExtent3D e;
                if (b) {
                    const Stains::Page& q = stains_.page[pages[i].first];
                    o = {pages[i].first % Stains::NX * Stains::TX, pages[i].first / Stains::NX * Stains::TX, 0}, e = {uint32_t(Stains::TX), uint32_t(Stains::TX), 1};
                    for (int j = 0; j < 4; j++) k.nb[j] = q.nb[j] < 0 ? -1 : (q.nb[j] % Stains::NX * Stains::TX) | (q.nb[j] / Stains::NX * Stains::TX) << 16;
                    vec3 U, V, D;
                    Stains::axes(q.side, U, V, D);
                    const vec3 down = q.anchor == 3 ? s.podDown : vec3{0, -1, 0}, along = down - q.n * dot(down, q.n);
                    k.g = {dot(along, U), dot(along, V), -dot(down, q.n)}, k.dt = pages[i].second;
                    const float t = float(Stains::IN) / Stains::SIDE, u0 = float(q.cx) * Stains::SIDE, v0 = float(q.cy) * Stains::SIDE;
                    k.dom = {std::max(-9.f, 1 + (q.dom.x - u0) * t - 0.5f), std::max(-9.f, 1 + (q.dom.y - v0) * t - 0.5f), std::min(200.f, 1 + (q.dom.z - u0) * t - 0.5f), std::min(200.f, 1 + (q.dom.w - v0) * t - 0.5f)};
                    k.off = {float((q.cx & 31) * Stains::IN), float((q.cy & 31) * Stains::IN)}, k.seed = float(q.side + q.anchor * 6) * 0.13f, k.cell = Stains::SIDE * 1000 / Stains::IN;
                } else {
                    uint32_t t = uint32_t(s.tileFlow[i].tile);
                    o = {int32_t(t % TILES_X * TILE_W), int32_t(t / TILES_X * TILE_H), 0}, e = {TILE_W, TILE_H, 1};
                    k.g = s.tileFlow[i].down, k.seed = s.tileFlow[i].seed, k.cell = 0.5f, k.dt = dt;
                }
                k.rect = {float(o.x) / float(src.w), float(o.y) / float(src.hgt), float(e.width) / float(src.w), float(e.height) / float(src.hgt)};
                pc(&k, sizeof k);
                vkCmdDraw(c, 4, 1, 0, 0);
                rg.push_back({{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, o, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, o, e});
            }
        }
        barrier(c, tmp, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        barrier(c, src, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_TRANSFER_WRITE_BIT);
        vkCmdCopyImage(c, tmp.h, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, src.h, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(rg.size()), rg.data());
        barrier(c, src, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
}

// The shadows the sun casts: three maps one inside the other, drawn anew only when the eye or the sun has moved on.
void Renderer::drawSun(VkCommandBuffer c, const SceneView& s, FrameGpu* F, VkDeviceAddress frame) {
    static constexpr float HALF[3] = {5.6f, 28.6f, 117.f}, DEPTH = 190;
    F->sunOn = 0;
    if (lum(s.sunCol) < 1e-4f || s.sunDir.y < 0.01f) return;
    F->sunOn = 1;
    std::vector<mat4> stand;
    for (const auto& q : s.parts) stand.push_back(q.m);
    bool moved = stand.size() != stood_.size();
    for (size_t i = 0; i < stand.size() && !moved; i++) for (int k = 0; k < 16; k++) moved |= std::fabs(stand[i].m[k] - stood_[i].m[k]) > 0.004f;
    if (moved) sun_[0].good = sun_[1].good = false, stood_ = stand;
    const vec3 eye = s.cam.pos + s.origin;
    int budget = sun_[0].good && sun_[1].good && sun_[2].good ? 1 : 3;
    for (int i = 0; i < 3; i++) {
        Cascade& q = sun_[i];
        const bool stale = !q.good || len2(eye - q.at) > sq(HALF[i] * 0.22f) || dot(q.dir, s.sunDir) < 0.999988f;
        if (stale && budget > 0) {
            budget--;
            const vec3 f = s.sunDir, r = normalize(cross(std::fabs(f.y) < 0.95f ? vec3{0, 1, 0} : vec3{1, 0, 0}, f)), u = cross(f, r);
            // stands still by whole texels, so that its edges do not crawl
            const float tx = 2 * HALF[i] / float(SUN_MAP);
            const vec3 at = r * (std::floor(dot(eye, r) / tx) * tx) + u * (std::floor(dot(eye, u) / tx) * tx) + f * dot(eye, f);
            mat4 m;
            for (int k = 0; k < 3; k++) m.at(0, k) = r[k] / HALF[i], m.at(1, k) = u[k] / HALF[i], m.at(2, k) = f[k] / (2 * DEPTH), m.at(3, k) = 0;
            m.at(0, 3) = -dot(at, r) / HALF[i], m.at(1, 3) = -dot(at, u) / HALF[i], m.at(2, 3) = 0.5f - dot(at, f) / (2 * DEPTH), m.at(3, 3) = 1;
            q.m = m, q.at = eye, q.dir = s.sunDir, q.good = true;
            mat4 st = m;                                              // from the coordinates of the stage
            for (int k = 0; k < 3; k++) st.at(k, 3) += m.at(k, 0) * s.origin.x + m.at(k, 1) * s.origin.y + m.at(k, 2) * s.origin.z;
            world_.cull(st, s.origin, eye, 3, 1e9f, true, sunSeen_, nullptr, i == 0 ? 0.f : i == 1 ? 8.f : 40.f);
            toDepth(c, q.map);
            {
                auto p = beginPass(c, SUN_MAP, SUN_MAP, {}, {&q.map, VK_ATTACHMENT_LOAD_OP_CLEAR});
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSun_), world_.draw(c, frame, sunSeen_, 0, &st);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSunCut_), world_.draw(c, frame, sunSeen_, 1, &st);
            }
            toRead(c, q.map);
        }
        F->sunVP[i] = q.m;
        for (int k = 0; k < 3; k++) F->sunVP[i].at(k, 3) += q.m.at(k, 0) * s.origin.x + q.m.at(k, 1) * s.origin.y + q.m.at(k, 2) * s.origin.z;
        (&F->sunTex.x)[i] = float(q.map.id);
        // Who walks or drives about throws a shadow too: drawn every time onto a copy of what the standing things have left.
        bool any = false;
        if (i < 2) for (const living::Figure& g : s.figures) any |= g.shade && length(g.at - q.at) < HALF[i] * 1.45f + g.r;
        if (!any) continue;
        barrier(c, q.map, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        barrier(c, q.live, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, true);
        VkImageCopy all{};
        all.srcSubresource = all.dstSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1};
        all.extent = {SUN_MAP, SUN_MAP, 1};
        vkCmdCopyImage(c, q.map.h, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, q.live.h, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &all);
        barrier(c, q.map, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
        barrier(c, q.live, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT);
        {
            const mat4 st = F->sunVP[i];
            auto p = beginPass(c, SUN_MAP, SUN_MAP, {}, {&q.live, VK_ATTACHMENT_LOAD_OP_LOAD});
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSun_), world_.drawLiving(c, frame, s.figures, st, s.origin, eye, 0, &st);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSunCut_), world_.drawLiving(c, frame, s.figures, st, s.origin, eye, 1, &st);
        }
        toRead(c, q.live);
        (&F->sunTex.x)[i] = float(q.live.id);
    }
}

// What lights the things that move: the lamps and windows of the room they are in, the sun, and the light that comes from all sides.
void Renderer::light(const SceneView& s, FrameGpu* F) {
    using namespace world;
    const vec3 w = s.focusPoint + s.origin, eye = s.cam.pos + s.origin;
    // the smallest room around a place; under the open sky the nearest probe of the town
    auto room = [&](vec3 at, int& sec) {
        int best = -1;
        float vol = 1e18f;
        for (int k : {int(FLAT), int(PLANT), int(TOWN), int(OUTER)}) {
            if (k == OUTER && under(at) == TOWN) continue;
            const auto& P = place(Sector(k)).probes;
            for (size_t i = 0; i < P.size(); i++) {
                const vec3 h = P[i].hi - P[i].lo;
                if (at.x < P[i].lo.x || at.y < P[i].lo.y || at.z < P[i].lo.z || at.x > P[i].hi.x || at.y > P[i].hi.y || at.z > P[i].hi.z || h.x * h.y * h.z >= vol) continue;
                vol = h.x * h.y * h.z, best = int(i), sec = k;
            }
            if (best >= 0) return best;
        }
        sec = under(at);
        return probeAt(under(at), at);
    };
    int sec = 0, es = 0;
    const int pi = room(w, sec), ei = room(eye, es);
    const Place& pl = place(Sector(sec));
    const Lit& lit = s.lit[sec];
    auto sum = [&](int k, int i, vec4* o) {
        for (int q = 0; q < 9; q++) {
            vec3 v;
            for (int g = 0; g < 3; g++) { const float* c = place(Sector(k)).sh[size_t(i)].c[g] + q * 3; v += vec3{c[0], c[1], c[2]} * s.lit[k].g[g].xyz(); }
            o[q] = {v, 0};
        }
    };
    vec4 now[9], here[9];
    sum(sec, pi, now), sum(es, ei, here);
    const int id = sec * 1000 + pi;
    const float k = room_ < 0 || s.dt > 0.2f ? 1.f : 1 - std::exp(-s.dt * 5);
    room_ = id;
    for (int q = 0; q < 9; q++) sh_[q] = sh_[q] + (now[q] - sh_[q]) * k, F->sh[q] = sh_[q];
    F->cubeL = world_.cube(Sector(sec), pi, false).id, F->cubeS = world_.cube(Sector(sec), pi, true).id;
    {
        const auto& c = pl.sh[size_t(pi)].c;
        const float a = c[0][0] + c[0][1] + c[0][2], b = c[2][0] + c[2][1] + c[2][2];
        F->envL = {a + b > 1e-6f ? (lit.g[0].xyz() * a + lit.g[2].xyz() * b) / (a + b) : lit.g[0].xyz(), 0}, F->envS = {lit.g[1].xyz(), 0};
    }
    const Probe& pb = pl.probes[size_t(pi)];
    F->indoors = !open(sec) || !strncmp(pb.name, "shop", 4) ? 1.f : 0.f;
    F->roomAt = pb.at, F->roomLo = pb.lo, F->roomHi = pb.hi;
    // ---- lamps and windows
    struct Lamp { const Light* l; float e; vec3 d; };
    std::vector<Lamp> rects, bulbs;
    for (const Light& l : pl.lights) {
        const vec3 r = l.c - w;
        const float d2 = std::max(len2(r), 1e-4f);
        if (d2 > sq(open(sec) ? 30.f : 14.f)) continue;
        if (!open(sec)) { const vec3 in = l.c + l.n * 0.12f; if (in.x < pb.lo.x - 0.25f || in.y < pb.lo.y - 0.25f || in.z < pb.lo.z - 0.25f || in.x > pb.hi.x + 0.25f || in.y > pb.hi.y + 0.25f || in.z > pb.hi.z + 0.25f) continue; }
        const vec3 col = l.col * lit.g[l.group].xyz() * l.rad;
        if (l.kind == 1) { bulbs.push_back({&l, lum(col) / d2, r}); continue; }
        const float c = -dot(normalize(r), l.n), e = lum(col) * 4 * l.hx * l.hy * std::max(c, 0.08f) / (d2 + l.hx * l.hy);
        if (e > 1e-5f) rects.push_back({&l, e, r});
    }
    auto by = [](const Lamp& a, const Lamp& b) { return a.e > b.e; };
    std::sort(rects.begin(), rects.end(), by), std::sort(bulbs.begin(), bulbs.end(), by);
    // Lamps hang in housings and windows in reveals, which the baked light knows and the bare rectangles do not: what stands in a room
    // gets no more from them than the room itself has.
    float dim = 1;
    if (!open(sec)) {
        float all = 0;
        for (const Lamp& l : rects) all += l.e;
        if (const float most = (sec == FLAT ? 1.2f : 9.f) * 0.282095f * lum(now[0].xyz()); all > most) dim = most / all;
        for (Lamp& l : rects) l.e *= dim;
    }
    // ---- does the sun reach what is looked at?
    float sees = 0;
    if (F->sunOn > 0.5f) {
        sees = 1;
        for (int q = 0; q < SECTORS && sees > 0; q++) {
            const Place& p = place(Sector(q));
            if (length(vmax(vmax(p.lo - w, w - p.hi), vec3{})) > 40) continue;
            for (const Solid& b : p.solids) {
                if (b.kind == GLASS) continue;
                const vec3 o = w + s.sunDir * 0.03f - b.c, lo{dot(o, b.r.c[0]), dot(o, b.r.c[1]), dot(o, b.r.c[2])}, ld{dot(s.sunDir, b.r.c[0]), dot(s.sunDir, b.r.c[1]), dot(s.sunDir, b.r.c[2])};
                float t0 = 0, t1 = 1e9f;
                for (int a = 0; a < 3; a++) {
                    if (std::fabs(ld[a]) < 1e-6f) { if (std::fabs(lo[a]) > b.h[a]) t1 = -1; continue; }
                    float u = (-b.h[a] - lo[a]) / ld[a], v = (b.h[a] - lo[a]) / ld[a];
                    if (u > v) std::swap(u, v);
                    t0 = std::max(t0, u), t1 = std::min(t1, v);
                }
                if (t1 > t0) { sees = 0; break; }
            }
        }
    }
    sunAt_ += (sees - sunAt_) * (s.dt > 0.2f ? 1.f : 1 - std::exp(-s.dt * 6));
    vec3 key{};
    float el = 0;
    for (size_t i = 0; i < rects.size() && F->nRect < 6; i++) {
        const Light& l = *rects[i].l;
        RectLightGpu r{};
        r.p = l.c - s.origin, r.ux = l.ux, r.hx = l.hx, r.uy = l.uz, r.hy = l.hy, r.n = l.n, r.rad = l.col * lit.g[l.group].xyz() * (l.rad * dim);
        const bool main = sunAt_ < 0.5f && rects[i].e > 0.35f * rects[0].e && dot(normalize(rects[i].d), normalize(rects[0].d)) > 0.55f;
        r.key = main ? 1.f : 0.f;
        if (main) key += r.rad * rects[i].e;
        el += rects[i].e;
        F->rect[F->nRect++] = r;
    }
    if (sunAt_ >= 0.5f) key = s.sunCol;
    F->keyCol = lum(key) > 1e-6f ? key / lum(key) : vec3{1, 1, 1};
    F->keySoft = lerp(0.24f, 0.02f, smooth(0.4f, 0.6f, sunAt_));
    // ---- the eye settles on how bright it is around it and where it looks
    const float amb = 0.282095f * (0.6f * lum(here[0].xyz()) + 0.4f * lum(now[0].xyz())), sun = F->sunOn * lum(s.sunCol) * (open(es) ? 0.30f : 0.f) + 0.25f * sunAt_ * lum(s.sunCol);
    const float level = std::max(amb * 1.6f + el * 0.85f + sun, 1e-4f), want = clampf(1.30f / std::pow(level, 0.86f), 0.02f, 6.f);
    exp_ = exp_ <= 0 || s.dt > 0.2f ? want : exp_ * std::exp(std::log(want / exp_) * (1 - std::exp(-s.dt * (want < exp_ ? 2.6f : 1.4f))));
    F->exposure = s.exposure * lerp(1.f, exp_, s.adapt);
    if (s.lamp.w > 0) F->ptPos[0] = {s.lamp.x, s.lamp.y, s.lamp.z, 0.05f}, F->ptCol[0] = vec4{1.0f, 0.95f, 0.88f, 0} * (s.lamp.w * std::max(0.08f, 1.6f / std::max(exp_, 0.02f))), F->nPoint = 1;
    for (const auto& g : s.glows) if (F->nPoint < 4) F->ptPos[F->nPoint] = {g.p, g.r}, F->ptCol[F->nPoint++] = {g.col, 0};
    for (const Lamp& b : bulbs) if (F->nPoint < 4 && b.e > 1e-5f) F->ptPos[F->nPoint] = {b.l->c - s.origin, std::max(b.l->hx, 0.02f)}, F->ptCol[F->nPoint++] = {b.l->col * lit.g[b.l->group].xyz() * (b.l->rad * PI), 0}, el += b.e;
}

void Renderer::planPipelines(VkFormat out) {
    auto add = [&](VkPipeline& to, const char* vs, const char* fs, const PipeDesc& d) { todo_.push_back([this, &to, vs, fs, d] { to = pipe(vs, fs, d); }); };
    PipeDesc m;
    m.color = {HDR};
    m.depth = DEP;
    m.samples = MS;
    m.depthTest = m.depthWrite = true;
    add(pWorld_, "world.vert", "world.frag", m);
    PipeDesc cu = m;
    cu.alphaToCoverage = true;
    add(pCut_, "world.vert", "worldcut.frag", cu);
    PipeDesc sk = m;
    sk.depthWrite = false;
    add(pSky_, "sky.vert", "sky.frag", sk);
    PipeDesc mk = sk;
    mk.blend = {Blend::Mul};
    add(pMark_, "world.vert", "wmark.frag", mk);
    mk.blend = {Blend::Premul};
    add(pPane_, "world.vert", "wglass.frag", mk);
    PipeDesc su;
    su.depth = DEP;
    su.depthTest = su.depthWrite = true;
    add(pSun_, "world.vert", nullptr, su);
    add(pSunCut_, "world.vert", "wshadow.frag", su);
    add(pProp_, "prop.vert", "prop.frag", m);
    PipeDesc gl = m;
    gl.depthWrite = false;
    gl.blend = {Blend::Premul};
    add(pGlass_, "prop.vert", "glass.frag", gl);
    add(pBody_, "body.vert", "body.frag", m);
    PipeDesc wo = m;
    wo.depthWrite = false;
    wo.blend = {Blend::Alpha};
    add(pWound_, "body.vert", "wound.frag", wo);
    add(pSleeve_, "sleeve.vert", "sleeve.frag", m);
    add(pArm_, "arm.vert", "arm.frag", m);
    PipeDesc dr = m;
    dr.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    dr.blend = {Blend::Alpha};
    add(pDrop_, "drop.vert", "drop.frag", dr);
    PipeDesc pu = dr;
    pu.depthWrite = false, pu.blend = {Blend::Alpha};
    add(pPuff_, "drop.vert", "puff.frag", pu);
    PipeDesc fl;
    fl.color = {FILM};
    fl.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    add(pFilm_, "quad.vert", "film.frag", fl);
    fl.blend = {Blend::Add};
    add(pSplat_, "splat.vert", "splat.frag", fl);
    fl.blend = {Blend::Mul};
    add(pWipe_, "splat.vert", "splat.frag", fl);
    PipeDesc p;
    p.color = {VK_FORMAT_R8G8B8A8_UNORM};
    p.depth = DEP;
    p.depthTest = p.depthWrite = true;
    add(pPre_, "world.vert", "pre.frag", p);
    PipeDesc q;
    q.color = {VK_FORMAT_R8G8B8A8_UNORM};
    q.blend = {Blend::Mul};
    q.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    add(pOcc_, "occ.vert", "occ.frag", q);
    PipeDesc f;
    f.color = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};
    f.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    add(pFace_, "quad.vert", "face.frag", f);
    PipeDesc b;
    b.color = {HDR};
    add(pBloomD_, "full.vert", "bloom.frag", b);
    PipeDesc ne;
    ne.color = {VK_FORMAT_R8_UNORM};
    add(pNear_, "full.vert", "near.frag", ne);
    b.blend = {Blend::Add};
    add(pBloomU_, "full.vert", "bloom.frag", b);
    PipeDesc o;
    o.color = {out};
    add(pPost_, "post.vert", "post.frag", o);
    o.blend = {Blend::Alpha};
    o.topo = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    add(pUi_, "ui.vert", "ui.frag", o);
}

bool Renderer::prepare(VkFormat out) {
    if (outFmt_ == VK_FORMAT_UNDEFINED) {
        outFmt_ = out;
        readSteps();
        planPipelines(out);
    }
    if (done_ < todo_.size()) {
        todo_[done_++]();
        if (done_ == todo_.size()) writeSteps("pictures");
        return false;
    }
    return world_.load();
}

// A thin bar without words, while the first start translates the programs.
void Renderer::drawProgress(VkImageView target, VkImage image, VkExtent2D ext, const float rot[4], VkFormat fmt) {
    VkCommandBuffer c = d_->cur().cmd;
    Image out;
    out.h = image, out.fmt = fmt;
    barrier(c, out, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, true);
    {
        Target t;
        t.view = target, t.load = VK_ATTACHMENT_LOAD_OP_CLEAR;
        auto p = beginPass(c, ext.width, ext.height, {t});
        auto bar = [&](float x0, float x1, float grey) {
            auto at = [&](float x, float y) { return vec2{(rot[0] * x + rot[1] * y + 1) * 0.5f * float(ext.width), (rot[2] * x + rot[3] * y + 1) * 0.5f * float(ext.height)}; };
            vec2 a = at(x0, 0.800f), b = at(x1, 0.806f);
            VkClearAttachment k{VK_IMAGE_ASPECT_COLOR_BIT, 0, {}};
            k.clearValue.color = {{grey, grey, grey, 1}};
            VkClearRect r{{{int32_t(std::min(a.x, b.x)), int32_t(std::min(a.y, b.y))}, {uint32_t(std::fabs(a.x - b.x)) + 1, uint32_t(std::fabs(a.y - b.y)) + 1}}, 0, 1};
            vkCmdClearAttachments(c, 1, &k, 1, &r);
        };
        bar(-0.16f, 0.16f, 0.05f);
        bar(-0.16f, -0.16f + 0.32f * (0.35f * float(done_) / float(std::max<size_t>(1, todo_.size())) + 0.65f * world_.progress()), 0.55f);
    }
    barrier(c, out, d_->swap ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, d_->swap ? VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            d_->swap ? 0 : VK_ACCESS_2_MEMORY_READ_BIT);
}

void Renderer::resize(uint32_t w, uint32_t h) {
    if (w == w_ && h == h_) return;
    d_->waitIdle();
    for (Image* i : {&colorMs_, &depthMs_, &color_, &depth_, &preN_, &preD_, &occ_, &near_[0], &near_[1]}) d_->destroyImage(*i);
    for (auto& i : bloom_) d_->destroyImage(i);
    w_ = w, h_ = h;
    const VkImageUsageFlags CA = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, DA = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, SA = VK_IMAGE_USAGE_SAMPLED_BIT;
    ImageDesc c{w, h, HDR, CA};
    c.samples = MS, c.transient = true;
    colorMs_ = d_->image(c);
    ImageDesc z{w, h, DEP, DA};
    z.samples = MS, z.transient = true;
    depthMs_ = d_->image(z);
    color_ = d_->image({w, h, HDR, CA | SA});
    depth_ = d_->image({w, h, DEP, DA | SA});
    uint32_t hw = (w + 1) / 2, hh = (h + 1) / 2;
    preN_ = d_->image({hw, hh, VK_FORMAT_R8G8B8A8_UNORM, CA | SA});
    preD_ = d_->image({hw, hh, DEP, DA | SA});
    occ_ = d_->image({hw, hh, VK_FORMAT_R8G8B8A8_UNORM, CA | SA});
    for (Image& i : near_) i = d_->image({hw, hh, VK_FORMAT_R8_UNORM, CA | SA});
    for (int i = 0; i < 6; i++) {
        hw = std::max(1u, w >> (i + 1)), hh = std::max(1u, h >> (i + 1));
        bloom_[i] = d_->image({hw, hh, HDR, CA | SA});
    }
    logf("render size %ux%u", w, h);
}

void Renderer::draw(const SceneView& s, VkImageView target, VkImage targetImage, VkExtent2D ext, const float rot[4], VkFormat fmt) {
    while (!prepare(fmt)) {}
    VkCommandBuffer c = d_->cur().cmd;

    // ---- frame constants
    VkDeviceAddress fa;
    auto* F = static_cast<FrameGpu*>(d_->alloc(sizeof(FrameGpu), fa));
    memset(static_cast<void*>(F), 0, sizeof *F);
    float aspect = float(w_) / float(h_);
    F->view = viewMatrix(s.cam.pos, s.cam.right, s.cam.up, s.cam.fwd);
    F->vp = projection(s.cam.tanX, aspect, 0.01f) * F->view;
    F->ivp = inverse(F->vp);
    F->cam = s.cam.pos, F->time = s.time;
    F->res = {float(w_), float(h_), 1.f / float(w_), 1.f / float(h_)};
    F->camR = s.cam.right, F->tanX = s.cam.tanX, F->camU = s.cam.up, F->aspect = aspect, F->camF = s.cam.fwd, F->dt = s.dt;
    F->origin = s.origin, F->shove = s.shove, F->beside = s.beside;
    F->occTex = occ_.id;
    F->faceA = faceA_.id, F->faceB = faceB_.id;
    F->bodyFilm = bodyFilm_[0].id, F->filmTex = film_[0].id;
    F->miscTex = miscTex_;
    F->detailTex = texture("detail"), F->wearTex = texture("wear");
    F->sleeveTex = texture("sleeves"), F->scarTex = texture("scars");
    F->age = s.age, F->fear = s.fear;
    F->focus = {0, 0, s.vignette, s.grain}, F->ring = s.ring;
    F->sunDir = s.sunDir, F->sunCol = s.sunCol;
    F->skyMix = s.sky.mix, F->skyA = {s.sky.ga, 0}, F->skyB = {s.sky.gb, 0};
    F->cloud = {s.sky.drift.x, s.sky.drift.y, 0, s.sky.cover}, F->cloud2 = {s.sky.clouds, 0};
    F->skyTex = {world_.sky(s.sky.a), world_.sky(s.sky.b), world_.sky(4 + s.sky.sheet), 0};
    for (const Lay& l : s.lays) stains_.lay(l);
    world_.prepare(s);
    F->nStain = s.unstained ? 0 : stains_.table(F->stain);
    tables(*F);

    // ---- occluder boxes: one per eraser, then the scene's extras
    uint32_t nb = uint32_t(s.erasers.size() + s.extraBoxes.size());
    VkDeviceAddress ba;
    auto* B = static_cast<BoxGpu*>(d_->alloc(std::max(1u, nb) * sizeof(BoxGpu), ba));
    for (size_t i = 0; i < s.erasers.size(); i++) B[i] = s.erasers[i].box;
    for (size_t i = 0; i < s.extraBoxes.size(); i++) B[s.erasers.size() + i] = s.extraBoxes[i];

    // ---- erasers, ordered by how large their face appears
    struct Item { uint32_t src; float px; };
    std::vector<Item> vis;
    for (size_t i = 0; i < s.erasers.size(); i++) {
        const auto& e = s.erasers[i];
        vec3 ctr = e.box.c;
        float z = dot(ctr - s.cam.pos, s.cam.fwd);
        float px = 0.030f / (std::max(z, 0.05f) * s.cam.tanX) * 0.5f * float(w_);
        vec4 q = F->vp * vec4(ctr, 1);
        float m = 0.09f / (std::max(z, 0.05f) * s.cam.tanX);
        if (z < -0.05f || std::fabs(q.x) > (1 + m) * std::max(q.w, 0.02f) || std::fabs(q.y) > (1 + m * aspect) * std::max(q.w, 0.02f)) continue;
        vis.push_back({uint32_t(i), px});
    }
    std::sort(vis.begin(), vis.end(), [](const Item& a, const Item& b) { return a.px > b.px; });
    VkDeviceAddress ea, faceAddr;
    size_t ne = vis.size();
    auto* E = static_cast<EraserGpu*>(d_->alloc(std::max<size_t>(1, ne) * sizeof(EraserGpu), ea));
    auto* FG = static_cast<FaceGpu*>(d_->alloc(std::max<size_t>(1, ne) * sizeof(FaceGpu), faceAddr));
    struct FaceTile { uint32_t idx; vec4 rect; VkRect2D part; };
    std::vector<FaceTile> tiles;
    float sx = 0, sy = 0, rowH = 0;
    size_t nHi = 0;
    std::vector<uint32_t> bodyHi, bodyLo, woundHi, woundLo, sleeveHi, sleeveLo;
    std::vector<int> slot(s.erasers.size(), -1);
    for (size_t k = 0; k < ne; k++) {
        const auto& src = s.erasers[vis[k].src];
        slot[vis[k].src] = int(k);
        EraserGpu e = src.g;
        FaceGpu fg = src.face;
        vec3 toEye = s.cam.pos - (src.box.c + src.g.r1 * 0.021f);
        fg.view = {dot(toEye, src.g.r0), dot(toEye, src.g.r1), dot(toEye, src.g.r2)};
        fg.time = s.time;
        FG[k] = fg;
        e.faceRect = {0, 0, 0, 0};
        if (src.showFace && src.showBody) {
            // a little less than a texel per pixel: the grain of the skin comes on top of it
            static constexpr float STEP[9] = {768, 512, 384, 256, 192, 128, 96, 64, 48};
            const float want = vis[k].px * 0.90f;
            float tw = STEP[0];
            for (int i = 1; i < 9 && want <= STEP[i]; i++) tw = STEP[i];
            float th = std::floor(tw * 28.f / 30.f);
            if (sx + tw > FACE_ATLAS) sx = 0, sy += rowH, rowH = 0;
            while (tw > 48 && sy + th > FACE_ATLAS) tw *= 0.5f, th = std::floor(tw * 28.f / 30.f);
            if (sy + th <= FACE_ATLAS) {
                e.faceRect = {sx / FACE_ATLAS, sy / FACE_ATLAS, tw / FACE_ATLAS, th / FACE_ATLAS};
                e.faceTexel = 1.f / FACE_ATLAS;
                // which part of it will be seen: the corners of a net over the face, with room for how far a body bends
                float lo[2] = {1, 1}, hi[2] = {0, 0};
                if (fg.view.z > -0.012f)
                    for (int j = 0; j <= 8; j++) for (int i = 0; i <= 8; i++) {
                        const float u = float(i) / 8, t = float(j) / 8;
                        const vec4 q = F->vp * vec4(vec3{src.g.tx, src.g.ty, src.g.tz} + (src.g.r0 * (-15 + 30 * u) + src.g.r1 * (70 - 28 * t) + src.g.r2 * 8) * 0.001f, 1);
                        if (q.w > 0.004f && (std::fabs(q.x) > 1.25f * q.w || std::fabs(q.y) > 1.25f * q.w)) continue;
                        lo[0] = std::min(lo[0], u), hi[0] = std::max(hi[0], u), lo[1] = std::min(lo[1], t), hi[1] = std::max(hi[1], t);
                    }
                if (hi[0] >= lo[0]) {
                    const float x0 = std::floor(sx + tw * std::max(0.f, lo[0] - 0.17f)), x1 = std::ceil(sx + tw * std::min(1.f, hi[0] + 0.17f));
                    const float y0 = std::floor(sy + th * std::max(0.f, lo[1] - 0.17f)), y1 = std::ceil(sy + th * std::min(1.f, hi[1] + 0.17f));
                    tiles.push_back({uint32_t(k), e.faceRect, {{int32_t(x0), int32_t(y0)}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}}});
                }
                sx += tw, rowH = std::max(rowH, th);
            }
        }
        if (src.filmTile >= 0) {
            uint32_t t = uint32_t(src.filmTile);
            e.filmRect = {float(t % TILES_X) / TILES_X, float(t / TILES_X) / TILES_Y, 1.f / TILES_X, 1.f / TILES_Y};
        } else
            e.filmRect = {0, 0, 0, 0};
        // four nearest occluders
        float dist[4] = {1e9f, 1e9f, 1e9f, 1e9f};
        e.nBox = 0;
        for (uint32_t i = 0; i < nb; i++) {
            if (i == vis[k].src || (src.inHand && s.handBox >= 0 && i == s.erasers.size() + size_t(s.handBox))) continue;
            if (i < s.erasers.size() && s.erasers[i].box.hx <= 0) continue;
            float d2 = len2(B[i].c - src.box.c);
            if (d2 > 0.16f * 0.16f) continue;
            for (int j = 0; j < 4; j++)
                if (d2 < dist[j]) {
                    for (int q = 3; q > j; q--) dist[q] = dist[q - 1], e.boxIdx[q] = e.boxIdx[q - 1];
                    dist[j] = d2, e.boxIdx[j] = i;
                    e.nBox = std::min(e.nBox + 1, 4u);
                    break;
                }
        }
        for (const vec4& q : e.cut) if (q.w <= 900) e.flags |= 16u;
        for (const vec4& q : e.bite) if (q.w > 0) e.flags |= 16u;
        e.flags &= ~(128u | 256u);
        for (const vec4& q : e.dent) if (q.w > 0) e.flags |= 128u;
        for (const vec4& q : e.gash) if (q.w > 0) e.flags |= 16u | 256u;
        if (!src.showSleeve && !(e.flags & 8u)) e.sleeve.w = -1;
        E[k] = e;
        bool hi = vis[k].px > 90 && nHi < 10;
        if (hi) nHi++;
        if (src.showBody) {
            (hi ? bodyHi : bodyLo).push_back(uint32_t(k));
            if (e.flags & 16u) (hi ? woundHi : woundLo).push_back(uint32_t(k));
        }
        if (src.showSleeve) (hi ? sleeveHi : sleeveLo).push_back(uint32_t(k));
    }
    VkDeviceAddress aa;
    std::vector<ArmGpu> ag;
    for (const auto& a : s.arms) {
        if (a.owner >= 0 && slot[size_t(a.owner)] < 0) continue;
        ArmGpu q = a.g;
        q.boxIdx = a.owner >= 0 ? uint32_t(a.owner) : 0;
        q.nBox = a.owner >= 0 && s.erasers[size_t(a.owner)].box.hx > 0 ? 1 : 0;
        ag.push_back(q);
    }
    aa = d_->push(ag.data(), ag.size() * sizeof(ArmGpu));

    // ---- props: solid ones first, clear ones from back to front
    struct PropRun { int mesh; uint32_t at, n; };
    std::vector<PropRun> solid, clear;
    VkDeviceAddress pa = 0;
    if (!s.props.empty()) {
        std::vector<std::pair<float, uint32_t>> ord;
        for (size_t i = 0; i < s.props.size(); i++) {
            const PropDraw& q = s.props[i];
            if (q.mesh < 0) continue;
            const PropMesh& m = props_[size_t(q.mesh)];
            vec3 lc = (m.lo + m.hi) * 0.5f, wc = (q.m * vec4(lc, 1)).xyz();
            ord.push_back({q.clear ? 1e6f - len2(wc - s.cam.pos) : float(q.mesh), uint32_t(i)});
        }
        std::sort(ord.begin(), ord.end());
        auto* G = static_cast<PropGpu*>(d_->alloc(std::max<size_t>(1, ord.size()) * sizeof(PropGpu), pa));
        for (size_t k = 0; k < ord.size(); k++) {
            const PropDraw& q = s.props[ord[k].second];
            PropGpu g;
            for (int c2 = 0; c2 < 4; c2++) g.r0[c2] = q.m.at(0, c2), g.r1[c2] = q.m.at(1, c2), g.r2[c2] = q.m.at(2, c2);
            g.tint = q.tint, g.par = q.par, g.ext = q.ext, g.kind = uint32_t(q.kind), g.seed = q.seed;
            const PropMesh& m = props_[size_t(q.mesh)];
            vec3 wc = (q.m * vec4((m.lo + m.hi) * 0.5f, 1)).xyz();
            float dist[4] = {1e9f, 1e9f, 1e9f, 1e9f};
            if (!q.clear)
                for (uint32_t i = 0; i < nb; i++) {
                    if (q.skipBox >= 0 && i == s.erasers.size() + size_t(q.skipBox)) continue;
                    if (B[i].hx <= 0) continue;
                    float d2 = len2(B[i].c - wc);
                    if (d2 > 0.18f * 0.18f) continue;
                    for (int j = 0; j < 4; j++)
                        if (d2 < dist[j]) {
                            for (int w = 3; w > j; w--) dist[w] = dist[w - 1], g.boxIdx[w] = g.boxIdx[w - 1];
                            dist[j] = d2, g.boxIdx[j] = i, g.nBox = std::min(g.nBox + 1, 4u);
                            break;
                        }
                }
            G[k] = g;
            auto& run = q.clear ? clear : solid;
            if (!run.empty() && run.back().mesh == q.mesh && run.back().at + run.back().n == k) run.back().n++;
            else run.push_back({q.mesh, uint32_t(k), 1});
        }
    }

    auto pc = [&](const void* p, uint32_t n, uint32_t off = 0) { vkCmdPushConstants(c, d_->layout, VK_SHADER_STAGE_ALL, off, n, p); };
    auto bind = [&](VkPipeline p) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); };

    if (!(without & W_WET) || s.filmOnly) drawFilm(c, s, fa);
    d_->timestamp("film");
    if (s.filmOnly) return;
    if (!(without & W_SUN)) drawSun(c, s, F, fa);
    else F->sunOn = 0;
    light(s, F);
    d_->timestamp("sun");

    // ---- faces
    toColor(c, faceA_, false), toColor(c, faceB_, false);
    if (!tiles.empty() && !(without & W_FACE)) {
        auto p = beginPass(c, FACE_ATLAS, FACE_ATLAS, {{&faceA_, VK_ATTACHMENT_LOAD_OP_DONT_CARE}, {&faceB_, VK_ATTACHMENT_LOAD_OP_DONT_CARE}});
        bind(pFace_);
        for (auto& t : tiles) {
            vkCmdSetScissor(c, 0, 1, &t.part);
            struct { VkDeviceAddress f, r; vec4 rect; uint32_t idx, pad; } k{fa, faceAddr, t.rect, t.idx, 0};
            pc(&k, sizeof k);
            vkCmdDraw(c, 4, 1, 0, 0);
        }
    }
    toRead(c, faceA_), toRead(c, faceB_);
    d_->timestamp("faces");

    // ---- half-resolution shadows and occlusion on the world
    const vec3 eye = s.cam.pos + s.origin;
    float reach = 0;                                      // how far away something stands that darkens its surroundings
    for (uint32_t i = 0; i < nb; i++) if (B[i].hx > 0) if (const float d = length(B[i].c - s.cam.pos); d < 14) reach = std::max(reach, d + 1.2f);
    toColor(c, preN_), toDepth(c, preD_);
    {
        auto p = beginPass(c, preN_.w, preN_.hgt, {{&preN_, VK_ATTACHMENT_LOAD_OP_CLEAR}}, {&preD_, VK_ATTACHMENT_LOAD_OP_CLEAR});
        if (reach > 0 && !(without & W_SHADE)) {
            bind(pPre_);
            world_.cull(F->vp, s.origin, eye, 1, reach, false, low_);
            world_.draw(c, fa, low_, 0), world_.drawLiving(c, fa, s.figures, F->vp, s.origin, F->cam + s.origin, 0);
        }
    }
    toRead(c, preN_), toRead(c, preD_);
    toColor(c, occ_);
    {
        VkClearValue one{};
        one.color = {{1, 1, 1, 1}};
        auto p = beginPass(c, occ_.w, occ_.hgt, {{&occ_, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, one}});
        if (nb && !(without & W_SHADE)) {
            bind(pOcc_);
            struct { VkDeviceAddress f, b; uint32_t d, n; } k{fa, ba, preD_.id, preN_.id};
            pc(&k, sizeof k);
            vkCmdDraw(c, 4, nb, 0, 0);
        }
    }
    toRead(c, occ_);
    d_->timestamp("occlusion");

    // ---- main pass
    toColor(c, colorMs_), toDepth(c, depthMs_), toColor(c, color_), toDepth(c, depth_);
    {
        Target ct{&colorMs_, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE};
        ct.resolve = &color_;
        Target dt{&depthMs_, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE};
        dt.resolve = &depth_;
        auto p = beginPass(c, w_, h_, {ct}, dt);
        auto drawSet = [&](VkPipeline pl, Mesh* m, const std::vector<uint32_t>& hi, const std::vector<uint32_t>& lo) {
            if (hi.empty() && lo.empty()) return;
            bind(pl);
            for (int l = 0; l < 2; l++) {
                const auto& set = l ? lo : hi;
                if (set.empty()) continue;
                bindIndex(c, m[l]);
                for (size_t a = 0; a < set.size();) {
                    size_t b = a + 1;
                    while (b < set.size() && set[b] == set[b - 1] + 1) b++;
                    struct { VkDeviceAddress f, e, v, b; uint32_t first, pad; } k{fa, ea, m[l].v.addr, ba, set[a], 0};
                    pc(&k, sizeof k);
                    vkCmdDrawIndexed(c, m[l].count, uint32_t(b - a), 0, 0, 0);
                    a = b;
                }
            }
        };
        auto drawProps = [&](VkPipeline pl, const std::vector<PropRun>& runs) {
            if (runs.empty()) return;
            bind(pl);
            bindIndex(c, propBuf_);
            VkDeviceAddress k[4] = {fa, propBuf_.v.addr, pa, ba};
            pc(k, sizeof k);
            for (const PropRun& r : runs) {
                const PropMesh& m = props_[size_t(r.mesh)];
                vkCmdDrawIndexed(c, m.nI, r.n, m.firstI, int32_t(m.firstV), r.at);
            }
        };
        const bool things = !(without & W_THINGS), wet = !(without & W_WET);
        if (!(without & W_BODY)) drawSet(pBody_, body_, bodyHi, bodyLo), drawSet(pWound_, body_, woundHi, woundLo), drawSet(pSleeve_, sleeve_, sleeveHi, sleeveLo);
        if (things) drawProps(pProp_, solid);
        if (!ag.empty() && !(without & W_BODY)) {
            bind(pArm_);
            int l = ag.size() > 24 ? 1 : 0;
            bindIndex(c, arm_[l]);
            struct { VkDeviceAddress f, a, v, b; uint32_t first, pad; } k{fa, aa, arm_[l].v.addr, ba, 0, 0};
            pc(&k, sizeof k);
            vkCmdDrawIndexed(c, arm_[l].count, uint32_t(ag.size()), 0, 0, 0);
        }
        if (!s.strands.empty() && wet) {
            bind(pDrop_);
            VkDeviceAddress k[2] = {fa, d_->push(s.strands.data(), s.strands.size() * sizeof(Strand))};
            pc(k, sizeof k);
            vkCmdDraw(c, 4, uint32_t(s.strands.size()), 0, 0);
        }
        // the world last: most of its pixels are then rejected early where something stands in front
        if (!(without & W_WORLD)) {
        world_.cull(F->vp, s.origin, eye, 15, 1e9f, false, seen_);
        bind(pWorld_), world_.drawLiving(c, fa, s.figures, F->vp, s.origin, eye, 0), world_.draw(c, fa, seen_, 0);
        bind(pCut_), world_.draw(c, fa, seen_, 1), world_.drawLiving(c, fa, s.figures, F->vp, s.origin, eye, 1);
        bind(pSky_);
        pc(&fa, sizeof fa);
        vkCmdDraw(c, 3, 1, 0, 0);
        bind(pMark_), world_.draw(c, fa, seen_, 3);
        bind(pPane_), world_.drawLiving(c, fa, s.figures, F->vp, s.origin, eye, 2), world_.draw(c, fa, seen_, 2);
        }
        if (things) drawProps(pGlass_, clear);
        if (!s.puffs.empty() && wet) {
            bind(pPuff_);
            VkDeviceAddress q[2] = {fa, d_->push(s.puffs.data(), s.puffs.size() * sizeof(Strand))};
            pc(q, sizeof q);
            vkCmdDraw(c, 4, uint32_t(s.puffs.size()), 0, 0);
        }
    }
    toRead(c, color_), toRead(c, depth_);
    for (int i = 0; i < 3 && !(without & W_SHADE); i++) {  // what stands close around every place: once around, then smoothed across and down
        Image& to = near_[i & 1];
        toColor(c, to, false);
        {
            auto p = beginPass(c, to.w, to.hgt, {{&to, VK_ATTACHMENT_LOAD_OP_DONT_CARE}});
            bind(pNear_);
            struct { VkDeviceAddress f; uint32_t src, depth; int32_t mode, pad; } k{fa, near_[1 - (i & 1)].id, depth_.id, i, 0};
            pc(&k, sizeof k);
            vkCmdDraw(c, 3, 1, 0, 0);
        }
        toRead(c, to);
    }
    d_->timestamp("near");
    d_->timestamp("main");

    // ---- bloom
    for (int i = 0; i < 6 && !(without & W_GLOW); i++) {
        toColor(c, bloom_[i]);
        {
            auto p = beginPass(c, bloom_[i].w, bloom_[i].hgt, {{&bloom_[i]}});
            bind(pBloomD_);
            const Image& src = i ? bloom_[i - 1] : color_;
            struct { VkDeviceAddress f; uint32_t src; int32_t mode; vec2 t; } k{fa, src.id, i ? 1 : 0, {1.f / float(src.w), 1.f / float(src.hgt)}};
            pc(&k, sizeof k);
            vkCmdDraw(c, 3, 1, 0, 0);
        }
        toRead(c, bloom_[i]);
    }
    for (int i = 4; i >= 0 && !(without & W_GLOW); i--) {
        toColor(c, bloom_[i], false);
        {
            auto p = beginPass(c, bloom_[i].w, bloom_[i].hgt, {{&bloom_[i], VK_ATTACHMENT_LOAD_OP_LOAD}});
            bind(pBloomU_);
            const Image& src = bloom_[i + 1];
            struct { VkDeviceAddress f; uint32_t src; int32_t mode; vec2 t; } k{fa, src.id, 2, {1.f / float(src.w), 1.f / float(src.hgt)}};
            pc(&k, sizeof k);
            vkCmdDraw(c, 3, 1, 0, 0);
        }
        toRead(c, bloom_[i]);
    }
    d_->timestamp("post");
    d_->split();
    c = d_->cur().cmd;

    // ---- tone mapping and symbols, straight into the output
    Image out;
    out.h = targetImage, out.fmt = fmt;
    barrier(c, out, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, true);
    {
        Target t;
        t.view = target;
        auto p = beginPass(c, ext.width, ext.height, {t});
        bind(pPost_);
        struct { VkDeviceAddress f; uint32_t src, bloom; vec4 fade, rot; float amt; uint32_t near; } k{fa, color_.id, bloom_[0].id, s.fade, {rot[0], rot[1], rot[2], rot[3]}, s.bloom, near_[0].id};
        pc(&k, sizeof k);
        vkCmdDraw(c, 3, 1, 0, 0);
        if (!s.ui.empty()) {
            bind(pUi_);
            bool turned = rot[0] == 0;
            struct { VkDeviceAddress q; vec2 size; vec4 rot; } u{d_->push(s.ui.data(), s.ui.size() * sizeof(UiQuad)),
                                                                 {float(turned ? ext.height : ext.width), float(turned ? ext.width : ext.height)},
                                                                 {rot[0], rot[1], rot[2], rot[3]}};
            pc(&u, sizeof u);
            vkCmdDraw(c, 4, uint32_t(s.ui.size()), 0, 0);
        }
    }
    barrier(c, out, d_->swap ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, d_->swap ? VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            d_->swap ? 0 : VK_ACCESS_2_MEMORY_READ_BIT);
    if (shown_ >= 0 && ++shown_ > 120) settle();
}

void Renderer::destroy() {
    d_->waitIdle();
    for (auto p : all_) vkDestroyPipeline(d_->dev, p, nullptr);
    all_.clear();
    for (Image* i : {&colorMs_, &depthMs_, &color_, &depth_, &preN_, &preD_, &occ_, &near_[0], &near_[1], &faceA_, &faceB_, &bodyFilm_[0], &bodyFilm_[1], &film_[0], &film_[1], &sun_[0].map, &sun_[1].map, &sun_[2].map}) d_->destroyImage(*i);
    for (auto& i : bloom_) d_->destroyImage(i);
    for (auto& q : sun_) if (q.live.h) d_->destroyImage(q.live);
    world_.destroy();
    for (auto& t : tex_) d_->destroyImage(t.second);
    tex_.clear();
    d_->destroyImage(noise_);
    auto kill = [&](Mesh& m) { d_->destroyBuffer(m.v), d_->destroyBuffer(m.i); };
    for (int l = 0; l < 2; l++) kill(body_[l]), kill(sleeve_[l]), kill(arm_[l]);
    kill(propBuf_);
}
