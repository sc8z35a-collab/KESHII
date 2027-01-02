#include "audio/mixer.h"
#include "sim/nature.h"

#include <chrono>
#include <cmath>

#include "core/util.h"

namespace audio {
static constexpr float ECHO_MS[8] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 61.7f, 71.3f, 83.9f};
// Machines hum far below the voices: whoever whispers has to be heard.
static constexpr float EFFECTS = 0.42f;       // single sounds, beside voices at 1
static constexpr float LAYER_GAIN[int(Loop::Count)] = {0.088f, 0.088f, 0.10f, 0.072f, 0.08f, 0.27f, 0, 0.8f, 0.12f, 0.19f, 0.40f, 0.27f, 0.34f};
struct Hall { float wet, seconds, damp, early, size; };        // size: how far the nearest walls are, m
static constexpr Hall HALLS[5] = {{0.16f, 1.15f, 0.42f, 0.22f, 3.2f}, {0.30f, 2.6f, 0.58f, 0.30f, 2.4f}, {0.05f, 0.32f, 0.35f, 0.26f, 1.4f}, {0.22f, 1.8f, 0.5f, 0.2f, 3}, {0.004f, 0.3f, 0.3f, 0.05f, 6}};     // line, pit, room at home, anywhere else, under the sky

static double seconds() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

