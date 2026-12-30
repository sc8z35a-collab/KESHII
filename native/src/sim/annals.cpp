#include "sim/annals.h"

#include <algorithm>

#include "core/math.h"
#include "sim/mind.h"

namespace mind {
void Annals::sum(const Trace& t, float k) {
    const float w = k * float(t.weight) / 255 * float(t.valence) / 100;
    for (const int id : {t.who, t.src != Trace::Own ? -1 : t.whom}) if (id >= 0) {
        auto r = std::find_if(regard.begin(), regard.end(), [&](const Regard& q) { return q.id == id; });
        if (r == regard.end()) regard.push_back({id}), r = regard.end() - 1, r->first = t.at;
        (w > 0 ? r->good : r->bad) += std::fabs(w), r->last = std::max(r->last, t.at), r->n++;
        break;
    }
    if (t.place != Trace::DARK) { auto& m = w > 0 ? home : dread; float& x = m[t.place / 32 & 3][t.place & 31]; x += std::fabs(w) * (1 - 0.6f * sat(x / 3)); }
}
int Annals::note(const Trace& t, int cue) {
    lived++;
    // the same thing, a moment ago
    for (size_t k = 0; k < std::min<size_t>(log.size(), 48); k++) {
        Trace& o = log[log.size() - 1 - k];
        if (t.at - o.at > 60) break;
        if (!o.same(t) || o.src != t.src) continue;
        if (o.times < 255) o.times++;
        const uint8_t was = o.weight;
        o.weight = uint8_t(std::min(255, std::max<int>(o.weight, t.weight) + 1)), o.place = o.place == Trace::DARK ? t.place : o.place;
        if (std::abs(t.valence) > std::abs(o.valence)) o.valence = t.valence;
        Trace d = t;
        d.weight = uint8_t(std::max(o.weight - was, 0) + t.weight / 6), sum(d, 1);
        return int(log.size() - 1 - k);
    }
    if (log.size() >= CAP) condense();
    log.push_back(t), sum(t, 1);
    if (cue >= 0 && cue < int(scar.size()) && t.src == Trace::Own) {
        const float bad = float(t.weight) / 255 * std::max(-float(t.valence), 0.f) / 100, good = float(t.weight) / 255 * std::max(float(t.valence), 0.f) / 100;
        float& s = scar[size_t(cue)];
        if (bad > 0.42f) s = sat(s + 0.55f * (bad - 0.30f) * (1 - 0.6f * s));      // only what was terrible leaves one
        else s *= 1 - 0.05f * good;                                                // and every time it goes well helps a little
    }
    return int(log.size()) - 1;
}
int Annals::learn(const Trace& t, float faith, int cue) {
    if (const int k = find(t); k >= 0) {                                           // it knows of that; now it knows more
        Trace& o = log[size_t(k)];
        if (o.place == Trace::DARK) o.place = t.place;
        if (o.end == Trace::DARK) o.end = t.end;
        if (o.src == Trace::Told && o.weight < 240) o.weight = uint8_t(o.weight + 6);
        return k;
    }
    Trace n = t;
    n.src = Trace::Told, n.recalls = 0, n.times = 1, n.weight = uint8_t(clampf(float(t.weight) * faith, 8, 255));
    lived++;
    if (log.size() >= CAP) condense();
    log.push_back(n), sum(n, 0.45f);
    if (cue >= 0 && cue < int(scar.size()) && t.valence < -50) scar[size_t(cue)] = sat(scar[size_t(cue)] + 0.05f * faith * float(t.weight) / 255);      // one can be frightened by a story
    return int(log.size()) - 1;
}
int Annals::find(const Trace& t, uint32_t within) const {
    for (size_t k = log.size(); k-- > 0;) {
        const Trace& o = log[k];
        if (o.at + 8 * within < t.at) { if (log.size() - k > 4096) break; continue; }
        if (o.same(t) && (o.at > t.at ? o.at - t.at : t.at - o.at) <= within) return int(k);
    }
    return -1;
}
int Annals::recall(uint32_t now, int place, int who, int what, const Reason& why, float least) const {
    int best = -1;
    float top = least;
    // a long life has more to go through than one thought: the recent past, and as much again from all the rest
    const size_t n = log.size(), near = std::min<size_t>(n, 1500), far = n - near, step = std::max<size_t>(1, far / 1500);
    size_t shift = far ? size_t(why.turn(int(step))) : 0;
    for (size_t q = 0; q < near + far / step; q++) {
        const size_t k = q < near ? n - 1 - q : shift + (q - near) * step;
        if (k >= n) break;
        const Trace& t = log[k];
        if (place >= 0 && t.place != place) continue;
        if (who != -2 && t.who != who && t.whom != who) continue;
        if (what && t.what != what) continue;
        const float age = float(now > t.at ? now - t.at : 0) / 1000;
        float s = float(t.weight) * (0.55f + 0.45f / (1 + 0.25f * age)) * (t.src == Trace::Own ? 1.f : t.src == Trace::Saw ? 0.8f : 0.6f) * (1 + 0.05f * float(std::min<int>(t.times, 8)));
        s *= (0.55f + 0.9f * why.lean(uint32_t(k) * 0x9E3779B1u + t.at)) / (1 + 0.22f * float(t.recalls));
        if (s > top) top = s, best = int(k);
    }
    return best;
}
// Full: of all the small things of long ago the least are let go. What has been summed up from them stays.
void Annals::condense() {
    std::vector<float> v(log.size());
    const float now = float(log.back().at);
    for (size_t i = 0; i < log.size(); i++) v[i] = float(log[i].weight) * (1 + 0.15f * float(log[i].recalls)) * (log[i].src == Trace::Own ? 1.f : 0.75f) + 40 / (1 + (now - float(log[i].at)) / 4000);
    std::vector<float> s = v;
    const size_t cut = log.size() / 5;
    std::nth_element(s.begin(), s.begin() + long(cut), s.end());
    size_t k = 0, gone = 0;
    for (size_t i = 0; i < log.size(); i++) if (v[i] > s[cut] || gone >= cut) log[k++] = log[i]; else gone++;
    log.resize(k);
}
void Annals::night(float resilience) {
    for (float& s : scar) s *= 1 - (0.004f + 0.022f * resilience);
    for (auto& p : dread) for (float& x : p) x *= 0.975f;
    for (auto& p : home) for (float& x : p) x *= 0.985f;
    for (size_t k = log.size(); k-- > 0 && log.size() - k < 3000;) if (log[k].recalls) log[k].recalls = uint8_t(log[k].recalls * 3 / 4);
}
}  // namespace mind
