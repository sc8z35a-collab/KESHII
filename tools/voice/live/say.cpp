// say <voice.net> <words.dic> <check.bin> <out folder>: is it number for number what the model makes, how long does it take, and how does it sound
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include "voice/live.h"
static std::vector<uint8_t> all(const char* p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
int main(int c, char** v) {
    if (c < 5) return 2;
    const auto net = all(v[1]), dic = all(v[2]), chk = all(v[3]);
    voice::Throat t;
    if (!t.open(net.data(), net.size(), 3)) return printf("cannot open\n"), 1;
    uint32_t h[2]; memcpy(h, chk.data(), 8);
    const float* f = reinterpret_cast<const float*>(chk.data() + 8);
    const int F = int(h[0]), N = int(h[1]), K = F * 192;
    auto far = [](const float* a, const float* b, int n) { double e = 0, s = 0; for (int i = 0; i < n; i++) e += (a[i] - b[i]) * (a[i] - b[i]), s += b[i] * b[i]; return std::sqrt(e / s); };
    std::vector<float> z(f, f + K), y;
    t.flow(z, F); printf("flow: off by %.4f\n", far(z.data(), f + K, K));
    z.assign(f, f + K), t.sound(z, F, y); printf("sound: off by %.4f (%zu of %d)\n", far(y.data(), f + 2 * K, std::min(N, int(y.size()))), y.size(), N);
    voice::Reader r; r.open(dic.data(), dic.size());
    voice::Live l; l.open(net.data(), net.size());
    struct { const char* s; int mood; float much; float sob, gasp, tremble; } say[] = {{"ねえ、今日は何をして遊ぶ？", 3, 4, 0, 0, 0}, {"やめて！お願い、痛いのはもう嫌だよ。", 2, 5, 0.2f, 0.3f, 0.5f}, {"どうして、いなくなっちゃったの。", 4, 5, 0.6f, 0.2f, 0.4f}, {"ふざけるな！お前のせいだぞ！", 0, 5, 0, 0, 0}, {"昨日コンビニの前で、変な車がぶつかるのを見たんだ。", 5, 0, 0, 0, 0}};
    for (int i = 0; i < 5; i++) {
        voice::Line q; q.text = say[i].s, q.seed = uint32_t(i + 1);
        if (say[i].mood < 5) q.state.mood[say[i].mood] = say[i].much;
        q.state.sob = say[i].sob, q.state.gasp = say[i].gasp, q.state.tremble = say[i].tremble;
        std::vector<int16_t> o; voice::Mime m; const double a = now();
        double first = 0; const bool ok = l.speak(r, q, o, m, [&](int) { if (!first) first = now() - a; return true; }); const double d = now() - a, s = double(o.size()) / 44100;
        double e = 0; int kk = 0; for (int16_t u : o) if (std::abs(u) > 330) e += double(u) * u, kk++;
        printf("%d: %s, %.2f s of speech in %.2f s: %.2f, the first sound after %.2f s, loudness %.3f\n", i, ok ? "said" : "NOT SAID", s, d, d / std::max(s, 0.01), first, std::sqrt(e / std::max(kk, 1)) / 32768);
        const std::string p = std::string(v[4]) + "/live" + std::to_string(i) + ".wav"; std::ofstream w(p, std::ios::binary);
        const uint32_t n = uint32_t(o.size() * 2), x[] = {36 + n, 16, 44100, 88200, n}; const uint16_t k[] = {1, 1, 2, 16};
        w.write("RIFF", 4).write((char*)&x[0], 4).write("WAVEfmt ", 8).write((char*)&x[1], 4).write((char*)&k[0], 4).write((char*)&x[2], 8).write((char*)&k[2], 4).write("data", 4).write((char*)&x[4], 4).write((char*)o.data(), n);
    }
}