Mixer::~Mixer() {
    { std::lock_guard<std::mutex> g(m_), h(sm_); stop_ = true; }
    cv_.notify_all(), scv_.notify_all();
    if (thread_.joinable()) thread_.join();
    if (tongue_.joinable()) tongue_.join();
}
void Mixer::open(const Bank* b, bool threaded, const Takes* takes, const std::vector<uint8_t>* words, const uint8_t* net, size_t netSize) {
    bank_ = b, threaded_ = threaded, takes_ = takes && takes->ready() ? takes : nullptr;
    if (takes_ && words && !threaded) reader_.open(words->data(), words->size());
    if ((takes_ || net) && threaded) tongue_ = std::thread([this, words, net, netSize] {
        if (words) reader_.open(words->data(), words->size());
        if (net && reader_.ready() && live_.open(net, netSize)) g_making.store(0, std::memory_order_release);
        talk();
    });
    for (int i = 0; i < 8; i++) line_[i].assign(size_t(ECHO_MS[i] * 0.001f * RATE), 0);
    auto load = [this] {
        for (int i = 0; i < bank_->size(); i++) {
            const Clip& c = (*bank_)[i];
            if (c.kind > LAYER) continue;
            auto p = std::make_shared<Pcm>();
            if (!bank_->decode(i, *p)) continue;
            std::lock_guard<std::mutex> g(m_);
            if (c.kind == LAYER) { if (c.id < int(Loop::Count)) layer_[c.id] = p; }
            else if (c.id < int(Snd::Count)) {
                fixed_[i] = p, effect_[c.id].push_back(i);
                if (c.id == int(Snd::Beat)) beat_ = p;
            }
        }
        loaded_.store(true, std::memory_order_release);
    };
    if (!threaded) return load();
    thread_ = std::thread([this, load] { load(), work(); });
}
Mixer::Sound Mixer::fetch(int clip) {
    if (auto k = fixed_.find(clip); k != fixed_.end()) return k->second;
    for (auto& k : recent_) if (k.first == clip) return k.second;
    auto p = std::make_shared<Pcm>();
    if (!bank_->decode(clip, *p)) return nullptr;
    recent_.push_back({clip, p});
    if (recent_.size() > 48) recent_.pop_front();
    return p;
}
void Mixer::prepare(const SoundReq& r) {
    Play p;
    p.r = r;
    if (r.id == Snd::Count) {
        if (r.clip >= bank_->size()) return;
        p.voice = true;
        if (r.clip >= 0) p.pcm = fetch(r.clip), p.gain = 1.6f;
        if (r.clip >= 0 && !p.pcm) return;                                 // without a recording: that one falls silent
    } else {
        std::lock_guard<std::mutex> g(m_);
        auto& v = effect_[int(r.id)];
        if (v.empty()) return;
        int k = rng_.below(int(v.size()));
        if (v.size() > 1 && k == lastEffect_[int(r.id)]) k = (k + 1) % int(v.size());
        lastEffect_[int(r.id)] = k, p.pcm = fixed_[v[size_t(k)]];
        p.r.pitch *= rng_.range(0.95f, 1.05f);
    }
    push(std::move(p));
}
void Mixer::push(Play p) {
    std::lock_guard<std::mutex> g(pm_);
    uint32_t h = head_.load(std::memory_order_relaxed);
    if ((!p.pcm && !p.voice) || h - tail_.load(std::memory_order_acquire) >= RING) return;
    ring_[h % RING] = std::move(p);
    head_.store(h + 1, std::memory_order_release);
}
// One sentence: its recordings one after another, and what the mouth does meanwhile.
void Mixer::speak(const Asked& q) {
    uint32_t was = 0;
    { std::lock_guard<std::mutex> g(sm_); was = broken_[q.r.who]; }
    const double t0 = seconds();
    auto pcm = std::make_shared<Pcm>();
    auto mime = std::make_shared<voice::Mime>();
    pcm->rate = 0;
    for (const voice::Part& k : q.r.line->parts) {
        Pcm one;
        if (!takes_->decode(k.take, one) || one.channels != 1 || (pcm->rate && one.rate != pcm->rate)) { throat_.dropped.fetch_add(1); logf("a recording does not open: %d", k.take); continue; }
        pcm->rate = one.rate;
        voice::mime(reader_, std::string_view(q.r.line->text).substr(k.from, k.len), float(pcm->s.size()) / float(pcm->rate), float(one.s.size()) / float(one.rate), *mime);
        pcm->s.insert(pcm->s.end(), one.s.begin(), one.s.end());
        pcm->s.insert(pcm->s.end(), size_t(k.gap * float(pcm->rate)), 0);
    }
    const auto over = [&] { std::lock_guard<std::mutex> g(sm_); return broken_[q.r.who] != was; };
    const auto late = [&] { throat_.late.store(std::max(throat_.late.load() * 0.98f, float(seconds() - q.at))); };
    const auto out = [&](std::shared_ptr<std::atomic<int>> made) {
        Play p;
        p.r = q.r, p.r.line = nullptr, p.voice = true, p.pcm = pcm, p.mime = mime, p.gain = 1.6f, p.made = std::move(made);
        push(std::move(p));
    };
    if (q.r.line->parts.empty()) {                       // made on the spot: it is heard as soon as the first piece of it is there
        auto made = std::make_shared<std::atomic<int>>(0);
        pcm->rate = voice::Throat::RATE;
        if (live_.ready()) live_.speak(reader_, *q.r.line, pcm->s, *mime, [&](int n) {
            if (over()) return made->store(int(pcm->s.size()), std::memory_order_release), false;
            if (!made->exchange(n, std::memory_order_acq_rel)) late(), out(made);
            return true;
        });
        g_making.fetch_sub(1);
        if (!pcm->s.empty()) throat_.said.fetch_add(1, std::memory_order_relaxed), throat_.sound.store(throat_.sound.load() + float(pcm->s.size()) / float(pcm->rate)), throat_.spent.store(throat_.spent.load() + float(seconds() - t0));
        return;
    }
    if (pcm->s.empty()) return;
    throat_.said.fetch_add(1, std::memory_order_relaxed), throat_.sound.store(throat_.sound.load() + float(pcm->s.size()) / float(pcm->rate)), throat_.spent.store(throat_.spent.load() + float(seconds() - t0));
    late();
    if (!over()) out(nullptr);                             // (or it was broken off before the first sound)
}
void Mixer::talk() {
    for (;;) {
        Asked q;
        {
            std::unique_lock<std::mutex> g(sm_);
            scv_.wait(g, [&] { return stop_ || !lines_.empty(); });
            if (stop_) return;
            // the one he is listening to first, then whoever has waited longest; what has waited too long is over
            size_t best = 0;
            for (size_t i = 0; i < lines_.size(); i++) if (lines_[i].r.who == focus_.load(std::memory_order_relaxed)) { best = i; break; }
            // and one that only has to be taken out of its packet does not wait behind one that has to be made
            if (lines_[best].r.line->parts.empty() && lines_[best].r.who != focus_.load(std::memory_order_relaxed)) for (size_t i = 0; i < lines_.size(); i++) if (!lines_[i].r.line->parts.empty()) { best = i; break; }
            q = std::move(lines_[best]), lines_.erase(lines_.begin() + long(best)), throat_.waiting.store(int(lines_.size()));
        }
        speak(q);
    }
}
void Mixer::work() {
    for (;;) {
        SoundReq r;
        {
            std::unique_lock<std::mutex> g(m_);
            cv_.wait(g, [&] { return stop_ || !asked_.empty(); });
            if (stop_) return;
            r = asked_.front(), asked_.pop_front();
        }
        prepare(r);
    }
}
void Mixer::frame(const std::vector<SoundReq>& reqs, const Scene& s) {
    if (!bank_) return;
    for (int i = 0; i < int(Loop::Count); i++) loops_[i].store(s.loops[i], std::memory_order_relaxed);
    const float e[6] = {s.ear.x, s.ear.y, s.ear.z, s.right.x, s.right.y, s.right.z};
    for (int i = 0; i < 6; i++) ear_[i].store(e[i], std::memory_order_relaxed);
    muffle_.store(s.muffle, std::memory_order_relaxed), gain_.store(s.gain, std::memory_order_relaxed), site_.store(s.site, std::memory_order_relaxed);
    focus_.store(s.focus, std::memory_order_relaxed), zoom_.store(s.zoom, std::memory_order_relaxed);
    { std::lock_guard<std::mutex> g(wm_); spots_ = s.spots; }
    if (reqs.empty()) return;
    const double at = seconds();
    for (const SoundReq& r : reqs) {
        if (r.id == Snd::Count && r.clip == -2) {                              // breaks off: also what has not been made yet
            std::lock_guard<std::mutex> g(sm_);
            broken_[r.who]++;
            std::erase_if(lines_, [&](const Asked& q) { if (q.r.who != r.who) return false; if (q.r.line->parts.empty()) g_making.fetch_sub(1); return true; });
        }
        if (r.line) {
            const float dist = length(r.at - s.ear) / std::max(s.zoom, 0.2f);
            if ((r.line->parts.empty() && (!threaded_ || r.line->text.empty() || g_making.load(std::memory_order_acquire) < 0)) || std::exp(-sq(std::max(dist - 0.30f, 0.f) / 0.48f)) * r.gain < 0.004f) continue;      // too far away to hear a word of it
            if (!takes_ && !r.line->parts.empty()) continue;
            if (r.line->parts.empty()) g_making.fetch_add(1);
            if (!threaded_) { speak({r, at}); continue; }
            { std::lock_guard<std::mutex> g(sm_); lines_.push_back({r, at}); }
            scv_.notify_one();
        } else if (!threaded_) prepare(r);
        else {
            { std::lock_guard<std::mutex> g(m_); if (asked_.size() < 64) asked_.push_back(r); }
            cv_.notify_one();
        }
    }
}
Mouth Mixer::mouth(int who) const {
    Mouth m;
    for (const Said& s : said_) if (s.who.load(std::memory_order_relaxed) == who) if (const float l = s.level.load(std::memory_order_relaxed); l >= m.level) m = {l, s.lips.load(std::memory_order_relaxed), s.beat.load(std::memory_order_relaxed)};
    return m;
}
void Mixer::echo(float in, float& l, float& r) {
    float x[8], sum = 0;
    for (int i = 0; i < 8; i++) {
        float y = line_[i][pos_[i]];
        low_[i] += (y - low_[i]) * (1 - damp_);
        x[i] = low_[i] * std::pow(decay_, ECHO_MS[i] / 50.f), sum += x[i];
    }
    sum *= 0.25f;
    for (int i = 0; i < 8; i++) {
        line_[i][pos_[i]] = in + x[i] - sum;
        if (++pos_[i] >= line_[i].size()) pos_[i] = 0;
    }
    l += (x[0] + x[2] - x[4] + x[6]) * 0.5f, r += (x[1] - x[3] + x[5] + x[7]) * 0.5f;
}
// Six walls, each at its own distance, each a little duller than the last: this is what tells the ear how large the room is.
void Mixer::first(float in, float& l, float& r) {
    static constexpr float AWAY[6] = {1.0f, 1.27f, 1.61f, 1.93f, 2.37f, 2.9f};
    tap_[tapAt_] = in;
    const size_t n = tap_.size();
    for (int i = 0; i < 6; i++) {
        const float back = std::min(2 * size_ * AWAY[i] / 343 * RATE, float(n - 3));
        const size_t q = size_t(back);
        const float f = back - float(q), y = lerp(tap_[(tapAt_ + n - q) % n], tap_[(tapAt_ + n - q - 1) % n], f) * early_ / AWAY[i];
        (i & 1 ? r : l) += y, (i & 1 ? l : r) += y * 0.35f;
    }
    if (++tapAt_ >= n) tapAt_ = 0;
}
void Mixer::render(float* out, int frames) {
    const float dt = 1.f / RATE;
    if (tap_.empty()) tap_.assign(size_t(RATE / 4), 0);
    if (std::unique_lock<std::mutex> g(wm_, std::try_to_lock); g.owns_lock()) here_.assign(spots_.begin(), spots_.end());
    // ---- what is new
    uint32_t t = tail_.load(std::memory_order_relaxed), h = head_.load(std::memory_order_acquire);
    for (; t != h; t++) {
        Play p = std::move(ring_[t % RING]);
        ring_[t % RING] = {};
        int best = 0;
        float least = 1e9f;
        for (int i = 0; i < SOURCES; i++) {
            Source& s = src_[i];
            // nobody says two things at once
            if (s.on && p.voice && s.p.voice && s.p.r.who == p.r.who) s.fadeV = -1.f / (0.035f * RATE);
            float q = s.on ? std::max(s.l, s.r) * s.fade * (s.p.voice ? 1.5f : 1.f) + 1e-3f : 0;
            if (q < least) least = q, best = i;
        }
        if (!p.pcm) continue;
        src_[best] = {};
        src_[best].p = std::move(p), src_[best].on = true;
        const float far = length(src_[best].p.r.at - vec3{ear_[0].load(std::memory_order_relaxed), ear_[1].load(std::memory_order_relaxed), ear_[2].load(std::memory_order_relaxed)});
        src_[best].late = int(std::min(nature::late(far), 1.5f) * RATE);            // it has to get here first
        if (const Play& q = src_[best].p; q.r.from > 0) src_[best].at = std::min(double(q.r.from) * q.pcm->rate, double(std::max(q.pcm->frames() - 2, 0)));
    }
    tail_.store(t, std::memory_order_release);

    vec3 ear{ear_[0].load(std::memory_order_relaxed), ear_[1].load(std::memory_order_relaxed), ear_[2].load(std::memory_order_relaxed)};
    vec3 right{ear_[3].load(std::memory_order_relaxed), ear_[4].load(std::memory_order_relaxed), ear_[5].load(std::memory_order_relaxed)};
    const Hall& hall = HALLS[std::clamp(site_.load(std::memory_order_relaxed), 0, 4)];
    float k = std::min(1.f, float(frames) * dt * 3);
    wet_ += (hall.wet - wet_) * k, damp_ += (hall.damp - damp_) * k, decay_ += (std::pow(0.001f, 0.05f / hall.seconds) - decay_) * k, early_ += (hall.early - early_) * k, size_ += (hall.size - size_) * k;
    float muffle = muffle_.load(std::memory_order_relaxed), want = gain_.load(std::memory_order_relaxed), cut = std::exp(-2 * PI * lerp(19000.f, 700.f, sat(muffle)) * dt);
    for (int i = 0; i < frames * 2; i++) out[i] = 0;
    thread_local std::vector<float> send;
    send.assign(size_t(frames), 0);

    // ---- layers
    for (int i = 0; i < int(Loop::Count) && loaded_.load(std::memory_order_acquire); i++) {
        float to = loops_[i].load(std::memory_order_relaxed);
        if (i == int(Loop::Heart)) {
            if (to < 0.03f || !beat_) { heart_ = 0.9f; continue; }
            heart_ += float(frames) * dt * (62 + 95 * to) / 60;
            if (heart_ >= 1) {
                heart_ -= 1;
                for (Source& s : src_)
                    if (!s.on) { s = {}; s.p.pcm = beat_, s.p.gain = 0.25f + 0.75f * to, s.p.r.at = ear, s.p.r.pitch = 1 + 0.12f * to, s.on = true; break; }
            }
            continue;
        }
        const Pcm* p = layer_[i].get();
        to *= LAYER_GAIN[i];
        if (!p || (to < 1e-4f && layerNow_[i] < 1e-4f)) continue;
        float a = layerNow_[i], da = (to - a) / float(frames);
        int n = p->frames();
        double x = layerAt_[i], dx = double(p->rate) / RATE;
        for (int j = 0; j < frames; j++) {
            int q = int(x), q1 = q + 1 < n ? q + 1 : 0;
            float f = float(x - q), g = a / 32768.f;
            a += da;
            out[j * 2] += g * lerp(float(p->s[size_t(q * p->channels)]), float(p->s[size_t(q1 * p->channels)]), f);
            out[j * 2 + 1] += g * lerp(float(p->s[size_t(q * p->channels + p->channels - 1)]), float(p->s[size_t(q1 * p->channels + p->channels - 1)]), f);
            x += dx;
            if (x >= n) x -= n;
        }
        layerAt_[i] = x, layerNow_[i] = to;
    }

    // ---- single sounds
    const int focus = focus_.load(std::memory_order_relaxed);
    const float zoom = std::max(zoom_.load(std::memory_order_relaxed), 0.2f);
    for (int i = 0; i < SOURCES; i++) {
        Source& s = src_[i];
        if (!s.on) { said_[i].who.store(-1, std::memory_order_relaxed); continue; }
        if (s.p.voice && s.p.r.who >= 0) for (const Spot& w : here_) if (w.who == s.p.r.who) { s.spot = w, s.p.r.at = w.at, s.p.r.wall = w.wall; break; }
        const Pcm& p = *s.p.pcm;
        vec3 d = s.p.r.at - ear;
        float dist = length(d), reach = s.p.r.reach, near = 1 / (1 + sq(dist / reach)), side = dist > 0.02f ? clampf(dot(d, right) / dist, -1, 1) * std::min(1.f, dist * 3) : 0;
        // with the distance it gets less and less, and where nobody would hear it any more it is gone altogether
        const float far = s.p.voice ? 0.18f + 0.95f * near : 1.13f * near * (1 - smooth(7 * reach, 13 * reach, dist));
        float g = s.p.r.gain * s.p.gain * far * (s.p.r.wall > 1.5f ? 0.65f : s.p.r.wall > 0.5f ? 0.8f : 1.f), ang = (side * 0.8f + 1) * PI / 4;
        float gl = g * std::cos(ang) * 1.3f, gr = g * std::sin(ang) * 1.3f;
        if (s.p.voice) {
            // a voice carries as far as a small chest can push it: two hands away it is a murmur, across the room nothing
            const float hear = std::exp(-sq(std::max(dist / zoom - 0.30f, 0.f) / 0.48f)) * (s.p.r.who == focus || focus < 0 ? 1.f : 0.27f);
            gl *= hear, gr *= hear;
        }
        const Spot& w = s.spot;
        // How it gets here: turned away, behind fingers, under water, through a wall, over the distance. High sounds lose most of it every time.
        float hollow = 0, tone = 420, rings = 5, bend = 1, press = 1, wetness = 0.35f + 0.95f * sat(dist / 0.9f);
        if (s.p.voice) {
            const float hand = sat(w.hand), water = sat(w.water);
            if (s.p.r.wall > 1.5f) hollow = 0.75f, tone = 330, rings = 7;                                    // a carton hums along with whoever sits in it
            else if (hand > 0.3f) hollow = 0.55f * hand, tone = 560, rings = 3;
            if (water > 0.3f) hollow = 0.7f * water, tone = 260, rings = 4;
            if (w.shade > 0) { const float low = nature::shaded(w.shade, 500) * 1.7f; gl *= std::min(low, 1.f), gr *= std::min(low, 1.f); }        // only what is deep gets round it
            gl *= (1 - 0.35f * w.away) * (1 - 0.45f * hand) * (1 - 0.7f * water), gr *= (1 - 0.35f * w.away) * (1 - 0.45f * hand) * (1 - 0.7f * water);
            // whoever comes nearer sounds higher, whoever falls away lower; a blow drives the air out of it, and the voice jumps with it
            const float off = dist > 0.03f ? dot(w.v, d) / dist : 0, jolt = clampf(w.jolt, -4, 6);
            bend = 343.f / (343.f + clampf(off, -60, 60)) * (1 + 0.020f * jolt), press = clampf(1 + 0.16f * jolt, 0.25f, 1.7f), wetness *= 1 + 0.6f * w.away;
        }
        if (!s.p.voice) gl *= EFFECTS, gr *= EFFECTS;             // things are quiet beside voices
        if (s.fresh) s.l = gl, s.r = gr, s.fresh = false;
        float dl = (gl - s.l) / float(frames), dr = (gr - s.r) / float(frames);
        float top = s.p.r.wall > 1.5f ? 1300.f : s.p.r.wall > 0.5f ? 3400.f : lerp(17000.f, 5200.f, sat(dist / 2.5f));
        top = std::min(top, std::sqrt(2.0e9f / std::max(dist, 1.f)));              // the air itself swallows what is high, with the square of its pitch: 14 kHz are left after ten metres, 4.5 after a hundred
        if (s.p.voice) top = std::min(top, lerp(17000.f, 4200.f, sat(w.away))), top = (w.shade > 0 ? std::min(top, clampf(1.1f / std::sqrt(w.shade) * 60, 500.f, 5000.f)) : top) * (1 - 0.86f * sat(w.hand)), top = lerp(top, std::min(top, 480.f), sat(w.water));
        if (s.top <= 0) s.top = top, s.bend = bend, s.press = press;
        s.top += (top - s.top) * std::min(1.f, float(frames) * dt * 14);
        // two gentle slopes one after the other, and a hollow that answers at its own pitch
        const float reso = 2 * std::sin(PI * tone * dt), loss = 1 / rings, db = (bend - s.bend) / float(frames), dp = (press - s.press) / float(frames), slope = s.p.voice ? 1.f : 0.f;
        float a = std::exp(-2 * PI * s.top * dt), b = s.p.voice ? std::exp(-2 * PI * 210 * dt) : 0;
        float drive = 1 + 3.2f * s.p.r.rasp, back = 1 / std::tanh(drive * 0.6f) * 0.6f, peak = 0;
        const double dx0 = double(p.rate) / RATE * double(s.p.r.pitch);
        double dx = dx0;
        int n = p.frames(), c = p.channels;
        const int there = s.p.made ? s.p.made->load(std::memory_order_acquire) : n;
        for (int j = 0; j < frames; j++) {
            if (s.late > 0) { s.late--, s.l += dl, s.r += dr; continue; }
            int q = int(s.at);
            if (there < n && q + 3 >= there) break;                     // the rest of the sentence is on its way
            if (q + 1 >= n || s.fade <= 0) { s.on = false; break; }
            float f = float(s.at - q);
            auto S = [&](int e) { return float(p.s[size_t(std::clamp(e, 0, n - 1) * c)]); };
            float y0 = S(q - 1), y1 = S(q), y2 = S(q + 1), y3 = S(q + 2);
            float y = (y1 + 0.5f * f * (y2 - y0 + f * (2 * y0 - 5 * y1 + 4 * y2 - y3 + f * (3 * (y1 - y2) + y3 - y0)))) / 32768.f;
            if (s.p.voice) {
                y = lerp(y, std::tanh(y * drive) * back, sat(s.p.r.rasp));
                if (s.p.r.tremble > 0.02f) {                      // a throat that shakes: in loudness, and a little in pitch
                    const float w = float(s.at / double(p.rate)) * 2 * PI;
                    y *= 1 - 0.38f * s.p.r.tremble * (0.5f + 0.5f * std::sin(6.1f * w + 0.8f * std::sin(1.7f * w))), dx = dx0 * (1 + 0.018 * double(s.p.r.tremble) * double(std::sin(5.3f * w)));
                }
                float in = y;
                y = b * (s.hp + y - s.hpIn), s.hp = y, s.hpIn = in;          // small chests have no bass
                s.bend += db, s.press += dp, y *= s.press, y = s.press > 1.05f ? std::tanh(y * s.press) / s.press : y, dx *= double(s.bend);
                if (w.water > 0.3f) s.gulp += 2 * PI * (7 + 9 * w.water) * dt, y *= 1 - 0.45f * w.water * (0.5f + 0.5f * std::sin(s.gulp + 1.3f * std::sin(s.gulp * 0.37f)));      // it bubbles
                if (hollow > 0) s.ra += reso * s.rb, s.rb += reso * (y - s.ra - loss * s.rb), y = y * (1 - 0.6f * hollow) + s.rb * loss * 2.4f * hollow;
                peak = std::max(peak, std::fabs(y));
            }
            s.lp += (y - s.lp) * (1 - a);
            s.lq += (s.lp - s.lq) * (1 - a), y = lerp(s.lp, s.lq, slope) * s.fade;
            s.fade = std::min(1.f, s.fade + s.fadeV);
            s.l += dl, s.r += dr;
            out[j * 2] += y * s.l, out[j * 2 + 1] += y * s.r;
            send[size_t(j)] += y * (s.l + s.r) * 0.5f * wetness;
            s.at += dx;
        }
        if (s.p.voice) {
            uint8_t lips = 0;
            float beat = 0;
            if (s.p.mime) {                                                    // the mouth is a little ahead of the sound, as everywhere
                const float now = float(s.at / double(p.rate)) + 0.05f;
                for (const auto& k : s.p.mime->lips) { if (k.t > now) break; lips = k.lips; }
                for (float b : s.p.mime->beats) if (now > b - 0.02f && now < b + 0.35f) beat = std::max(beat, sat((now - b + 0.02f) / 0.08f) * sat((b + 0.35f - now) / 0.25f));
            }
            said_[i].who.store(s.on ? s.p.r.who : -1, std::memory_order_relaxed), said_[i].level.store(sat(peak * 2.6f), std::memory_order_relaxed), said_[i].lips.store(lips, std::memory_order_relaxed), said_[i].beat.store(beat, std::memory_order_relaxed);
        } else said_[i].who.store(-1, std::memory_order_relaxed);
        if (!s.on) s.p = {};
    }

    // ---- the room, the wall in between, and never too loud
    for (int j = 0; j < frames; j++) {
        gainNow_ += (want - gainNow_) * 0.0006f;
        float l = 0, r = 0;
        echo(send[size_t(j)] * 0.5f, l, r);
        l *= wet_ * 2.2f, r *= wet_ * 2.2f;
        first(send[size_t(j)], l, r);
        l += out[j * 2], r += out[j * 2 + 1];
        muffleL_ += (l - muffleL_) * (1 - cut), muffleR_ += (r - muffleR_) * (1 - cut);
        l = muffleL_ * gainNow_ * 1.5f, r = muffleR_ * gainNow_ * 1.5f;
        float pk = std::max(std::fabs(l), std::fabs(r)) * limit_;
        limit_ = pk > 0.89f ? limit_ * 0.89f / pk : std::min(1.f, limit_ + 6e-6f);
        out[j * 2] = clampf(l * limit_, -0.98f, 0.98f), out[j * 2 + 1] = clampf(r * limit_, -0.98f, 0.98f);
    }
}
}  // namespace audio
