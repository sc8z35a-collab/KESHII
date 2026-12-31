#include "core/util.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unistd.h>
#include <zlib.h>

#include "core/math.h"
#ifdef __ANDROID__
#include <android/log.h>
#endif

std::function<bool(const char*, Bytes&)> g_readAsset;
std::function<const uint8_t*(const char*, size_t&)> g_mapAsset;
std::string g_dataDir = ".";
static std::string s_tail;
static std::mutex s_mu;

static void put(const char* s) {
#ifdef __ANDROID__
    __android_log_write(ANDROID_LOG_INFO, "KESHII", s);
#else
    fprintf(stderr, "%s\n", s);
#endif
    std::lock_guard<std::mutex> l(s_mu);
    s_tail += s;
    s_tail += '\n';
    if (s_tail.size() > 6000) s_tail.erase(0, s_tail.size() - 4000);
}
const std::string& logTail() { return s_tail; }
void logf(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    put(b);
}
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    put(b);
    // Left behind for the next start, which shows it on screen.
    writeFileAtomic(g_dataDir + "/last_error.txt", s_tail.data(), s_tail.size());
    abort();
}
Bytes readAsset(const char* name) {
    Bytes b;
    if (!g_readAsset || !g_readAsset(name, b)) fatal("missing asset: %s", name);
    return b;
}
bool readFile(const std::string& path, Bytes& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    out.resize(size_t(n));
    bool ok = n == 0 || fread(out.data(), 1, size_t(n), f) == size_t(n);
    fclose(f);
    return ok;
}
bool writeFileAtomic(const std::string& path, const void* data, size_t n) {
    std::string t = path + ".tmp";
    FILE* f = fopen(t.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(data, 1, n, f) == n;
    ok = fflush(f) == 0 && ok;
    fsync(fileno(f));
    fclose(f);
    return ok && rename(t.c_str(), path.c_str()) == 0;
}
double nowSeconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
void writePng(const char* path, int w, int h, const uint8_t* rgba) {
    std::vector<uint8_t> raw;
    raw.reserve(size_t(h) * (size_t(w) * 3 + 1));
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++) raw.insert(raw.end(), rgba + (size_t(y) * w + x) * 4, rgba + (size_t(y) * w + x) * 4 + 3);
    }
    uLongf n = compressBound(uLong(raw.size()));
    std::vector<uint8_t> z(n);
    compress2(z.data(), &n, raw.data(), uLong(raw.size()), 1);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    auto be = [](uint32_t v, uint8_t* p) { p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v); };
    auto chunk = [&](const char* t, const uint8_t* d, uint32_t len) {
        uint8_t b[4];
        be(len, b), fwrite(b, 1, 4, f), fwrite(t, 1, 4, f);
        if (len) fwrite(d, 1, len, f);
        uLong c = crc32(0, reinterpret_cast<const Bytef*>(t), 4);
        if (len) c = crc32(c, d, len);
        be(uint32_t(c), b), fwrite(b, 1, 4, f);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    uint8_t ih[13] = {0, 0, 0, 0, 0, 0, 0, 0, 8, 2, 0, 0, 0};
    be(uint32_t(w), ih), be(uint32_t(h), ih + 4);
    chunk("IHDR", ih, 13), chunk("IDAT", z.data(), uint32_t(n)), chunk("IEND", nullptr, 0);
    fclose(f);
}
mat4 inverse(const mat4& a) {
    double m[4][8];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 8; j++) m[i][j] = j < 4 ? a.at(i, j) : (j - 4 == i);
    for (int c = 0; c < 4; c++) {
        int p = c;
        for (int i = c + 1; i < 4; i++)
            if (std::fabs(m[i][c]) > std::fabs(m[p][c])) p = i;
        for (int j = 0; j < 8; j++) std::swap(m[c][j], m[p][j]);
        double d = m[c][c];
        if (std::fabs(d) < 1e-30) return {};
        for (int j = 0; j < 8; j++) m[c][j] /= d;
        for (int i = 0; i < 4; i++)
            if (i != c) {
                double f = m[i][c];
                for (int j = 0; j < 8; j++) m[i][j] -= f * m[c][j];
            }
    }
    mat4 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) r.at(i, j) = float(m[i][j + 4]);
    return r;
}
