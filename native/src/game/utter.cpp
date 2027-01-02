// From what one of them wants to say to the recordings of it, and how it sounds from where it stands.
#include <cmath>

#include "sim/nature.h"
#include "game/stage.h"

using namespace mind;

std::shared_ptr<const voice::Line> Stage::recorded(const Actor& a, std::string text) const {
    if (!takes || text.empty()) return nullptr;
    auto l = std::make_shared<voice::Line>();
    l->parts = takes->find(text);
    if (l->parts.empty()) return nullptr;
    l->text = std::move(text), l->sec = audio::Takes::length(takes, l->parts);
    return l;
}
uint32_t wordKey(std::string_view s);
// What it feels goes into the voice as it is, and as strongly as it is: for the sentences that are made on the spot. The recordings have it in them.
voice::State Stage::throat(const Actor& a) const {
    const Mind& m = a.e.mind;
    voice::State s;
    const auto most = [&](std::initializer_list<Emo> k) { float x = 0; for (Emo e : k) x = std::max(x, m.show(e)); return x; };
    const float felt[voice::MOODS] = {std::max(m.show(ANGER) * 0.8f, m.show(RAGE)), most({DISGUST, CONTEMPT}) * 0.8f, std::max(m.show(FEAR) * 0.85f, m.show(PANIC)), std::max(m.show(JOY), 0.7f * m.show(SWAGGER)), std::max({m.show(SADNESS), m.show(GRIEF), 0.9f * m.show(DESPAIR), 0.6f * m.show(SHAME)}), 0};
    float sum = 0, top = 0;
    for (int i = 0; i < voice::MOODS; i++) { const float x = smooth(0.22f, 1.0f, felt[i]); s.mood[i] = 6.0f * x, sum += x, top = std::max(top, x); }
    if (sum > 1.3f) for (float& x : s.mood) x *= 1.3f / sum;                           // two feelings at once share one throat
    const float pain = sat(a.agony.strain), tears = m.phys[TEARS], short_ = sat(1.3f * m.phys[BREATH] * (0.4f + 0.6f * m.phys[ADRENALINE]) + 0.8f * m.phys[FATIGUE] * m.phys[BREATH]);
    s.whisper = top < 0.7f && hushed(a) ? 0.9f : 0.f, s.tremble = sat(0.55f * m.show(FEAR) + 0.55f * m.show(PANIC) + 0.45f * tears + 0.35f * m.phys[TREMOR] - 0.14f);
    s.sob = sat(1.25f * (tears - 0.30f) + 0.35f * m.show(GRIEF) - 0.05f) * (tears > 0.15f ? 1.f : 0.f), s.gasp = sat(short_ + 0.6f * pain + 0.5f * a.agony.choke + 0.35f * m.show(PANIC) - 0.15f);
    s.strain = sat(pain + 0.35f * m.show(RAGE)), s.hoarse = sat(a.agony.hoarse), s.drowsy = sat(1.2f * (0.45f - m.phys[AWAKE]) + 0.4f * a.dying) * (1 - top), s.stammer = sat(1.1f * m.show(PANIC) + 0.6f * m.show(FEAR) * m.trait[JUMPY] + 0.4f * tears - 0.55f);
    return s;
}
// Says these words. What has not been recorded as it stands is said the way the script has it (clip), and that has been: nobody ever opens his mouth
// for nothing.
float Stage::utter(Actor& a, std::string text, int clip, float gain, Fx& fx) {
    std::shared_ptr<const voice::Line> l = recorded(a, text);
    // not recorded: it is made on the spot, unless others wait for that already or it is too far away for a word to be understood
    const int making = audio::g_making.load(std::memory_order_acquire);
    const bool near_ = a.held || length(foot(a) - watcher) < 1.6f;
    if (takes && takes->ready() && !l && clip >= 0 && (making < 0 || making > 1 || !near_)) {
        std::string own = words(clip);
        if ((l = recorded(a, own))) text = std::move(own), instead_++;
    }
    if (takes && takes->ready() && !l && making < 0) { unsaid_++; logf("nobody has recorded: %s", text.c_str()); return a.speaking = 0; }
    a.made = !l;
    std::rotate(a.mouthed.begin(), a.mouthed.end() - 1, a.mouthed.end()), a.mouthed[0] = {wordKey(text), lived_};
    a.clip = clip, a.words = std::move(text), a.turnT = 0, a.take++;
    const float can = a.e.speaks();
    if (can < 0.10f) return a.speaking = 0;                                             // no throat, no breath: the mouth moves, and nothing comes
    a.pitch = pitchOf(a);
    a.lasting = l ? l->sec : 0.35f + 0.046f * float(a.words.size()), a.speaking = a.lasting / a.pitch + (a.made ? 0.35f + 1.1f * float(std::max(making, 0)) : 0.f), a.loudness = gain * (a.held ? 1.1f : 0.85f) * (0.3f + 0.7f * can) * (hushed(a) ? 0.55f : 1.f);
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
    if (!r.line) { auto l = std::make_shared<voice::Line>(); l->text = a.words, l->sec = a.lasting, l->state = throat(a), l->seed = uint32_t(a.take) * 1664525u + uint32_t(a.e.id), r.tremble = sat(l->state.tremble + 0.5f * l->state.sob), r.line = std::move(l); }
    return r;
}
SoundReq Stage::inward(const Actor& a, const std::string& text, int clip) const {
    SoundReq r;
    r.line = recorded(a, text);
    if (!r.line && clip >= 0) r.line = recorded(a, words(clip));
    if (!r.line) { auto l = std::make_shared<voice::Line>(); l->text = text, l->state.mood[voice::SAD] = 1.4f, l->seed = uint32_t(a.e.seed), r.line = std::move(l); }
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
// All of them have one and the same voice, the first one (REQUIREMENTS 277, 579, 689): as high as it was recorded. Only a throat that is strained
// or hoarse just now bends it a little.
float Stage::pitchOf(const Actor& a) const { return 1 + 0.03f * a.agony.strain - 0.03f * a.agony.hoarse; }
