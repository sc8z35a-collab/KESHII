#include "render/world.h"

#include <algorithm>
#include <cstring>
#include <sstream>

#include "render/renderer.h"

using namespace gfx;
namespace world {
static const char* NAMES[SECTORS] = {"flat", "town", "plant", "outer"};
struct Head { char tag[4]; uint32_t version, nV, nI, nC, nM, nS, nL, nP, nT, pad[2]; };
struct Loaded { Place p; Bytes raw; Head h{}; size_t at[4] = {}; bool there = false; };      // raw: vertices, indices, materials until the graphics chip has them
static Loaded s_all[SECTORS];

static Loaded& get(Sector s) {
    Loaded& l = s_all[s];
    if (l.there) return l;
    l.there = true;
    l.raw = readAsset((std::string(NAMES[s]) + ".kwld").c_str());
    if (l.raw.size() < sizeof(Head)) { l.raw.clear(), l.p.lo = l.p.hi = {}; return l; }       // a rehearsal without scenery
    memcpy(&l.h, l.raw.data(), sizeof(Head));
    const Head& h = l.h;
    if (memcmp(h.tag, "KWLD", 4) || h.version != 3) fatal("%s is not of this version", NAMES[s]);
    size_t o = sizeof(Head);
    l.at[0] = o, o += size_t(h.nV) * 32, l.at[1] = o, o += size_t(h.nI) * 4;
    auto take = [&](auto& v, size_t n) { v.resize(n), memcpy(static_cast<void*>(v.data()), l.raw.data() + o, n * sizeof v[0]), o += n * sizeof v[0]; };
    take(l.p.chunks, h.nC);
    l.at[2] = o, o += size_t(h.nM) * 128;
    take(l.p.solids, h.nS), take(l.p.lights, h.nL), take(l.p.probes, h.nP);
    for (uint32_t i = 0; i < h.nT; i++, o += 24) l.p.parts.push_back(reinterpret_cast<const char*>(l.raw.data() + o));
    l.p.lo = vec3{1e9f, 1e9f, 1e9f}, l.p.hi = l.p.lo * -1.f;
    for (const Chunk& c : l.p.chunks) l.p.lo = vmin(l.p.lo, c.lo), l.p.hi = vmax(l.p.hi, c.hi);
    l.p.sh.resize(l.p.probes.size());
    if (s == FLAT) {                                       // the lid of the kitchen cupboards lies in the very plane of the worktop, and over the sink: away with it
        uint32_t* ix = reinterpret_cast<uint32_t*>(l.raw.data() + l.at[1]);
        auto corner = [&](uint32_t i) { vec3 p; memcpy(&p, l.raw.data() + l.at[0] + size_t(i) * 32, 12); return std::fabs(p.y - 0.005f) < 0.0004f && std::min(std::fabs(p.x - 2.018f), std::fabs(p.x + 0.298f)) < 0.0015f && std::min(std::fabs(p.z + 2.598f), std::fabs(p.z + 2.042f)) < 0.0015f; };
        for (size_t t = 0; t + 2 < l.h.nI; t += 3) if (corner(ix[t]) && corner(ix[t + 1]) && corner(ix[t + 2])) ix[t + 1] = ix[t + 2] = ix[t];
        // what was under it has never seen the light: the basin takes that of the worktop before it
        uint8_t* vs = l.raw.data() + l.at[0];
        auto at = [&](uint32_t i) { vec3 p; memcpy(&p, vs + size_t(i) * 32, 12); return p; };
        uint32_t lit = 0;
        for (size_t t = 0; t + 2 < l.h.nI && !lit; t += 3) {
            float sx = 0, sz = 0;
            uint32_t u = 0, w = 0;
            bool rim = true;
            for (int k = 0; k < 3; k++) { const vec3 p = at(ix[t + size_t(k)]); uint16_t q[2]; memcpy(q, vs + size_t(ix[t + size_t(k)]) * 32 + 24, 4), sx += p.x, sz += p.z, u += q[0], w += q[1], rim = rim && std::fabs(p.y - 0.005f) < 0.0004f && p.x > 0.35f && p.x < 0.93f && p.z > -2.11f && p.z < -1.98f; }
            if (rim && sz / 3 > -2.08f && sx / 3 > 0.4f && ix[t] != ix[t + 1]) lit = u / 3 | (w / 3) << 16;
        }
        if (lit) for (uint32_t i = 0; i < l.h.nV; i++) if (const vec3 p = at(i); p.x > 0.355f && p.x < 0.925f && p.y > -0.19f && p.y < 0.0045f && p.z > -2.485f && p.z < -2.095f) memcpy(vs + size_t(i) * 32 + 24, &lit, 4);
    }
    if (s == FLAT) for (size_t i = 0; i < l.p.solids.size(); i++) {      // the kitchen has a sink let into it: hollow there, down to its floor
        const Solid k = l.p.solids[i];
        const vec3 lo{0.36f, -0.185f, -2.48f}, hi{0.92f, 0.005f, -2.10f};
        if (length(k.c - vec3{0.86f, -0.37f, -2.32f}) > 0.02f || k.h.x < 1) continue;
        const vec3 a{k.c.x - 1.16f, k.c.y - 0.375f, k.c.z - 0.28f}, b{k.c.x + 1.16f, k.c.y + 0.375f, k.c.z + 0.28f};
        auto box = [&](vec3 p, vec3 q) { return Solid{(p + q) * 0.5f, {}, (q - p) * 0.5f, k.kind}; };
        l.p.solids[i] = box(a, {lo.x, b.y, b.z});
        l.p.solids.push_back(box({hi.x, a.y, a.z}, b)), l.p.solids.push_back(box({lo.x, a.y, a.z}, {hi.x, b.y, lo.z})), l.p.solids.push_back(box({lo.x, a.y, hi.z}, {hi.x, b.y, b.z}));
        l.p.solids.push_back(box({lo.x, a.y, lo.z}, {hi.x, lo.y, hi.z}));
        break;
    }
    if (const Bytes up = readAsset((std::string(NAMES[s]) + ".lift").c_str()); !up.empty())      // two materials in one plane flicker: the smaller lies a little higher (tools/world/seams.py)
        for (size_t i = 0; i + 16 <= up.size(); i += 16) {
            uint32_t k;
            vec3 by, p;
            memcpy(&k, up.data() + i, 4), memcpy(&by, up.data() + i + 4, 12);
            if (k >= l.h.nV) break;
            uint8_t* at = l.raw.data() + l.at[0] + size_t(k) * 32;
            memcpy(&p, at, 12), p += by, memcpy(at, &p, 12);
        }
    if (s == TOWN) {                                       // the small things out there that the builder gave no walls (tools/world/solid_check.py)
        const Bytes more = readAsset("town.hard");
        const size_t n = more.size() / sizeof(Solid), was = l.p.solids.size();
        l.p.solids.resize(was + n);
        if (n) memcpy(static_cast<void*>(l.p.solids.data() + was), more.data(), n * sizeof(Solid));
    }
    Bytes t = readAsset((std::string(NAMES[s]) + ".light").c_str());
    std::istringstream in(std::string(t.begin(), t.end()));
    std::string line, k, g;
    while (std::getline(in, line)) {
        std::istringstream q(line);
        q >> k;
        if (k == "top") q >> l.p.top[0] >> l.p.top[1] >> l.p.top[2];
        else if (k == "sh") {
            size_t i;
            q >> i >> g;
            if (i < l.p.sh.size()) for (float& x : l.p.sh[i].c[g == "key" ? 0 : g == "env" ? 1 : 2]) q >> x;
        }
    }
    return l;
}
const Place& place(Sector s) { return get(s).p; }
int probeAt(Sector s, vec3 at) {
    const Place& p = place(s);
    int best = 0;
    float bd = 1e18f;
    for (size_t i = 0; i < p.probes.size(); i++) {
        const Probe& q = p.probes[i];
        const vec3 out = vmax(vmax(q.lo - at, at - q.hi), vec3{});
        const float d = len2(out) * 400 + len2(at - q.at);                // inside a room its own probe counts
        if (d < bd) bd = d, best = int(i);
    }
    return best;
}
}  // namespace world
using namespace world;

