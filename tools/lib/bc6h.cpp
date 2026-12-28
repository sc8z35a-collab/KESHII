// BC6H (unsigned half) encoder, mode 11: one region, 10-bit endpoints, 4-bit indices.
// PCA start, least-squares refinement, all in the hardware's half-float integer space.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <omp.h>

static inline uint16_t toHalf(float f) {
    if (!(f > 0)) return 0;
    if (f > 65000.f) f = 65000.f;
    uint32_t x;
    memcpy(&x, &f, 4);
    int e = int(x >> 23) - 127 + 15;
    uint32_t m = x & 0x7fffff;
    if (e <= 0) {
        if (e < -10) return 0;
        m |= 0x800000;
        int s = 14 - e;
        return uint16_t((m + (1u << (s - 1))) >> s);
    }
    uint32_t h = (uint32_t(e) << 10) | (m >> 13);
    if (m & 0x1000) h++;
    return uint16_t(std::min(h, 0x7bffu));
}
static const int W4[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
static inline int unq(int c) { return c == 0 ? 0 : c == 1023 ? 0xffff : ((c << 16) + 0x8000) >> 10; }
static inline int fin(int c) { return (c * 31) >> 6; }  // 16-bit -> half
// inverse of fin(unq(c)): half value -> 10-bit code
static inline int quant(float h) {
    float u = h * 64.f / 31.f;
    int c = int((u * 1024.f - 0x8000) / 65536.f + 0.5f);
    return std::clamp(c, 0, 1023);
}
struct Bits {
    uint64_t v[2] = {0, 0};
    int p = 0;
    void put(uint32_t x, int n) {
        for (int i = 0; i < n; i++, p++)
            if ((x >> i) & 1) v[p >> 6] |= 1ull << (p & 63);
    }
};
static float eval(const float px[16][3], const int a[3], const int b[3], int idx[16]) {
    float pal[16][3];
    for (int i = 0; i < 16; i++)
        for (int c = 0; c < 3; c++) pal[i][c] = float(fin((unq(a[c]) * (64 - W4[i]) + unq(b[c]) * W4[i] + 32) >> 6));
    float err = 0;
    for (int k = 0; k < 16; k++) {
        float best = 1e30f;
        for (int i = 0; i < 16; i++) {
            float d0 = px[k][0] - pal[i][0], d1 = px[k][1] - pal[i][1], d2 = px[k][2] - pal[i][2];
            float d = d0 * d0 + d1 * d1 * 1.6f + d2 * d2 * 0.7f;
            if (d < best) best = d, idx[k] = i;
        }
        err += best;
    }
    return err;
}
static void block(const float px[16][3], uint8_t* out) {
    float m[3] = {0, 0, 0};
    for (int k = 0; k < 16; k++)
        for (int c = 0; c < 3; c++) m[c] += px[k][c] / 16;
    float C[6] = {0};
    for (int k = 0; k < 16; k++) {
        float r = px[k][0] - m[0], g = px[k][1] - m[1], b = px[k][2] - m[2];
        C[0] += r * r, C[1] += r * g, C[2] += r * b, C[3] += g * g, C[4] += g * b, C[5] += b * b;
    }
    float v[3] = {1, 1, 1};
    for (int i = 0; i < 10; i++) {
        float a = C[0] * v[0] + C[1] * v[1] + C[2] * v[2], b = C[1] * v[0] + C[3] * v[1] + C[4] * v[2], c = C[2] * v[0] + C[4] * v[1] + C[5] * v[2];
        float l = std::sqrt(a * a + b * b + c * c);
        if (l < 1e-9f) break;
        v[0] = a / l, v[1] = b / l, v[2] = c / l;
    }
    float lo = 1e30f, hi = -1e30f;
    for (int k = 0; k < 16; k++) {
        float t = (px[k][0] - m[0]) * v[0] + (px[k][1] - m[1]) * v[1] + (px[k][2] - m[2]) * v[2];
        lo = std::min(lo, t), hi = std::max(hi, t);
    }
    int A[3], B[3], idx[16], bA[3], bB[3], bi[16];
    for (int c = 0; c < 3; c++) A[c] = quant(std::max(0.f, m[c] + v[c] * lo)), B[c] = quant(std::max(0.f, m[c] + v[c] * hi));
    float best = eval(px, A, B, idx);
    memcpy(bA, A, sizeof A), memcpy(bB, B, sizeof B), memcpy(bi, idx, sizeof idx);
    for (int it = 0; it < 3; it++) {
        float aa = 0, ab = 0, bb = 0, x[3] = {0}, y[3] = {0};
        for (int k = 0; k < 16; k++) {
            float t = W4[bi[k]] / 64.f, s = 1 - t;
            aa += s * s, ab += s * t, bb += t * t;
            for (int c = 0; c < 3; c++) x[c] += s * px[k][c], y[c] += t * px[k][c];
        }
        float det = aa * bb - ab * ab;
        if (std::fabs(det) < 1e-6f) break;
        for (int c = 0; c < 3; c++) {
            A[c] = quant(std::max(0.f, (x[c] * bb - y[c] * ab) / det));
            B[c] = quant(std::max(0.f, (y[c] * aa - x[c] * ab) / det));
        }
        float e = eval(px, A, B, idx);
        if (e >= best) break;
        best = e;
        memcpy(bA, A, sizeof A), memcpy(bB, B, sizeof B), memcpy(bi, idx, sizeof idx);
    }
    // +-1 polish on the endpoints
    for (int c = 0; c < 3; c++)
        for (int e = 0; e < 2; e++)
            for (int d = -1; d <= 1; d += 2) {
                memcpy(A, bA, sizeof A), memcpy(B, bB, sizeof B);
                int& q = e ? B[c] : A[c];
                q = std::clamp(q + d, 0, 1023);
                float er = eval(px, A, B, idx);
                if (er < best) best = er, memcpy(bA, A, sizeof A), memcpy(bB, B, sizeof B), memcpy(bi, idx, sizeof idx);
            }
    if (bi[0] >= 8) {
        std::swap_ranges(bA, bA + 3, bB);
        for (int k = 0; k < 16; k++) bi[k] = 15 - bi[k];
    }
    Bits b;
    b.put(3, 5);
    for (int c = 0; c < 3; c++) b.put(bA[c], 10);
    for (int c = 0; c < 3; c++) b.put(bB[c], 10);
    b.put(bi[0], 3);
    for (int k = 1; k < 16; k++) b.put(bi[k], 4);
    memcpy(out, b.v, 16);
}
extern "C" void bc6h_encode(const float* rgb, int w, int h, uint8_t* out) {
#pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < h / 4; y++)
        for (int x = 0; x < w / 4; x++) {
            float px[16][3];
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++)
                    for (int c = 0; c < 3; c++) px[j * 4 + i][c] = float(toHalf(rgb[((y * 4 + j) * w + x * 4 + i) * 3 + c]));
            block(px, out + (y * (w / 4) + x) * 16);
        }
}
