// From what one of them wants to say to how it sounds: the words, the throat it was born with, what its heart and its body do to it just now.
#include <cmath>

#include "game/stage.h"

using namespace mind;

// The habits of one throat. They come from the seed it was made with and from what it is like, and never change; only age and wounds are added (condition).
voice::Manner Stage::throat(const Actor& a) const {
    const Look& l = a.e.look;
    const auto& T = a.e.mind.trait;
    uint64_t h = a.e.seed * 0x9E3779B97F4A7C15ull + uint64_t(a.e.id) * 0xD6E8FEB86659FD93ull;
    const auto own = [&] { h = (h ^ h >> 29) * 0xBF58476D1CE4E5B9ull, h ^= h >> 32; return float(h >> 44) * 0x1p-20f; };        // 0 to 1, always the same for the same one
    const auto some = [&](float share) { const float x = own(), y = own(); return x < share ? 0.35f + 0.65f * y : 0.10f * y; };                // most have a little of it, a few are known for it
    voice::Manner m;
    m.voice = uint8_t(l.throat & 1);
    m.pace = clampf(1 + 0.16f * (T[IMPULSE] - T[PATIENT]) + 0.10f * (T[VIGOUR] - T[LAZY]) + 0.05f * (T[TALKATIVE] - 0.5f) + 0.10f * (own() - 0.5f), 0.84f, 1.20f);
    m.breathy = sat(0.7f * some(0.18f) * (1.2f - T[LOUD]) + 0.25f * (T[COWARD] - 0.5f));
    m.creak = sat(0.8f * some(0.16f) + 0.35f * l.rasp - 0.15f), m.hiss = 1.6f * (own() - 0.5f), m.nasal = 0.8f * some(0.16f), m.dark = 1.2f * (own() - 0.5f) + 0.5f * (T[DOMINANT] - 0.5f);
    m.drawl = sat(some(0.20f) * 0.8f + 0.5f * (T[LAZY] - 0.5f)), m.clip = m.drawl > 0.3f ? 0.f : sat(some(0.2f) + 0.5f * (T[TEMPER] - 0.6f));
    m.even = clampf(1.4f * (0.5f - T[DRAMA]) + 0.6f * (own() - 0.5f), -1, 1), m.pauses = clampf(0.55f + 0.75f * T[PATIENT] + 0.5f * (own() - 0.5f), 0.4f, 1.6f);
    return m;
}
// What it feels goes into the voice as it is, and as strongly as it is; what the sentence was meant to sound like only colours it.
voice::State Stage::condition(const Actor& a, int style, float weight, int loud) const {
    const Mind& m = a.e.mind;
    voice::State s;
    const auto most = [&](std::initializer_list<Emo> k) { float x = 0; for (Emo e : k) x = std::max(x, m.show(e)); return x; };
    const float felt[voice::MOODS] = {std::max(m.show(ANGER) * 0.8f, m.show(RAGE)), most({DISGUST, CONTEMPT}) * 0.8f, std::max(m.show(FEAR) * 0.85f, m.show(PANIC)), std::max(m.show(JOY), 0.7f * m.show(SWAGGER)), std::max({m.show(SADNESS), m.show(GRIEF), 0.9f * m.show(DESPAIR), 0.6f * m.show(SHAME)}), 0};
    float sum = 0, top = 0;
    for (int i = 0; i < voice::MOODS; i++) {
        const float x = smooth(0.22f, 1.0f, felt[i]);
        s.mood[i] = 7.5f * x, sum += x, top = std::max(top, x);
    }
    if (sum > 1.3f) for (float& x : s.mood) x *= 1.3f / sum;                           // two feelings at once share one throat
    if (style > 0 && style <= voice::MOODS) s.mood[style - 1] += weight * (0.75f - 0.45f * top);
    const float pain = sat(a.agony.strain), tears = m.phys[TEARS], short_ = sat(1.3f * m.phys[BREATH] * (0.4f + 0.6f * m.phys[ADRENALINE]) + 0.8f * m.phys[FATIGUE] * m.phys[BREATH]);
    s.whisper = loud < 1 && top < 0.7f && hushed(a) ? 0.9f : loud == 2 ? 0.22f : 0.f;
    s.tremble = sat(0.55f * m.show(FEAR) + 0.55f * m.show(PANIC) + 0.45f * tears + 0.35f * m.phys[TREMOR] - 0.14f);
    s.sob = sat(1.25f * (tears - 0.30f) + 0.35f * m.show(GRIEF) - 0.05f) * (tears > 0.15f ? 1.f : 0.f);
    s.gasp = sat(short_ + 0.6f * pain + 0.5f * a.agony.choke + 0.35f * m.show(PANIC) - 0.15f), s.strain = sat(pain + 0.35f * m.show(RAGE)), s.hoarse = sat(a.agony.hoarse + 0.55f * (1 - a.e.speaks()) + 0.4f * a.e.look.rasp - 0.12f);
    s.drowsy = sat(1.2f * (0.45f - m.phys[AWAKE]) + 0.5f * (m.phys[SLEEPDEBT] - 0.6f) + 0.4f * a.dying) * (1 - top);
    s.stammer = sat(1.1f * m.show(PANIC) + 0.6f * m.show(FEAR) * m.trait[JUMPY] + 0.4f * tears - 0.55f), s.muffled = sat(1.1f * (0.75f - a.e.organs.works(anat::O_TONGUE)) + (a.a.chew > 0 ? 0.4f : 0.f));
    return s;
}
// A sentence as it is written has a comma after nearly every word. Nobody stops that often who is not out of breath.
std::string Stage::phrased(const Actor& a, std::string_view text) const {
    static constexpr std::string_view COMMA = "、", LINKS[] = {"が", "は", "を", "に", "で", "の", "も", "と", "へ", "から", "まで", "って", "い", "く", "な"}, KEEPS[] = {"んで", "って、", "ので", "けど", "たら", "なら", "ても", "から", "って", "ないで"};
    const auto ends = [&](size_t at, std::string_view w) { return at >= w.size() && text.substr(at - w.size(), w.size()) == w; };
    const float slow = clampf(0.10f + 0.35f * a.e.mind.trait[PATIENT] + 0.5f * a.e.mind.phys[TEARS] + 0.4f * a.e.mind.phys[FATIGUE], 0, 0.9f);
    std::string out;
    size_t since = 0;
    uint32_t h = uint32_t(a.e.id) * 2654435761u;
    for (size_t i = 0; i < text.size();) {
        if (text.substr(i, COMMA.size()) != COMMA) { const size_t n = uint8_t(text[i]) < 0x80 ? 1 : uint8_t(text[i]) < 0xE0 ? 2 : uint8_t(text[i]) < 0xF0 ? 3 : 4; out.append(text.substr(i, n)), i += n, since += n; continue; }
        bool link = false, keep = false;
        for (std::string_view w : LINKS) link |= ends(i, w);
        for (std::string_view w : KEEPS) keep |= ends(i, w);
        h = (h ^ uint32_t(i)) * 16777619u;
        const float roll = float((h >> 8) & 0xFFFF) / 65536.f;
        if (!(link && since >= 6 && since < 45) || roll < (keep ? 0.45f + 0.5f * slow : slow)) out.append(COMMA), since = 0;
        i += COMMA.size();
    }
    return out;
}
// Whoever hides, plans something or stands among sleepers does not want everybody to hear it.
bool Stage::hushed(const Actor& a) const {
    if (a.held || a.e.mind.show(RAGE) > 0.4f) return false;
    if (a.will.busy && (a.will.now.deed == will::D_HIDE || a.will.now.deed == will::D_PLOT)) return true;
    int asleep = 0;
    for (auto& k : actors) if (k.get() != &a && !k->hidden && !k->e.dead && k->body >= 0 && a.body >= 0 && k->e.mind.phys[AWAKE] < 0.2f && length(foot(*k) - foot(a)) < 0.10f && ++asleep >= 2) return true;
    return false;
}
// How long it will take, before a sound of it is made: whoever listens waits for so long.
float Stage::lasts(const std::string& text, const voice::Manner& m, const voice::State& s, float pace) const {
    voice::Spoken p;
    if (!reader || !reader->read(text, p)) return 0.35f + 0.055f * float(text.size()) / pace;
    float t = voice::natural(p, m.pace * pace * (1 - 0.22f * s.drowsy) * (1 + 0.10f * s.gasp));
    return t * (1 + 0.12f * s.sob + 0.10f * s.gasp + 0.10f * s.stammer);
}
uint32_t wordKey(std::string_view s);
float Stage::utter(Actor& a, std::string text, int clip, float gain, Fx& fx) {
    const audio::Clip* c = clip >= 0 && bank ? &(*bank)[clip] : nullptr;
    std::rotate(a.mouthed.begin(), a.mouthed.end() - 1, a.mouthed.end()), a.mouthed[0] = {wordKey(text), lived_};
    a.clip = clip, a.words = phrased(a, text), a.turnT = 0;
    const float can = a.e.speaks();
    if (can < 0.10f) return a.speaking = 0;                                             // no throat, no breath: the mouth moves, and nothing comes
    const voice::Manner m = throat(a);
    a.sounds = condition(a, c ? c->style : 0, c ? c->weight : 0, c ? c->loud : 0), a.take = a.take * 1664525u + 1013904223u + uint32_t(a.e.id), a.paced = c ? c->pace : 1;
    a.pitch = pitchOf(a) * a.e.mind.why.range(0.985f, 1.015f);
    a.lasting = lasts(a.words, m, a.sounds, a.paced), a.speaking = a.lasting / a.pitch, a.loudness = gain * (a.held ? 1.1f : 0.85f) * (0.3f + 0.7f * can);
    a.breath = a.speaking + (a.held || a.place == AT_PRESS ? a.e.mind.why.pause(0.5f, 1.5f) : a.e.mind.why.pause(0.15f, 0.6f));
    voicesUp_ += 1;
    fx.sounds.push_back(aloud(a, 0));
    return a.speaking;
}
// The same words in the same breath: also when the game was put away in the middle of them.
SoundReq Stage::aloud(const Actor& a, float from) const {
    SoundReq r;
    r.clip = a.clip, r.at = restToWorld(a, {0, 52, 9}), r.gain = a.loudness, r.who = a.e.id, r.pitch = a.pitch, r.from = from, r.wall = a.place == AT_BOX && a.hidden ? 2 : wall;
    auto l = std::make_shared<voice::Line>();
    l->text = a.words, l->manner = throat(a), l->manner.pace *= a.paced, l->state = a.sounds, l->sec = a.lasting, l->seed = a.take;
    r.line = std::move(l);
    return r;
}
SoundReq Stage::inward(const Actor& a, const std::string& text, int clip) const {
    SoundReq r;
    auto l = std::make_shared<voice::Line>();
    l->text = phrased(a, text), l->manner = throat(a), l->manner.pace *= 0.92f, l->manner.breathy = std::max(l->manner.breathy, 0.35f), l->state.mood[voice::SAD] = 1.6f, l->state.gasp = 0.15f, l->seed = uint32_t(std::hash<std::string>()(text)) ^ uint32_t(a.e.seed);
    if (clip >= 0 && bank) { const audio::Clip& c = (*bank)[clip]; if (c.style) l->state.mood[c.style - 1] += 0.6f * c.weight; }
    l->sec = lasts(l->text, l->manner, l->state, 1), r.clip = clip, r.pitch = pitchOf(a), r.who = a.e.id, r.line = std::move(l);
    return r;
}
// Small throats: a little higher than people, the old ones deeper and rougher again.
float Stage::pitchOf(const Actor& a) const {
    const Look& l = a.e.look;
    return (1.05f + 0.5f * (l.voice - 1) + 0.06f * float(l.throat >> 1)) * (1 - 0.07f * a.e.mind.stiff()) * (1 + 0.05f * a.agony.strain - 0.05f * a.agony.hoarse);
}