struct ProbeGpu { vec4 sh[4]; vec3 at; float gl; vec3 lo; float gs; vec3 hi; uint32_t boxed; uint32_t cubeL, cubeS; float mean, pad; vec3 colL; float p1; vec3 colS; float p2; };
static_assert(sizeof(ProbeGpu) == 64 + 48 + 16 + 32);
struct ChunkGpu { uint32_t probe, part; };
struct SectorGpu { vec4 gain[3]; vec3 shift; float age; uint32_t lma, lmb, pad[2]; };
static_assert(sizeof(SectorGpu) == 48 + 16 + 16);

void WorldDraw::init(Device& d) { d_ = &d; }

// Slices: geometry of the sectors, their light, then textures by eights, then skies.
bool WorldDraw::load() {
    if (!total_) {
        for (int s = 0; s < SECTORS; s++) {
            const Loaded& l = get(Sector(s));
            if (l.p.chunks.empty()) fatal("no %s", NAMES[s]);
            for (uint32_t i = 0; i < l.h.nM; i++) {
                int32_t t[3];
                memcpy(t, l.raw.data() + l.at[2] + i * 128 + 80, 12);
                nTex_ = std::max({nTex_, t[0] + 1, t[1] + 1, t[2] + 1});
                for (int32_t q : t) if (q >= 0) wanted_.insert(q);
            }
        }
        const living::Read& l = living::read();
        for (uint32_t i = 0; i < l.h.nM; i++) {
            int32_t t[3];
            memcpy(t, l.raw.data() + l.at[2] + i * 128 + 80, 12);
            nTex_ = std::max({nTex_, t[0] + 1, t[1] + 1, t[2] + 1});
            for (int32_t q : t) if (q >= 0) wanted_.insert(q);
        }
        tex_.resize(size_t(nTex_));
        total_ = SECTORS * 2 + size_t(nTex_ + 7) / 8 + 13;
    }
    if (done_ >= total_) return true;
    size_t k = done_++;
    if (k < SECTORS) {
        Loaded& l = get(Sector(k));
        Gpu& g = s_[k];
        g.v = d_->buffer(size_t(l.h.nV) * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false), d_->uploadBuffer(g.v, l.raw.data() + l.at[0], size_t(l.h.nV) * 32);
        g.i = d_->buffer(size_t(l.h.nI) * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, false), d_->uploadBuffer(g.i, l.raw.data() + l.at[1], size_t(l.h.nI) * 4);
        std::vector<ChunkGpu> c;
        for (const Chunk& q : l.p.chunks) c.push_back({q.probe, q.part});
        g.c = d_->buffer(c.size() * sizeof(ChunkGpu), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false), d_->uploadBuffer(g.c, c.data(), c.size() * sizeof(ChunkGpu));
        return false;
    }
    if ((k -= SECTORS) < SECTORS) {
        Loaded& l = get(Sector(k));
        Gpu& g = s_[k];
        const std::string n = NAMES[k];
        g.lma = loadKtex(*d_, readAsset((n + "_lma.ktex").c_str())), g.lmb = loadKtex(*d_, readAsset((n + "_lmb.ktex").c_str()));
        for (size_t i = 0; i < l.p.probes.size(); i++)
            for (const char* q : {"_l", "_s"}) g.cube.push_back(loadKtex(*d_, readAsset(("world/" + n + "_" + std::to_string(i) + q + ".ktex").c_str())));
        return false;
    }
    k -= SECTORS;
    if (k < size_t(nTex_ + 7) / 8) {
        for (size_t i = k * 8; i < std::min(size_t(nTex_), k * 8 + 8); i++) if (wanted_.count(int(i))) tex_[i] = loadKtex(*d_, readAsset(("world/t" + std::to_string(i) + ".ktex").c_str()));
        if (k + 1 == size_t(nTex_ + 7) / 8) {                                // now the materials can name their pictures
            auto name = [&](uint8_t* m, uint32_t n) {
                for (uint32_t i = 0; i < n; i++)
                    for (int q = 0; q < 3; q++) {
                        int32_t t;
                        memcpy(&t, m + i * 128 + 80 + size_t(q) * 4, 4);
                        if (t >= 0) t = int32_t(tex_[size_t(t)].id), memcpy(m + i * 128 + 80 + size_t(q) * 4, &t, 4);
                    }
                Buffer b = d_->buffer(size_t(n) * 128, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
                d_->uploadBuffer(b, m, size_t(n) * 128);
                return b;
            };
            for (int s = 0; s < SECTORS; s++) {
                Loaded& l = get(Sector(s));
                s_[s].m = name(l.raw.data() + l.at[2], l.h.nM);
                Bytes().swap(l.raw);
            }
            if (living::Read& l = living::read(); !l.raw.empty()) {
                live_.v = d_->buffer(size_t(l.h.nV) * 32, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false), d_->uploadBuffer(live_.v, l.raw.data() + l.at[0], size_t(l.h.nV) * 32);
                live_.i = d_->buffer(size_t(l.h.nI) * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, false), d_->uploadBuffer(live_.i, l.raw.data() + l.at[1], size_t(l.h.nI) * 4);
                live_.m = name(l.raw.data() + l.at[2], l.h.nM);
                Bytes().swap(l.raw);
            }
        }
        return false;
    }
    k -= size_t(nTex_ + 7) / 8;
    static const char* SKY[4] = {"day", "dusk", "night", "cloud"};
    sky_[k] = loadKtex(*d_, readAsset((k < 4 ? std::string("sky_") + SKY[k] + ".ktex" : "world/clouds" + std::to_string(k - 4) + ".ktex").c_str()));
    return done_ >= total_;
}

void WorldDraw::prepare(const SceneView& s) {
    for (int k = 0; k < SECTORS; k++) {
        const Place& p = place(Sector(k));
        const Lit& l = s.lit[k];
        VkDeviceAddress pa, ta;
        auto* P = static_cast<ProbeGpu*>(d_->alloc(std::max<size_t>(1, p.probes.size()) * sizeof(ProbeGpu), pa));
        for (size_t i = 0; i < p.probes.size(); i++) {
            ProbeGpu q{};
            const Probe& b = p.probes[i];
            float mk[3];
            for (int g = 0; g < 3; g++) {
                const float* c = p.sh[i].c[g];
                const vec3 col = l.g[g].xyz();
                auto co = [&](int j) { return vec3{c[j * 3], c[j * 3 + 1], c[j * 3 + 2]} * col; };
                q.sh[0] = {q.sh[0].xyz() + co(0) * 0.282095f, 0};
                q.sh[1] = {q.sh[1].xyz() + co(3) * 0.488603f, 0}, q.sh[2] = {q.sh[2].xyz() + co(1) * 0.488603f, 0}, q.sh[3] = {q.sh[3].xyz() + co(2) * 0.488603f, 0};
                mk[g] = (c[0] + c[1] + c[2]) / 3 * 0.282095f;
            }
            q.at = b.at, q.lo = b.lo, q.hi = b.hi;
            q.boxed = !open(k) || !strncmp(b.name, "shop", 4) ? 1 : 0;
            q.cubeL = cube(Sector(k), int(i), false).id, q.cubeS = cube(Sector(k), int(i), true).id;
            q.mean = 0.2126f * q.sh[0].x + 0.7152f * q.sh[0].y + 0.0722f * q.sh[0].z;
            const float w = mk[0] + mk[2];
            q.colL = w > 1e-6f ? (l.g[0].xyz() * mk[0] + l.g[2].xyz() * mk[2]) / w : l.g[0].xyz(), q.colS = l.g[1].xyz();
            P[i] = q;
        }
        auto* T = static_cast<vec4*>(d_->alloc(std::max<size_t>(1, p.parts.size()) * 48, ta));
        for (size_t i = 0; i < p.parts.size(); i++) {
            mat4 m = trs({}, {});
            for (const auto& q : s.parts) if (p.parts[i] == q.name) m = q.m;
            for (int r = 0; r < 3; r++) T[i * 3 + size_t(r)] = {m.at(r, 0), m.at(r, 1), m.at(r, 2), m.at(r, 3)};
        }
        SectorGpu g{};
        for (int i = 0; i < 3; i++) g.gain[i] = {l.g[i].xyz() * (p.top[i] / 400.f), l.g[i].w};
        g.shift = s.origin, g.age = k == PLANT ? s.age : 0;
        g.lma = s_[k].lma.id, g.lmb = s_[k].lmb.id, s_[k].probes = pa, s_[k].parts = ta;
        s_[k].frame = d_->push(&g, sizeof g);
    }
    size_t n = 1;                                                            // no bone has the number 0: that is what stands still
    for (const living::Figure& f : s.figures) n += f.bones.size();
    auto* C = static_cast<ChunkGpu*>(d_->alloc(std::max<size_t>(1, s.figures.size()) * sizeof(ChunkGpu), live_.who));
    auto* T = static_cast<vec4*>(d_->alloc(n * 48, live_.bones));
    T[0] = {1, 0, 0, 0}, T[1] = {0, 1, 0, 0}, T[2] = {0, 0, 1, 0}, n = 1;
    for (const living::Figure& f : s.figures) {
        const auto five = [](float x) { return uint32_t(std::sqrt(std::clamp(x, 0.f, 1.f)) * 31 + 0.5f); };
        *C++ = {uint32_t(f.probe), uint32_t(n) | 0x10000u | (five(f.paint.x) | five(f.paint.y) << 5 | five(f.paint.z) << 10) << 17};
        for (const mat4& m : f.bones) { for (int r = 0; r < 3; r++) T[n * 3 + size_t(r)] = {m.at(r, 0), m.at(r, 1), m.at(r, 2), m.at(r, 3)}; n++; }
    }
}

void WorldDraw::drawLiving(VkCommandBuffer c, VkDeviceAddress frame, const std::vector<living::Figure>& all, const mat4& vp, vec3 shift, vec3 eye, uint32_t cls, const mat4* sun) const {
    if (all.empty() || !live_.v.h) return;
    int bound = -1;
    const VkDeviceAddress how = sun ? d_->push(sun, sizeof *sun) : frame;
    for (size_t i = 0; i < all.size(); i++) {
        const living::Figure& f = all[i];
        if (sun && !f.shade) continue;
        const vec3 p = f.at - shift;
        const float away = std::max(0.f, length(f.at - eye) - f.r);
        bool in = away < 160;
        for (int a = 0; a < 4 && in; a++) {                                  // left, right, below, above
            const float g = a & 1 ? 1.f : -1.f;
            const int r = a / 2;
            const vec4 q{vp.at(3, 0) + g * vp.at(r, 0), vp.at(3, 1) + g * vp.at(r, 1), vp.at(3, 2) + g * vp.at(r, 2), vp.at(3, 3) + g * vp.at(r, 3)};
            in = dot(q.xyz(), p) + q.w > -f.r * length(q.xyz());
        }
        if (!in) continue;
        if (bound != f.sector) {
            bound = f.sector;
            const Gpu& g = s_[f.sector];
            const VkDeviceAddress pc[8] = {frame, live_.v.addr, live_.m.addr, g.frame, live_.who, g.probes, live_.bones, how};
            vkCmdPushConstants(c, d_->layout, VK_SHADER_STAGE_ALL, 0, sizeof pc, pc);
            vkCmdBindIndexBuffer(c, live_.i.h, 0, VK_INDEX_TYPE_UINT32);
        }
        for (const living::Piece& q : living::read().p) if (int(q.model) == f.model && q.cls == cls) vkCmdDrawIndexed(c, q.count, 1, q.first, 0, uint32_t(i)), drawn_ += q.count / 3;
    }
}

// near: spheres; only what touches one of them is wanted.
void WorldDraw::cull(const mat4& vp, vec3 shift, vec3 eye, uint32_t classes, float far, bool all, List& out, const std::vector<vec4>* near, float least) const {
    vec4 pl[4];
    for (int i = 0; i < 4; i++) {
        const int a = i / 2;
        const float s = i & 1 ? 1.f : -1.f;
        pl[i] = {vp.at(3, 0) + s * vp.at(a, 0), vp.at(3, 1) + s * vp.at(a, 1), vp.at(3, 2) + s * vp.at(a, 2), vp.at(3, 3) + s * vp.at(a, 3)};
    }
    for (int k = 0; k < SECTORS; k++) {
        out.v[k].clear();
        const Place& p = place(Sector(k));
        const vec3 so = vmax(vmax(p.lo - eye, eye - p.hi), vec3{});
        if (length(so) > std::min(far, k == FLAT ? 30.f : k == PLANT ? 45.f : 1e9f)) continue;
        for (size_t i = 0; i < p.chunks.size(); i++) {
            const Chunk& c = p.chunks[i];
            if (!(classes >> c.cls & 1)) continue;
            const vec3 o = vmax(vmax(c.lo - eye, eye - c.hi), vec3{});
            const float d = length(o);
            if (d > far || (d > c.reach && !all) || c.reach < least) continue;
            const bool moves = c.part != 0;
            const vec3 lo = c.lo - shift - (moves ? vec3{1, 3, 1} : vec3{}), hi = c.hi - shift + (moves ? vec3{1, 3, 1} : vec3{});
            bool in = true;
            for (int q = 0; q < 4 && in; q++) in = pl[q].x * (pl[q].x > 0 ? hi.x : lo.x) + pl[q].y * (pl[q].y > 0 ? hi.y : lo.y) + pl[q].z * (pl[q].z > 0 ? hi.z : lo.z) + pl[q].w > 0;
            if (!in) continue;
            if (near) {
                bool any = false;
                for (const vec4& b : *near) { const vec3 x = vmax(vmax(lo - b.xyz(), b.xyz() - hi), vec3{}); if (len2(x) < b.w * b.w) { any = true; break; } }
                if (!any) continue;
            }
            out.v[k].push_back({uint32_t(i), d + (c.reach > 1e8f ? 0.f : 0.5f)});
        }
        std::sort(out.v[k].begin(), out.v[k].end(), [](const Item& a, const Item& b) { return a.d < b.d; });
    }
}

void WorldDraw::draw(VkCommandBuffer c, VkDeviceAddress frame, const List& l, uint32_t cls, const mat4* sun) const {
    for (int k = 0; k < SECTORS; k++) {
        if (l.v[k].empty()) continue;
        const Place& p = place(Sector(k));
        bool bound = false;
        auto one = [&](const Item& q) {
            const Chunk& h = p.chunks[q.chunk];
            if (h.cls != cls) return;
            if (!bound) {
                bound = true;
                // the frame begins with the matrix of the eye
                const VkDeviceAddress pc[8] = {frame, s_[k].v.addr, s_[k].m.addr, s_[k].frame, s_[k].c.addr, s_[k].probes, s_[k].parts, sun ? d_->push(sun, sizeof *sun) : frame};
                vkCmdPushConstants(c, d_->layout, VK_SHADER_STAGE_ALL, 0, sizeof pc, pc);
                vkCmdBindIndexBuffer(c, s_[k].i.h, 0, VK_INDEX_TYPE_UINT32);
            }
            vkCmdDrawIndexed(c, h.count, 1, h.first, 0, q.chunk);
            drawn_ += h.count / 3;
        };
        if (cls == 2) for (size_t i = l.v[k].size(); i-- > 0;) one(l.v[k][i]);
        else for (const Item& q : l.v[k]) one(q);
    }
}

void WorldDraw::destroy() {
    for (Gpu& g : s_) {
        for (Buffer* b : {&g.v, &g.i, &g.m, &g.c}) d_->destroyBuffer(*b);
        d_->destroyImage(g.lma), d_->destroyImage(g.lmb);
        for (Image& i : g.cube) d_->destroyImage(i);
        g.cube.clear();
    }
    for (Buffer* b : {&live_.v, &live_.i, &live_.m}) d_->destroyBuffer(*b);
    for (Image& i : tex_) d_->destroyImage(i);
    for (Image& i : sky_) d_->destroyImage(i);
    tex_.clear(), done_ = total_ = 0;
}
