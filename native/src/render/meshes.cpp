#include <vector>

#include "render/renderer.h"

namespace {
struct V { vec3 p; float part; vec3 n; float pad; };
struct Builder {
    std::vector<V> v;
    std::vector<uint32_t> i;
    void grid(int nu, int nv, const std::function<V(int, int)>& f, bool flip = false) {
        uint32_t b = uint32_t(v.size());
        for (int y = 0; y <= nv; y++)
            for (int x = 0; x <= nu; x++) v.push_back(f(x, y));
        for (int y = 0; y < nv; y++)
            for (int x = 0; x < nu; x++) {
                uint32_t a = b + uint32_t(y * (nu + 1) + x), c = a + uint32_t(nu) + 1;
                if (!flip) i.insert(i.end(), {a, a + 1, c + 1, a, c + 1, c});
                else i.insert(i.end(), {a, c + 1, a + 1, a, c, c + 1});
            }
    }
};
// Interval with extra lines inside the rounded edge zones.
std::vector<float> lines(float h, float r, int inner, int edge) {
    std::vector<float> o;
    for (int k = 0; k < edge; k++) o.push_back(-h + r * (1 - std::cos(float(k) / float(edge) * PI / 2)));
    for (int k = 0; k <= inner; k++) o.push_back(-(h - r) + 2 * (h - r) * float(k) / float(inner));
    for (int k = edge - 1; k >= 0; k--) o.push_back(h - r * (1 - std::cos(float(k) / float(edge) * PI / 2)));
    return o;
}
}  // namespace

static Mesh upload(gfx::Device& d, const void* v, size_t vb, const std::vector<uint32_t>& idx) {
    Mesh m;
    m.v = d.buffer(vb, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, false);
    m.i = d.buffer(idx.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, false);
    d.uploadBuffer(m.v, v, vb);
    d.uploadBuffer(m.i, idx.data(), idx.size() * 4);
    m.count = uint32_t(idx.size());
    return m;
}

