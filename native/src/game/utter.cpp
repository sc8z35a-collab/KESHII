// From what one of them wants to say to the recordings of it, and how it sounds from where it stands.
#include <cmath>

#include "sim/nature.h"
#include "game/stage.h"

using namespace mind;

std::shared_ptr<const voice::Line> Stage::recorded(const Actor& a, std::string text) const {
    if (!takes || text.empty()) return nullptr;
    auto l = std::make_shared<voice::Line>();
    l->parts = takes->find(text, a.e.look.voiceOf());
    if (l->parts.empty()) return nullptr;
    l->text = std::move(text), l->sec = audio::Takes::length(takes, l->parts);
    return l;
}
uint32_t wordKey(std::string_view s);
// Says these words. What has not been recorded as it stands is said the way the script has it (clip), and that has been: nobody ever opens his mouth
// for nothing.
float Stage::utter(Actor& a, std::string text, int clip, float gain, Fx& fx) {
    std::shared_ptr<const voice::Line> l = recorded(a, text);
    if (takes && takes->ready() && !l && clip >= 0) {
        std::string own = words(clip);
        if ((l = recorded(a, own))) text = std::move(own), instead_++;
    }
    if (takes && takes->ready() && !l) { unsaid_++; logf("nobody has recorded: %s", text.c_str()); return a.speaking = 0; }
    std::rotate(a.mouthed.begin(), a.mouthed.end() - 1, a.mouthed.end()), a.mouthed[0] = {wordKey(text), lived_};
    a.clip = clip, a.words = std::move(text), a.turnT = 0, a.take++;
    const float can = a.e.speaks();
    if (can < 0.10f) return a.speaking = 0;                                             // no throat, no breath: the mouth moves, and nothing comes
    a.pitch = pitchOf(a) * a.e.mind.why.range(0.985f, 1.015f);
    a.lasting = l ? l->sec : 0.35f + 0.055f * float(a.words.size()), a.speaking = a.lasting / a.pitch, a.loudness = gain * (a.held ? 1.1f : 0.85f) * (0.3f + 0.7f * can) * (hushed(a) ? 0.55f : 1.f);
    a.breath = a.speaking + (a.held || a.place == AT_PRESS ? a.e.mind.why.pause(0.5f, 1.5f) : a.e.mind.why.pause(0.15f, 0.6f));
    voicesUp_ += 1;
    fx.sounds.push_back(aloud(a, 0));
    return a.speaking;
}
// What lies between its mouth and the ear, and what its body goes through while it speaks.
audio::Spot Stage::mouthOf(const Actor& a, vec3 ear) const {
    audio::Spot w;
    const phys::Body& b = phys.bodies[size_t(a.body)];
    w.who = a.e.id, w.at = restToWorld(a, {0, 52, 9}), w.v = b.v, w.wall = a.place == AT_BOX && a.hidden ? 2 : wall;
    const vec3 to = ear - w.at;
    w.away = sat(0.5f - 0.65f * dot(normalize(to + vec3{0, 1e-5f, 0}), body::dirWorld(a.g, {0, 0, 1})));
    // fingers round its chest: they take some of it away, and all but the loudest when they press
    if (a.held) w.hand = 0.12f + 0.55f * sat(-10 * a.stretch);
    w.water = a.under, w.jolt = a.jolt;
    // something solid in between: the way round it is longer, and only the deep part of a voice takes it
    const float far = length(to);
    auto free = [&](vec3 p, vec3 q) {
        const float l = length(q - p);
        return l < 0.02f || phys.cast(p, (q - p) / l, l, [&](int i) { return phys.statics[size_t(i)].id != ST_GLASS; }) < 0;
    };
    if (!a.held && a.place != AT_BOX && far > 0.05f && !free(w.at, ear)) {
        const vec3 mid = lerp(w.at, ear, std::min(0.10f / far, 0.5f)), side = normalize(cross(to, vec3{0, 1, 0}) + vec3{1e-5f, 0, 0});
        w.shade = 0.30f;
        for (float h : {0.03f, 0.08f, 0.18f}) for (vec3 d : {vec3{0, 1, 0}, side, side * -1.f}) {
            const vec3 m = mid + d * h;
            if (const float more = length(m - w.at) + length(ear - m) - far; more < w.shade && free(w.at, m) && free(m, ear)) w.shade = more;
        }
        w.shade = std::max(w.shade, 0.0005f);
    }
    return w;
}
// The same words in the same breath: also when the game was put away in the middle of them.
SoundReq Stage::aloud(const Actor& a, float from) const {
    SoundReq r;
    r.clip = a.clip, r.at = restToWorld(a, {0, 52, 9}), r.gain = a.loudness, r.who = a.e.id, r.pitch = a.pitch, r.from = from, r.wall = a.place == AT_BOX && a.hidden ? 2 : wall;
    r.line = recorded(a, a.words);
    if (!r.line) { auto l = std::make_shared<voice::Line>(); l->text = a.words, l->sec = a.lasting, r.line = std::move(l); }
    return r;
}
SoundReq Stage::inward(const Actor& a, const std::string& text, int clip) const {
    SoundReq r;
    r.line = recorded(a, text);
    if (!r.line && clip >= 0) r.line = recorded(a, words(clip));
    if (!r.line) r.line = std::make_shared<voice::Line>();
    r.clip = clip, r.pitch = pitchOf(a), r.who = a.e.id;
    return r;
}
// Whoever hides, plans something or stands among sleepers does not want everybody to hear it.
bool Stage::hushed(const Actor& a) const {
    if (a.held || a.e.mind.show(RAGE) > 0.4f) return false;
    if (a.will.busy && (a.will.now.deed == will::D_HIDE || a.will.now.deed == will::D_PLOT)) return true;
    int asleep = 0;
    for (auto& k : actors) if (k.get() != &a && !k->hidden && !k->e.dead && k->body >= 0 && a.body >= 0 && k->e.mind.phys[AWAKE] < 0.2f && length(foot(*k) - foot(a)) < 0.10f && ++asleep >= 2) return true;
    return false;
}
// Small throats: a little higher than people, the old ones deeper and rougher again.
float Stage::pitchOf(const Actor& a) const {
    const Look& l = a.e.look;
    return (1.05f + 0.5f * (l.voice - 1) + 0.06f * float(l.throat >> 2)) * (1 - 0.07f * a.e.mind.stiff()) * (1 + 0.05f * a.agony.strain - 0.05f * a.agony.hoarse);
}
