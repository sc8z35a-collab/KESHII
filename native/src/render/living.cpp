#include "render/living.h"

#include <cstring>

namespace living {
Read& read() {
    static Read r;
    if (r.there) return r;
    r.there = true;
    r.raw = readAsset("living.kwld");
    if (r.raw.size() < sizeof(Head)) { r.raw.clear(); return r; }        // a rehearsal without scenery
    memcpy(&r.h, r.raw.data(), sizeof(Head));
    if (memcmp(r.h.tag, "KLIV", 4) || r.h.version != 1) fatal("living is not of this version");
    size_t o = sizeof(Head);
    r.at[0] = o, o += size_t(r.h.nV) * 32, r.at[1] = o, o += size_t(r.h.nI) * 4;
    r.p.resize(r.h.nC), memcpy(r.p.data(), r.raw.data() + o, r.p.size() * sizeof(Piece)), o += r.p.size() * sizeof(Piece);
    r.at[2] = o, o += size_t(r.h.nM) * 128;
    for (uint32_t i = 0; i < r.h.nB; i++) {
        Model m;
        m.name = reinterpret_cast<const char*>(r.raw.data() + o), o += 24;
        uint32_t n;
        memcpy(&n, r.raw.data() + o, 4), o += 4;
        m.bones.resize(n), memcpy(static_cast<void*>(m.bones.data()), r.raw.data() + o, n * sizeof(Bone)), o += n * sizeof(Bone);
        m.lo = vec3{1e9f, 1e9f, 1e9f}, m.hi = m.lo * -1.f;
        for (const Piece& p : r.p) if (p.model == i) for (uint32_t k = 0; k < p.count; k += 7) {
            uint32_t v;
            vec3 q;
            memcpy(&v, r.raw.data() + r.at[1] + size_t(p.first + k) * 4, 4), memcpy(&q, r.raw.data() + r.at[0] + size_t(v) * 32, 12);
            m.lo = vmin(m.lo, q), m.hi = vmax(m.hi, q);
        }
        r.m.push_back(std::move(m));
    }
    return r;
}
const std::vector<Model>& models() { return read().m; }
int model(const char* name) {
    const auto& m = models();
    for (size_t i = 0; i < m.size(); i++) if (m[i].name == name) return int(i);
    return -1;
}
}  // namespace living
