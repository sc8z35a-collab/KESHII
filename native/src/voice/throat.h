// The first voice itself, made on the spot (REQUIREMENTS 577-582, 699): symbols and mood -> what each symbol is like and how long it lasts (a small network,
// taught before) -> the flow and the decoder of the very model the first recordings came from, number for number (tools/voice/live/export.py).
// A second of speech takes about thirty thousand million multiplications, so it counts in half precision, sixteen numbers at a time, on a few threads.
#pragma once
#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace voice {
#if defined(__aarch64__) && defined(__ARM_FEATURE_FP16_VECTOR_ARITHMETIC)
typedef __fp16 Num;
#else
typedef float Num;
#endif
struct Mat {                                    // rows are moments, columns numbers; a row begins on a multiple of 16
    int n = 0, d = 0, stride = 0;
    std::vector<Num> v;
    void size(int rows, int cols) { n = rows, d = cols, stride = (cols + 15) & ~15, v.resize(size_t(n) * size_t(stride) + 32); }
    Num* operator[](int r) { return at() + size_t(r) * size_t(stride); }
    const Num* operator[](int r) const { return const_cast<Mat*>(this)->operator[](r); }

  private:
    Num* at() { return reinterpret_cast<Num*>((reinterpret_cast<uintptr_t>(v.data()) + 31) & ~uintptr_t(31)); }
};
// The same while it is being made: rows are added at the end, and what nobody looks at any more is let go of.
struct Tape {
    int d = 0, stride = 0, from = 0, end = 0;   // rows from..end are there
    std::vector<Num> v;
    void clear(int cols) { d = cols, stride = (cols + 15) & ~15, from = end = off_ = 0; }
    Num* row(int t) { return v.data() + size_t(off_ + t - from) * size_t(stride); }
    const Num* row(int t) const { return const_cast<Tape*>(this)->row(t); }
    void grow(int rows);
    void drop(int before) { if (const int k = std::min(before, end) - from; k > 0) off_ += k, from += k; }

  private:
    int off_ = 0;
};
// A few threads that share out the moments of one sentence between them; they sleep as soon as it has been said.
class Crew {
  public:
    explicit Crew(int hands);
    ~Crew();
    void each(int n, int grain, const std::function<void(int, int)>& f);      // f(from, to), to until n is through

  private:
    void work();
    std::vector<std::thread> t_;
    std::mutex m_;
    std::condition_variable go_, done_;
    const std::function<void(int, int)>* f_ = nullptr;
    int n_ = 0, grain_ = 1, next_ = 0, busy_ = 0;
    uint64_t turn_ = 0;
    bool stop_ = false;
};
struct Conv {                                   // y[t] = b + sum over k of x[t + (k - half) * dil] W[k]; with `up`: every moment becomes `up` of them
    int in = 0, out = 0, k = 1, dil = 1, up = 0;
    std::vector<Num> w, b;                      // panels of 16 columns; for each: k (with up: the phase, then its taps) times in rows of 16
    void run(Crew& c, const Mat& x, Mat& y) const;
    void more(Crew& c, const Tape& x, Tape& y, bool last) const;             // as far as what is there of x reaches
    int back() const { return up ? k / up : k / 2 * dil; }                    // how many rows before its own it looks at
    int ahead() const { return up ? (up - 1 + (k - up) / 2) / up : k / 2 * dil; }

  private:
    template <class R>
    void rows(Crew& c, const R& x, Num* y, int stride, int a, int e) const;
};
class Throat {
  public:
    static constexpr int RATE = 44100, HOP = 512, D = 192;
    bool open(const uint8_t* p, size_t n, int hands);
    bool ready() const { return ready_; }
    // what the reader's symbols are like, said in this mood; ph with a 0 between any two, as they were taught
    struct Text { std::vector<float> place, spread, length, waver; int n = 0; };      // D numbers a row in the first two
    void text(const std::vector<uint8_t>& ph, const std::vector<uint8_t>& tone, const float mood[6], Text& out);
    // D numbers a frame in, HOP samples a frame out, a piece at a time: got(samples, where they begin, how many); false: that is enough
    using Got = std::function<bool(const float*, int, int)>;
    void sound(std::vector<float>& z, int frames, const Got& got);
    void sound(std::vector<float>& z, int frames, std::vector<float>& wave) { wave.clear(), sound(z, frames, [&](const float* p, int, int n) { wave.insert(wave.end(), p, p + n); return true; }); }
    void flow(std::vector<float>& z, int frames);

  private:
    struct Bit { const uint8_t* at; std::vector<int> shape; };
    std::vector<float> get(const std::string& name) const;
    bool conv(const std::string& name, Conv& c, int dil = 1, int up = 0);
    struct Norm { std::vector<float> g, b; };
    bool norm(const std::string& name, Norm& n);
    void even(Crew& c, Mat& x, const Norm& n);
    struct Look { Conv q, k, v, o, f1, f2; std::vector<float> rk, rv; Norm n1, n2; };
    struct Turn { Conv pre, post; std::vector<float> who; std::vector<Look> look; } turn_[4];
    void look(const Look& l, Mat& x);
    Conv pre_, post_, ups_[5], res_[15][6];
    struct Stage { Tape a, x, xa; struct Branch { Tape y[3], ya[2], b[3]; } r[3]; } st_[5];      // what goes into it, what came out of its first step, and the three ways through it
    Tape in_, last_, out_;
    struct Layer { Conv up, down; std::vector<float> dw, db, gain; Norm n; int d = 0, k = 0; };
    std::vector<Layer> read_;
    Norm readN_;
    std::vector<float> ph_, tone_;
    Conv mood_, mood2_, place_, length_;
    std::unordered_map<std::string, Bit> bits_;
    std::unique_ptr<Crew> crew_;
    bool ready_ = false;
};
}  // namespace voice
