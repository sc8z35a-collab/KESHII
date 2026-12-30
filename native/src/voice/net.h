// The three small networks that speak (taught in tools/voice/train): symbols and mood -> what each symbol is like and how long it lasts -> frames -> a spectrum.
// All of them are the same kind of layer, which looks along the sentence for every number on its own and then mixes the numbers of one moment.
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace voice {
struct Grid {                                   // rows are moments, columns numbers; every row begins on a multiple of 16 numbers
    int n = 0, d = 0, stride = 0;
    std::vector<float> v;
    Grid() = default;
    Grid(const Grid&) = delete;                 // a copy would begin at another place in its memory
    Grid(Grid&&) = default;
    Grid& operator=(Grid&&) = default;
    void size(int rows, int cols) { n = rows, d = cols, stride = (cols + 15) & ~15, v.resize(size_t(n) * size_t(stride) + 16); }
    float* operator[](int r) { return at() + size_t(r) * size_t(stride); }
    const float* operator[](int r) const { return const_cast<Grid*>(this)->operator[](r); }

  private:
    float* at() { return reinterpret_cast<float*>((reinterpret_cast<uintptr_t>(v.data()) + 63) & ~uintptr_t(63)); }
};
struct Dense {                                  // y = x W + b
    int in = 0, out = 0;
    std::vector<float> w, b;                    // w in panels of 16 columns
    void run(const Grid& x, Grid& y) const;
    void set(const float* weight, const float* bias, int in, int out);       // weight as torch keeps it: out rows of in numbers
};
struct Layer {
    int d = 0, k = 0;
    std::vector<float> dw, db, gain, scale[2], shift[2];                      // dw: k rows of d; scale and shift for each of the two voices
    Dense up, down;
};
class Net {
  public:
    bool open(const uint8_t* p, size_t n);
    bool ready() const { return !vocal_.empty(); }
    // what the reader's symbols are like, said in this mood; ph with a 0 between any two, as they were taught
    struct Text { Grid place, spread; std::vector<float> length, waver; };
    void text(const std::vector<uint8_t>& ph, const std::vector<uint8_t>& tone, const float mood[6], int voice, Text& out);
    void frames(const Grid& prior, int voice, Grid& z);                       // 192 numbers a frame in, 192 out
    void spectrum(const Grid& z, int voice, Grid& loud, Grid& turn);          // 1025 a frame: how loud (log) and at which angle
    static constexpr int FFT = 2048, HOP = 512, RATE = 44100, BINS = FFT / 2 + 1;

  private:
    struct Bit { const uint8_t* at; std::vector<int> shape; };
    std::vector<float> get(const std::string& name) const;
    bool layers(const std::string& pre, std::vector<Layer>& to);
    void pass(const std::vector<Layer>& ls, int voice, Grid& x);
    void norm(Grid& x, const std::vector<float>& w, const std::vector<float>& b);
    std::unordered_map<std::string, Bit> bits_;
    std::vector<Layer> read_, middle_, vocal_;
    std::vector<float> readN_[2], midN_[2], vocN_[2], ph_, tone_, moodB_;
    Dense mood_, mood2_, place_[2], length_[2], midIn_[2], midOut_[2], out_;
    std::vector<float> midSkip_[2], vocB_[2];
    std::vector<float> vocIn_[2];               // 7 by 192 by d
    Dense vocAhead_[2];                         // the same as one step from 7 frames
    Grid a_, b_, c_;
};
void inverse(const float* re, const float* im, float* out);                   // 1025 complex numbers -> 2048 samples, unscaled by anything but 1/2048
}  // namespace voice