void Renderer::buildMeshes() {
    const vec3 H{15, 35, 8};
    const float R = 1.35f;
    for (int lod = 0; lod < 2; lod++) {
        Builder b;
        auto X = lines(H.x, R, lod ? 10 : 30, lod ? 2 : 3), Z = lines(H.z, R, lod ? 4 : 10, lod ? 2 : 3);
        // rows: coarse under the sleeve, fine over the face
        std::vector<float> Y;
        for (int k = 0; k < (lod ? 2 : 3); k++) Y.push_back(-H.y + R * (1 - std::cos(float(k) / (lod ? 2.f : 3.f) * PI / 2)));
        int lowRows = lod ? 7 : 16, headRows = lod ? 10 : 32;
        for (int k = 0; k < lowRows; k++) Y.push_back(-H.y + R + (42.f - R) * float(k) / float(lowRows));
        for (int k = 0; k <= headRows; k++) Y.push_back(7.f + (28.f - R) * float(k) / float(headRows));
        for (int k = (lod ? 1 : 2); k >= 0; k--) Y.push_back(H.y - R * (1 - std::cos(float(k) / (lod ? 2.f : 3.f) * PI / 2)));
        auto put = [&](vec3 p, vec3 face) {
            vec3 h = H - vec3{R, R, R};
            vec3 q{clampf(p.x, -h.x, h.x), clampf(p.y, -h.y, h.y), clampf(p.z, -h.z, h.z)};
            vec3 e = p - q;
            vec3 o = len2(e) > 1e-9f ? q + normalize(e) * R : p;
            return V{{o.x, o.y + 35.f, o.z}, 0, face, 0};
        };
        int nx = int(X.size()) - 1, ny = int(Y.size()) - 1, nz = int(Z.size()) - 1;
        b.grid(nx, ny, [&](int x, int y) { return put({X[size_t(x)], Y[size_t(y)], H.z}, {0, 0, 1}); });
        b.grid(nx, ny, [&](int x, int y) { return put({X[size_t(x)], Y[size_t(y)], -H.z}, {0, 0, -1}); }, true);
        b.grid(nz, ny, [&](int z, int y) { return put({H.x, Y[size_t(y)], Z[size_t(z)]}, {1, 0, 0}); }, true);
        b.grid(nz, ny, [&](int z, int y) { return put({-H.x, Y[size_t(y)], Z[size_t(z)]}, {-1, 0, 0}); });
        b.grid(nx, nz, [&](int x, int z) { return put({X[size_t(x)], H.y, Z[size_t(z)]}, {0, 1, 0}); }, true);
        b.grid(nx, nz, [&](int x, int z) { return put({X[size_t(x)], -H.y, Z[size_t(z)]}, {0, -1, 0}); });
        body_[lod] = upload(*d_, b.v.data(), b.v.size() * sizeof(V), b.i);

        // Sleeve: a flat-sided tube, outside + inside + the two cut edges.
        Builder s;
        const float ox = 15.45f, oz = 8.45f, th = 0.42f, cr = 1.1f;
        struct Pt { float x, z; vec3 n; };
        std::vector<Pt> ring;
        int fx = lod ? 6 : 14, fz = lod ? 3 : 6, fc = lod ? 2 : 4;
        auto corner = [&](float cx, float cz, float a0) {
            for (int k = 1; k < fc; k++) {
                float a = a0 + float(k) / float(fc) * PI / 2;
                vec3 n{std::cos(a), 0, std::sin(a)};
                ring.push_back({cx + n.x * cr, cz + n.z * cr, std::fabs(n.z) >= std::fabs(n.x) ? vec3{0, 0, sgn(n.z)} : vec3{sgn(n.x), 0, 0}});
            }
        };
        // counter-clockwise seen from above: +x side, +z front, -x side, -z back
        for (int k = 0; k <= fz; k++) ring.push_back({ox, -(oz - cr) + 2 * (oz - cr) * float(k) / float(fz), {1, 0, 0}});
        corner(ox - cr, oz - cr, 0);
        for (int k = 0; k <= fx; k++) ring.push_back({(ox - cr) - 2 * (ox - cr) * float(k) / float(fx), oz, {0, 0, 1}});
        corner(-(ox - cr), oz - cr, PI / 2);
        for (int k = 0; k <= fz; k++) ring.push_back({-ox, (oz - cr) - 2 * (oz - cr) * float(k) / float(fz), {-1, 0, 0}});
        corner(-(ox - cr), -(oz - cr), PI);
        for (int k = 0; k <= fx; k++) ring.push_back({-(ox - cr) + 2 * (ox - cr) * float(k) / float(fx), -oz, {0, 0, -1}});
        corner(ox - cr, -(oz - cr), 1.5f * PI);
        ring.push_back(ring[0]);
        int n = int(ring.size()) - 1, rows = lod ? 6 : 16;
        for (int side = 0; side < 2; side++)
            s.grid(n, rows, [&](int k, int y) {
                Pt p = ring[size_t(k)];
                float in = side ? th : 0;
                vec3 nn = side ? -p.n : p.n;
                return V{{p.x - p.n.x * in, 1.f + 41.f * float(y) / float(rows), p.z - p.n.z * in}, float(side), nn, 0};
            }, side == 0);
        for (int e = 0; e < 2; e++)
            s.grid(n, 1, [&](int k, int y) {
                Pt p = ring[size_t(k)];
                float in = y ? th : 0;
                return V{{p.x - p.n.x * in, e ? 42.f : 1.f, p.z - p.n.z * in}, 2, {0, e ? 1.f : -1.f, 0}, 0};
            }, e == 0);
        // one bin per face normal: flat shading varyings need consistent provoking vertices, so split shared corners
        sleeve_[lod] = upload(*d_, s.v.data(), s.v.size() * sizeof(V), s.i);

        // Arm and hand, as parameters only.
        struct A { float part, u, v, f; };
        std::vector<A> av;
        std::vector<uint32_t> ai;
        auto patch = [&](float part, float f, int nu, int nv, float u0, float u1) {
            uint32_t b0 = uint32_t(av.size());
            for (int u = 0; u <= nu; u++)
                for (int k = 0; k <= nv; k++) av.push_back({part, u0 + (u1 - u0) * float(u) / float(nu), float(k) / float(nv), f});
            for (int u = 0; u < nu; u++)
                for (int k = 0; k < nv; k++) {
                    uint32_t a = b0 + uint32_t(u * (nv + 1) + k), c = a + uint32_t(nv) + 1;
                    ai.insert(ai.end(), {a, a + 1, c + 1, a, c + 1, c});
                }
        };
        patch(0, 0, lod ? 9 : 22, lod ? 6 : 12, 0, 1);
        patch(1, 0, lod ? 6 : 14, lod ? 8 : 18, 0, 1);
        for (int f = 0; f < 5; f++) patch(2, float(f), lod ? 6 : 16, lod ? 5 : 9, 0, 1);
        patch(3, 0, lod ? 2 : 4, lod ? 6 : 12, 0, 1);
        patch(3, 1, lod ? 2 : 4, lod ? 6 : 12, 0, 1);
        arm_[lod] = upload(*d_, av.data(), av.size() * sizeof(A), ai);
    }
}
