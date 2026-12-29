#include "render/renderer.h"

#include <cstring>
#include <functional>
#include <sstream>

#include "render/shaders.h"

using namespace gfx;

static const VkFormat HDR = VK_FORMAT_B10G11R11_UFLOAT_PACK32, DEP = VK_FORMAT_D32_SFLOAT;
static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT;
static const char* SCENES[3] = {"factory", "pit", "home"};
static const VkFormat FILM = VK_FORMAT_R16G16B16A16_SFLOAT;
static const VkImageUsageFlags FILM_USE =
    VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
constexpr uint32_t FACE_ATLAS = 2048;
constexpr uint32_t TILE_W = 192, TILE_H = 176, TILES_X = 10, TILES_Y = 10;

// A graphics driver may refuse a program or even crash while translating it. Every program therefore has simpler versions, and
// the one that works is remembered from the first start on. A line that begins with "?" was being tried when the game ended.
static constexpr int LAST_STEP = 3;            // 0 full, 1 lite, 2 lite without the driver's optimiser, 3 left out

void Renderer::readSteps() {
    uint64_t k = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { k = (k ^ v) * 1099511628211ull; };
    mix(d_->props.driverVersion), mix(d_->props.deviceID), mix(d_->props.vendorID);
    for (const char* n : {"body.vert", "body.frag", "wound.frag", "sleeve.frag", "arm.vert", "arm.frag", "face.frag", "film.frag", "plate.frag", "prop.frag", "post.frag"}) {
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
    for (step = std::max(step, std::min(steps_["pictures"], 1)); step < LAST_STEP; step++) {
        if (!known || step) writeSteps(name);
        auto code = [&](const char* n) { return shaderCode((step ? std::string("lite/") + n : std::string(n)).c_str()); };
        auto v = code(vs);
        p.vs = v.first, p.vsBytes = v.second;
        if (fs) {
            auto f = code(fs);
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
int Renderer::mesh(const char* name) const {
    for (size_t i = 0; i < props_.size(); i++)
        if (props_[i].name == name) return int(i);
    logf("no mesh %s", name);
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
    dev.immediate([&](VkCommandBuffer c) {
        for (Image* i : {&bodyFilm_[0], &bodyFilm_[1]}) {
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

void Renderer::loadScene(int idx) {
    ScenePlates& s = scenes_[idx];
    if (s.loaded) return;
    s.name = SCENES[idx];
    Bytes t = readAsset((s.name + ".scene").c_str());
    std::istringstream in(std::string(t.begin(), t.end()));
    std::string line, k;
    auto group = [](const std::string& g) { return g == "key" ? 0 : g == "env" ? 1 : 2; };
    auto v3 = [](std::istringstream& l) {
        vec3 v;
        l >> v.x >> v.y >> v.z;
        return v;
    };
    while (std::getline(in, line)) {
        std::istringstream l(line);
        l >> k;
        std::string n, g;
        if (k == "plate") {
            l >> n;
            vec3 p = v3(l), r = v3(l), u = v3(l), f = v3(l);
            float tx, as;
            l >> tx >> as;
            s.eye = p;
            s.vp[s.plates] = projection(tx, as, 0.01f) * viewMatrix(p, r, u, f);
            std::string v = "_v" + std::to_string(s.plates + 1);
            const char* suf[4] = {"_a0", "_a0", "_a1", "_a1"};
            for (int q = 0; q < 4; q++) s.img[s.plates][q] = loadKtex(*d_, readAsset((s.name + suf[q] + v + (q & 1 ? "_lg" : "") + ".ktex").c_str()));
            s.plates++;
        } else if (k == "wide") {
            const char* suf[4] = {"_a0_wide", "_a0_wide_lg", "_a1_wide", "_a1_wide_lg"};
            for (int q = 0; q < 4; q++) s.wide[q] = loadKtex(*d_, readAsset((s.name + suf[q] + ".ktex").c_str()));
        } else if (k == "pano") {
            s.around = true, s.panoAt = s.eye = v3(l);
            s.pano = loadKtex(*d_, readAsset((s.name + "_pano.ktex").c_str())), s.panoLg = loadKtex(*d_, readAsset((s.name + "_pano_lg.ktex").c_str()));
        } else if (k == "desk") {
            l >> s.desk.x >> s.desk.y >> s.desk.z;
            s.deskT = loadKtex(*d_, readAsset((s.name + "_desk.ktex").c_str())), s.deskLg = loadKtex(*d_, readAsset((s.name + "_desk_lg.ktex").c_str()));
        } else if (k == "rect") {
            l >> n >> g;
            RectLightGpu r{};
            r.p = v3(l), r.ux = v3(l), r.uy = v3(l), r.n = v3(l), r.rad = v3(l);
            r.hx = length(r.ux), r.hy = length(r.uy);
            s.rects.push_back(r), s.rectGroup.push_back(group(g));
        } else if (k == "point") {
            l >> n >> g;
            vec3 p = v3(l);
            float rad;
            l >> rad;
            s.ptPos.push_back({p, rad}), s.ptCol.push_back({v3(l), 0}), s.ptGroup.push_back(group(g));
        } else if (k == "probe") {
            ScenePlates::Probe p;
            l >> p.name;
            p.pos = v3(l);
            p.cube = loadKtex(*d_, readAsset(("env_" + p.name + ".ktex").c_str()));
            s.probes.push_back(p);
        } else if (k == "sh") {
            l >> g;
            for (float& x : s.probes.back().sh[group(g)]) l >> x;
        } else if (k == "filmsize") {
            l >> s.filmW >> s.filmH;
        } else if (k == "film") {
            // film origin  u w  v h  thickness  texel rect  gravity(u,v)  sink(u,v; -9 none)
            FilmPatchGpu f{};
            ScenePlates::Flow w;
            f.o = v3(l), f.u = v3(l);
            l >> f.w;
            f.v = v3(l);
            l >> f.h >> f.thick >> f.rect.x >> f.rect.y >> f.rect.z >> f.rect.w >> w.g.x >> w.g.y >> w.sink.x >> w.sink.y;
            s.film.push_back(f), s.flow.push_back(w);
        }
    }
    makeSceneFilm(idx);
    Bytes px = readAsset((s.name + ".kprx").c_str());
    uint32_t h[3];
    memcpy(h, px.data(), 12);
    std::vector<vec3> pv(h[1]);
    std::vector<uint32_t> pi(h[2]);
    memcpy(static_cast<void*>(pv.data()), px.data() + 12, h[1] * 12);
    memcpy(pi.data(), px.data() + 12 + h[1] * 12, h[2] * 4);
    // everything beyond the modelled surroundings: a distant box that still receives the plates
    for (int i = 0; i < 8; i++) pv.push_back(s.eye + vec3{i & 1 ? 40.f : -40.f, i & 2 ? 40.f : -40.f, i & 4 ? 40.f : -40.f});
    for (int q : {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6}) pi.push_back(h[1] + uint32_t(q));
    s.proxy.v = d_->buffer(pv.size() * 12, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    s.proxy.i = d_->buffer(pi.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, false);
    d_->uploadBuffer(s.proxy.v, pv.data(), pv.size() * 12);
    d_->uploadBuffer(s.proxy.i, pi.data(), pi.size() * 4);
    s.proxy.count = uint32_t(pi.size());
    s.loaded = true;
    logf("scene %s: %d plates, %zu lights, %zu probes, %u triangles", s.name.c_str(), s.plates, s.rects.size(), s.probes.size(), s.proxy.count / 3);
}

void Renderer::makeSceneFilm(int idx) {
    ScenePlates& s = scenes_[idx];
    if (s.film.empty()) return;
    for (auto& i : film_[idx]) i = d_->image({s.filmW, s.filmH, FILM, FILM_USE});
    resetFilm(idx, s.dust);
}

void Renderer::resetFilm(int idx, float age) {
    ScenePlates& s = scenes_[idx];
    s.dust = age;                      // a place not seen yet starts like this
    if (s.film.empty()) return;
    d_->waitIdle();
    d_->immediate([&](VkCommandBuffer c) {
        for (auto& i : film_[idx]) {
            toColor(c, i);
            VkClearValue v{};
            v.color = {{0, 0, 0, age}};
            { auto p = beginPass(c, i.w, i.hgt, {{&i, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, v}}); }
            toRead(c, i);
        }
    });
}

static float unhalf(uint16_t h) {
    int e = (h >> 10) & 31, m = h & 1023;
    float f = e == 0 ? std::ldexp(float(m), -24) : std::ldexp(float(m + 1024), e - 25);
    return h & 0x8000 ? -f : f;
}
static const float FILM_SCALE[4] = {1.f, 1.f, 1.5f, 2.f};

Bytes Renderer::saveFilm(int idx) {
    ScenePlates& s = scenes_[idx];
    if (!s.loaded || s.film.empty()) return {};
    d_->waitIdle();
    Bytes raw = d_->readImage(film_[idx][0], 8), o(raw.size() / 2);
    const auto* h = reinterpret_cast<const uint16_t*>(raw.data());
    for (size_t i = 0; i < o.size(); i++) o[i] = uint8_t(sat(std::sqrt(std::max(unhalf(h[i]), 0.f) / FILM_SCALE[i & 3])) * 255.f + 0.5f);
    return o;
}

void Renderer::restoreFilm(int idx, const Bytes& b) {
    loadScene(idx);
    ScenePlates& s = scenes_[idx];
    if (s.film.empty() || b.size() != size_t(s.filmW) * s.filmH * 4) return;
    std::vector<uint16_t> h(b.size());
    for (size_t i = 0; i < b.size(); i++) h[i] = half(sq(float(b[i]) / 255.f) * FILM_SCALE[i & 3]);
    VkBufferImageCopy r{};
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    r.imageExtent = {s.filmW, s.filmH, 1};
    d_->waitIdle();
    d_->uploadImage(film_[idx][0], h.data(), h.size() * 2, {r});
}

// Liquids: new splashes and wiping first, then one flow step on every tile that is still wet.
void Renderer::drawFilm(VkCommandBuffer c, const SceneView& s, VkDeviceAddress frame) {
    ScenePlates& sc = scenes_[s.scene];
    struct SplatGpu { vec4 rect, q, amt; float rot; int32_t kind; float seed, asp; };
    static_assert(sizeof(SplatGpu) == 64);
    std::vector<SplatGpu> add[2], mul[2];
    for (const Splat& x : s.splats) {
        SplatGpu g{};
        int b = x.tile >= 0 ? 0 : 1;
        if (b == 0) {
            g.rect = {float(uint32_t(x.tile) % TILES_X) / TILES_X, float(uint32_t(x.tile) / TILES_X) / TILES_Y, 1.f / TILES_X, 1.f / TILES_Y};
            g.asp = 96.f / 88.f;
        } else {
            if (x.patch < 0 || size_t(x.patch) >= sc.film.size()) continue;
            const auto& f = sc.film[size_t(x.patch)];
            g.rect = {f.rect.x / float(sc.filmW), f.rect.y / float(sc.filmH), f.rect.z / float(sc.filmW), f.rect.w / float(sc.filmH)};
            g.asp = f.w / f.h;
        }
        g.q = {x.uv.x, x.uv.y, x.size.x, x.size.y};
        g.amt = x.amount, g.rot = x.rot, g.kind = x.kind, g.seed = x.seed;
        (x.kind == 8 ? mul : add)[b].push_back(g);
    }
    auto pc = [&](const void* p, uint32_t n) { vkCmdPushConstants(c, d_->layout, VK_SHADER_STAGE_ALL, 0, n, p); };
    Image* img[2] = {&bodyFilm_[0], sc.film.empty() ? nullptr : &film_[s.scene][0]};
    for (int b = 0; b < 2; b++) {
        if (!img[b] || (add[b].empty() && mul[b].empty() && (b || s.clearTiles.empty()))) continue;
        toColor(c, *img[b], false);
        {
            auto p = beginPass(c, img[b]->w, img[b]->hgt, {{img[b], VK_ATTACHMENT_LOAD_OP_LOAD}});
            if (!b)
                for (int t : s.clearTiles) {
                    VkClearAttachment a{VK_IMAGE_ASPECT_COLOR_BIT, 0, {}};
                    VkClearRect r{{{int32_t(uint32_t(t) % TILES_X * TILE_W), int32_t(uint32_t(t) / TILES_X * TILE_H)}, {TILE_W, TILE_H}}, 0, 1};
                    vkCmdClearAttachments(c, 1, &a, 1, &r);
                }
            for (int m = 0; m < 2; m++) {
                const auto& v = m ? mul[b] : add[b];
                if (v.empty()) continue;
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, m ? pWipe_ : pSplat_);
                VkDeviceAddress k[2] = {frame, d_->push(v.data(), v.size() * sizeof(SplatGpu))};
                pc(k, sizeof k);
                vkCmdDraw(c, 4, uint32_t(v.size()), 0, 0);
            }
        }
        toRead(c, *img[b]);
    }
    filmAcc_ = std::min(filmAcc_ + double(s.filmDt), 1.0 / 20);
    if (filmAcc_ < 1.0 / 75) return;
    float dt = float(filmAcc_);
    filmAcc_ = 0;
    for (int b = 0; b < 2; b++) {
        if (!img[b] || (b ? !s.sceneFlow : s.tileFlow.empty())) continue;
        Image& src = *img[b];
        Image& tmp = b ? film_[s.scene][1] : bodyFilm_[1];
        std::vector<VkImageCopy> rg;
        toColor(c, tmp);
        {
            auto p = beginPass(c, tmp.w, tmp.hgt, {{&tmp}});
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFilm_);
            struct K { VkDeviceAddress f; uint32_t src; int32_t mode; vec4 rect; vec2 g, sink; float dt, dry, seed, pad; vec3 lg; } k{};
            k.f = frame, k.src = src.id, k.mode = b, k.dt = dt, k.dry = s.dryRate;
            size_t n = b ? sc.film.size() : s.tileFlow.size();
            for (size_t i = 0; i < n; i++) {
                VkOffset3D o;
                VkExtent3D e;
                if (b) {
                    vec4 r = sc.film[i].rect;
                    o = {int32_t(r.x), int32_t(r.y), 0}, e = {uint32_t(r.z), uint32_t(r.w), 1};
                    k.g = sc.flow[i].g, k.sink = sc.flow[i].sink, k.seed = float(i), k.pad = sc.film[i].w * 1000 / r.z;
                } else {
                    uint32_t t = uint32_t(s.tileFlow[i].tile);
                    o = {int32_t(t % TILES_X * TILE_W), int32_t(t / TILES_X * TILE_H), 0}, e = {TILE_W, TILE_H, 1};
                    k.lg = s.tileFlow[i].down, k.seed = s.tileFlow[i].seed, k.pad = 0.5f;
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

void Renderer::planPipelines(VkFormat out) {
    auto add = [&](VkPipeline& to, const char* vs, const char* fs, const PipeDesc& d) { todo_.push_back([this, &to, vs, fs, d] { to = pipe(vs, fs, d); }); };
    PipeDesc m;
    m.color = {HDR};
    m.depth = DEP;
    m.samples = MS;
    m.depthTest = m.depthWrite = true;
    add(pPlate_, "plate.vert", "plate.frag", m);
    add(pHome_, "plate.vert", "home.frag", m);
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
    add(pPre_, "plate.vert", "pre.frag", p);
    PipeDesc q;
    q.color = {VK_FORMAT_R8G8_UNORM};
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
    b.blend = {Blend::Add};
    add(pBloomU_, "full.vert", "bloom.frag", b);
    PipeDesc df;
    df.color = {VK_FORMAT_R16G16B16A16_SFLOAT};
    add(pDof_, "full.vert", "dof.frag", df);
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
    if (done_ >= todo_.size()) return true;
    todo_[done_++]();
    if (done_ < todo_.size()) return false;
    writeSteps("pictures");
    return true;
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
        bar(-0.16f, -0.16f + 0.32f * float(done_) / float(std::max<size_t>(1, todo_.size())), 0.55f);
    }
    barrier(c, out, d_->swap ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, d_->swap ? VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            d_->swap ? 0 : VK_ACCESS_2_MEMORY_READ_BIT);
}

void Renderer::resize(uint32_t w, uint32_t h) {
    if (w == w_ && h == h_) return;
    d_->waitIdle();
    for (Image* i : {&colorMs_, &depthMs_, &color_, &depth_, &preN_, &preD_, &occ_, &dof_}) d_->destroyImage(*i);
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
    occ_ = d_->image({hw, hh, VK_FORMAT_R8G8_UNORM, CA | SA});
    dof_ = d_->image({hw, hh, VK_FORMAT_R16G16B16A16_SFLOAT, CA | SA});
    for (int i = 0; i < 6; i++) {
        hw = std::max(1u, w >> (i + 1)), hh = std::max(1u, h >> (i + 1));
        bloom_[i] = d_->image({hw, hh, HDR, CA | SA});
    }
    logf("render size %ux%u", w, h);
}

void Renderer::draw(const SceneView& s, VkImageView target, VkImage targetImage, VkExtent2D ext, const float rot[4], VkFormat fmt) {
    while (!prepare(fmt)) {}
    loadScene(s.scene);
    ScenePlates& sc = scenes_[s.scene];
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
    F->nPlate = sc.plates;
    for (int i = 0; i < sc.plates; i++) {
        F->plateVP[i] = sc.vp[i];
        F->plateTex[i] = {sc.img[i][0].id, sc.img[i][1].id, sc.img[i][2].id, sc.img[i][3].id};
    }
    F->gain = s.gain, F->exposure = s.exposure;
    const float g[3] = {s.gain.x, s.gain.y, s.gain.z};
    for (size_t i = 0; i < sc.rects.size() && F->nRect < 6; i++) {
        RectLightGpu r = sc.rects[i];
        r.rad = r.rad * g[sc.rectGroup[i]];
        r.key = sc.rectGroup[i] == 0 ? 1.f : 0.f;
        F->rect[F->nRect++] = r;
    }
    for (size_t i = 0; i < sc.ptPos.size() && F->nPoint < 4; i++) {
        F->ptPos[F->nPoint] = sc.ptPos[i];
        F->ptCol[F->nPoint++] = {sc.ptCol[i].xyz() * g[sc.ptGroup[i]], 0};
    }
    if (s.lamp.w > 0) {
        int k = std::min(F->nPoint, 3);
        F->ptPos[k] = {s.lamp.x, s.lamp.y, s.lamp.z, 0.05f}, F->ptCol[k] = vec4{1.0f, 0.95f, 0.88f, 0} * s.lamp.w, F->nPoint = k + 1;
    }
    // Nearest light probe to what the player is looking at, blended by inverse distance for the diffuse part.
    float wsum = 0;
    int best = 0;
    float bd = 1e9f;
    for (size_t i = 0; i < sc.probes.size(); i++) {
        float d2 = len2(sc.probes[i].pos - s.focusPoint) + 1e-4f, w = 1.f / (d2 * d2);
        if (d2 < bd) bd = d2, best = int(i);
        wsum += w;
        for (int k = 0; k < 9; k++)
            for (int q = 0; q < 3; q++) {
                vec3 v{sc.probes[i].sh[q][k * 3], sc.probes[i].sh[q][k * 3 + 1], sc.probes[i].sh[q][k * 3 + 2]};
                v = v * (g[q] * w);
                F->sh[k] = {F->sh[k].xyz() + v, 0};
            }
    }
    for (auto& k : F->sh) k = {k.xyz() / std::max(wsum, 1e-9f), 0};
    if (!sc.probes.empty()) F->envCube = sc.probes[size_t(best)].cube.id;
    F->envGain = 0.25f * s.gain.x + 0.5f * s.gain.y + 0.25f * s.gain.z;
    F->occTex = occ_.id;
    F->faceA = faceA_.id, F->faceB = faceB_.id;
    F->bodyFilm = bodyFilm_[0].id;
    F->nFilm = int32_t(std::min<size_t>(sc.film.size(), sc.around && s.beside == 0 ? 5 : 7));
    if (s.unstained) F->nFilm = 0;
    for (int i = 0; i < int(std::min<size_t>(sc.film.size(), 8)); i++) {
        F->film[i] = sc.film[size_t(i)];
        vec4& r = F->film[i].rect;
        r = {r.x / float(sc.filmW), r.y / float(sc.filmH), r.z / float(sc.filmW), r.w / float(sc.filmH)};
        if (sc.around && i < 4) F->film[i].o += s.shove;
        if (sc.around && (i == 5 || i == 6)) F->film[i].o.x += s.beside;
    }
    F->filmTex = sc.film.empty() ? 0 : film_[s.scene][0].id;
    F->miscTex = miscTex_;
    F->wideTex = {sc.wide[0].id, sc.wide[1].id, sc.wide[2].id, sc.wide[3].id}, F->wideAt = sc.eye;
    if (sc.around) {
        F->plateTex[0] = {sc.pano.id, sc.panoLg.id, sc.deskT.id, sc.deskLg.id};
        F->plateVP[0].m[0] = sc.panoAt.x, F->plateVP[0].m[1] = sc.panoAt.y, F->plateVP[0].m[2] = sc.panoAt.z;
        F->plateVP[0].m[4] = sc.desk.x, F->plateVP[0].m[5] = sc.desk.y, F->plateVP[0].m[6] = sc.desk.z;
    }
    F->detailTex = texture("detail"), F->wearTex = texture("wear");
    F->sleeveTex = texture("sleeves");
    F->age = s.age, F->fear = s.fear;
    F->focus = {s.focus, s.aperture, s.vignette, s.grain};
    F->haze = s.haze;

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
    struct FaceTile { uint32_t idx; vec4 rect; };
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
            // texels ~ 1.25 per pixel, in powers of two
            float want = vis[k].px * 1.25f;
            float tw = want > 620 && k == 0 ? 1024.f : want > 300 ? 512.f : want > 130 ? 256.f : 128.f;      // only one can be that close and sharp
            float th = std::floor(tw * 28.f / 30.f);
            if (sx + tw > FACE_ATLAS) sx = 0, sy += rowH, rowH = 0;
            while (tw > 64 && sy + th > FACE_ATLAS) tw *= 0.5f, th = std::floor(tw * 28.f / 30.f);
            if (sy + th <= FACE_ATLAS) {
                e.faceRect = {sx / FACE_ATLAS, sy / FACE_ATLAS, tw / FACE_ATLAS, th / FACE_ATLAS};
                e.faceTexel = 1.f / FACE_ATLAS;
                tiles.push_back({uint32_t(k), e.faceRect});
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

    drawFilm(c, s, fa);
    d_->timestamp("film");
    if (s.filmOnly) return;

    // ---- faces
    toColor(c, faceA_, false), toColor(c, faceB_, false);
    if (!tiles.empty()) {
        auto p = beginPass(c, FACE_ATLAS, FACE_ATLAS, {{&faceA_, VK_ATTACHMENT_LOAD_OP_DONT_CARE}, {&faceB_, VK_ATTACHMENT_LOAD_OP_DONT_CARE}});
        bind(pFace_);
        for (auto& t : tiles) {
            struct { VkDeviceAddress f, r; vec4 rect; uint32_t idx, pad; } k{fa, faceAddr, t.rect, t.idx, 0};
            pc(&k, sizeof k);
            vkCmdDraw(c, 4, 1, 0, 0);
        }
    }
    toRead(c, faceA_), toRead(c, faceB_);
    d_->timestamp("faces");

    // ---- half-resolution shadows and occlusion on the plate
    toColor(c, preN_), toDepth(c, preD_);
    {
        auto p = beginPass(c, preN_.w, preN_.hgt, {{&preN_, VK_ATTACHMENT_LOAD_OP_CLEAR}}, {&preD_, VK_ATTACHMENT_LOAD_OP_CLEAR});
        bind(pPre_);
        VkDeviceAddress k[2] = {fa, sc.proxy.v.addr};
        pc(k, sizeof k);
        bindIndex(c, sc.proxy);
        vkCmdDrawIndexed(c, sc.proxy.count, 1, 0, 0, 0);
    }
    toRead(c, preN_), toRead(c, preD_);
    toColor(c, occ_);
    {
        VkClearValue one{};
        one.color = {{1, 1, 1, 1}};
        auto p = beginPass(c, occ_.w, occ_.hgt, {{&occ_, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, one}});
        if (nb) {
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
        drawSet(pBody_, body_, bodyHi, bodyLo);
        drawSet(pWound_, body_, woundHi, woundLo);
        drawSet(pSleeve_, sleeve_, sleeveHi, sleeveLo);
        drawProps(pProp_, solid);
        if (!ag.empty()) {
            bind(pArm_);
            int l = ag.size() > 24 ? 1 : 0;
            bindIndex(c, arm_[l]);
            struct { VkDeviceAddress f, a, v, b; uint32_t first, pad; } k{fa, aa, arm_[l].v.addr, ba, 0, 0};
            pc(&k, sizeof k);
            vkCmdDrawIndexed(c, arm_[l].count, uint32_t(ag.size()), 0, 0, 0);
        }
        if (!s.strands.empty()) {
            bind(pDrop_);
            VkDeviceAddress k[2] = {fa, d_->push(s.strands.data(), s.strands.size() * sizeof(Strand))};
            pc(k, sizeof k);
            vkCmdDraw(c, 4, uint32_t(s.strands.size()), 0, 0);
        }
        // the plate last: most of its pixels are then rejected early where something stands in front
        bind(sc.around ? pHome_ : pPlate_);
        VkDeviceAddress k[2] = {fa, sc.proxy.v.addr};
        pc(k, sizeof k);
        bindIndex(c, sc.proxy);
        vkCmdDrawIndexed(c, sc.proxy.count, 1, 0, 0, 0);
        drawProps(pGlass_, clear);
        if (!s.puffs.empty()) {
            bind(pPuff_);
            VkDeviceAddress q[2] = {fa, d_->push(s.puffs.data(), s.puffs.size() * sizeof(Strand))};
            pc(q, sizeof q);
            vkCmdDraw(c, 4, uint32_t(s.puffs.size()), 0, 0);
        }
    }
    toRead(c, color_), toRead(c, depth_);
    d_->timestamp("main");

    // ---- bloom
    for (int i = 0; i < 6; i++) {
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
    for (int i = 4; i >= 0; i--) {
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
    bool useDof = s.aperture > 0.0005f;
    toColor(c, dof_);
    if (useDof) {
        auto p = beginPass(c, dof_.w, dof_.hgt, {{&dof_}});
        bind(pDof_);
        struct { VkDeviceAddress f; uint32_t src, depth; vec2 t; float maxR, pad; } k{fa, color_.id, depth_.id, {1.f / float(w_), 1.f / float(h_)}, 0.013f * float(w_), 0};
        pc(&k, sizeof k);
        vkCmdDraw(c, 3, 1, 0, 0);
    }
    toRead(c, dof_);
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
        struct { VkDeviceAddress f; uint32_t src, bloom, dof, pad; vec4 fade; float amt, useDof; vec2 pad2; vec4 rot; } k{
            fa, color_.id, bloom_[0].id, dof_.id, 0, s.fade, s.bloom, useDof ? 1.f : 0.f, {}, {rot[0], rot[1], rot[2], rot[3]}};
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
    for (Image* i : {&colorMs_, &depthMs_, &color_, &depth_, &preN_, &preD_, &occ_, &dof_, &faceA_, &faceB_, &bodyFilm_[0], &bodyFilm_[1]}) d_->destroyImage(*i);
    for (auto& i : bloom_) d_->destroyImage(i);
    for (auto& f : film_)
        for (auto& i : f) d_->destroyImage(i);
    for (auto& t : tex_) d_->destroyImage(t.second);
    tex_.clear();
    d_->destroyImage(noise_);
    auto kill = [&](Mesh& m) { d_->destroyBuffer(m.v), d_->destroyBuffer(m.i); };
    for (int l = 0; l < 2; l++) kill(body_[l]), kill(sleeve_[l]), kill(arm_[l]);
    kill(propBuf_);
    for (auto& s : scenes_) {
        for (auto& a : s.img)
            for (auto& i : a) d_->destroyImage(i);
        for (auto& p : s.probes) d_->destroyImage(p.cube);
        for (Image* i : {&s.pano, &s.panoLg, &s.deskT, &s.deskLg, &s.wide[0], &s.wide[1], &s.wide[2], &s.wide[3]}) d_->destroyImage(*i);
        kill(s.proxy);
    }
}
