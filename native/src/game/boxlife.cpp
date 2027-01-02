// Life in the open carton: shoulder to shoulder, the best place there is, and every one of them takes it differently.
#include "game/stage.h"

using namespace mind;
using namespace phys;


void Stage::boxLife(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (a.hidden || m.out() || m.ordeal.rules() || a.air) return;
    a.idle -= dt;
    // the lid comes down
    if (boxLid > 0.25f && boxLid < 0.9f && a.e.mind.why.builds(dt * 0.7f)) {
        const bool dread = m.trait[CLAUSTRO] + m.trait[COWARD] > 1.0f;
        if (a.speaking <= 0) talk(a, Topic::BoxLid, 0.6f, fx);
        act(a, dread ? Act::KnockUp : a.e.mind.why.due(0.5f) ? Act::Wave : Act::ArmOverBrow, restToWorld(a, {0, 80, 14}), 1.3f, 1.4f), a.idle = a.e.mind.why.pause(1, 2);
        return;
    }
    if (a.idle > 0 || (ring_.kind >= 0 && (a.e.id == ring_.lead || std::find(ring_.ids.begin(), ring_.ids.end(), a.e.id) != ring_.ids.end()))) return;
    a.idle = a.e.mind.why.pause(0.9f, 3.2f) * (1.35f - 0.5f * m.trait[VIGOUR]) * (m.phys[FATIGUE] > 0.7f ? 1.6f : 1.f);

    std::array<Actor*, 12> in{};
    int n = 0;
    Actor *near = nullptr, *left = nullptr, *line = nullptr, *crying = nullptr;
    float dn = 1e9f;
    for (auto& k : actors) {
        if (k.get() == &a || k->e.dead) continue;
        if (k->place == AT_BOX) {
            if (n < 12) in[size_t(n++)] = k.get();
            const float d = length(foot(*k) - foot(a));
            if (d < dn) dn = d, near = k.get();
            if (k->e.mind.phys[TEARS] > 0.35f || k->e.mind.emo[FEAR] > 0.55f) if (d < 0.075f) crying = k.get();
        } else if (!k->hidden) {
            if (bond(a, k->e.id) > 0.3f) left = k.get();
            if (!line || k->e.mind.why.due(0.3f)) line = k.get();
        }
    }
    if (near && dn > 0.075f) near = nullptr;
    const Relation* rn = near ? m.knows(near->e.id) : nullptr;
    const float like = rn ? rn->like + 0.5f * rn->bond : 0, joy = std::max(m.emo[JOY], m.emo[HOPE]), fear = std::max(m.show(FEAR), m.show(PANIC)), sad = std::max(m.emo[SADNESS], m.emo[GRIEF]);
    const bool hands = e.hands() > 0, closeHand = hand_.there && length(hand_.p - shoulder(a)) < 0.10f, fierce = closeHand && menaced(a);
    auto T = [&](Trait t) { return m.trait[t]; };
    auto eyes = [&](Actor& k) { return restToWorld(k, {0, 55, 8}); };
    auto look = [&](vec3 p, float sec = 1.4f) { a.regard = p, a.regardT = sec; };
    auto lean = [&](float x, float y, float z = 0) { a.order.lean = {x, y, z}; };
    auto hop = [&](float v) { Body& b = phys.bodies[size_t(a.body)]; b.wake(), b.v += a.upAxis * v, fx.play(Snd::Card, foot(a), 0.10f + 0.2f * v, rng.range(1, 1.3f)); };
    auto toward = [&](Actor& k) { return dot(foot(k) - foot(a), a.g.r0) > 0 ? 1.f : -1.f; };
    auto answer = [&](Actor& k, Topic t, float wait = 1.6f) { if (k.speaking <= 0) answers_.push_back({wait, k.e.id, e.id, t, 0.5f}); };
    auto back = [&](Actor& k, Act g, float sec = 1.4f) { if (k.e.hands() && k.order.left <= 0.1f) act(k, g, eyes(a), 1.1f, sec); k.regard = eyes(a), k.regardT = sec, k.idle = std::max(k.idle, sec); };
    const bool quiet = a.speaking <= 0 && (a.said != Topic::Count || a.e.mind.why.due(0.7f));
    auto words = [&](Topic t, float force = 0.5f) { return quiet && talk(a, t, force, fx); };

    // Whatever suits it best right now, with some luck; not the same thing twice running.
    enum Bit { Cheer, HighFive, PeekOver, WaveBye, Gloat, Elbow, Calm, HugHim, Whisper, Pray, Count, Drum, Sing, Shiver, PushLid, CryFor, Yawn, Hop, Protest, HandShy, Thanks, Dream, Where, Wait, Proud, Groom, Lean, ThumbUp, Chat, BITS };
    std::array<float, BITS> v{};
    v[Cheer] = 0.9f * joy + 0.4f * T(LOUD) - 0.6f * fear - (m.contrary ? 2 : 0);
    v[HighFive] = near && hands && near->e.hands() ? 0.55f * joy + 0.5f * T(SOCIAL) + 0.4f * like : -1;
    v[PeekOver] = 0.35f + 0.5f * T(CURIOUS);
    v[WaveBye] = line && hands ? 0.35f * joy + 0.35f * T(SOCIAL) + (left ? 0.5f : 0.f) : -1;
    v[Gloat] = line ? 0.7f * m.scum() + 0.4f * T(VAIN) - 0.6f * T(EMPATHY) : -1;
    v[Elbow] = near ? 0.55f * T(TOUCHY) + 0.4f * T(SELFISH) + 0.5f * m.emo[ANGER] - 0.6f * like + 0.05f * float(n) - 0.35f : -1;
    v[Calm] = crying && hands ? 0.6f + 0.8f * T(EMPATHY) - 0.5f * T(SELFISH) : -1;
    v[HugHim] = near && hands && like > 0.25f ? 0.3f + 0.6f * like + 0.3f * T(EMPATHY) : -1;
    v[Whisper] = near ? 0.35f * T(TALKATIVE) + 0.35f * T(DECEIT) + 0.2f * like : -1;
    v[Pray] = hands ? 0.7f * T(SUPERSTITIOUS) + 0.4f * fear - 0.2f : -1;
    v[Count] = hands && n > 2 ? 0.35f * T(CLEVER) + 0.3f * T(OBSESSIVE) : -1;
    v[Drum] = hands ? 0.45f * m.emo[BOREDOM] + 0.3f * T(IMPULSE) - 0.3f * T(PATIENT) + 0.1f : -1;
    v[Sing] = 0.4f * joy + 0.35f * T(HUMOUR) - 0.6f * fear - 0.3f * sad;
    v[Shiver] = 0.9f * fear - 0.1f;
    v[PushLid] = hands ? 0.9f * T(CLAUSTRO) * (0.3f + fear) + 0.03f * float(n) - 0.35f : -1;
    v[CryFor] = left ? 0.55f + 0.4f * T(TEARFUL) + 0.3f * sad : -1;
    v[Yawn] = 0.8f * m.phys[FATIGUE] + 0.25f * T(LAZY) - 0.4f * fear - 0.2f;
    v[Hop] = 0.6f * joy + 0.45f * T(VIGOUR) - 0.6f * m.phys[FATIGUE] - 0.4f * T(LAZY);
    v[Protest] = m.contrary ? 1.6f : -1;
    v[HandShy] = fierce ? 1.0f + 0.6f * T(COWARD) - 0.6f * m.belief[B_HAND_KIND] : -1;
    v[Thanks] = closeHand || a.e.mind.why.due(0.15f) ? 0.4f * T(POLITE) + 0.45f * m.belief[B_HAND_KIND] + 0.2f * joy : -1;
    v[Dream] = 0.4f * T(OPTIMIST) + 0.35f * m.emo[HOPE];
    v[Where] = 0.4f * T(CURIOUS) + 0.25f * m.emo[INTEREST] + 0.2f * fear;
    v[Wait] = 0.55f * m.emo[BOREDOM] + 0.35f * (1 - T(PATIENT)) - 0.1f;
    v[Proud] = hands ? 0.5f * T(PRIDE) + 0.4f * T(VAIN) + 0.2f * joy - 0.35f : -1;
    v[Groom] = hands ? 0.45f * T(CLEAN) + 0.3f * T(VAIN) + 0.4f * a.e.sleeve.dirt : -1;
    v[Lean] = near ? 0.3f * like + 0.4f * m.phys[FATIGUE] : -1;
    v[ThumbUp] = hands && line ? 0.35f * T(BRAVADO) + 0.35f * T(HUMOUR) + 0.2f * joy : -1;
    v[Chat] = near && quiet ? 0.35f + 0.4f * T(TALKATIVE) : -1;
    int best = PeekOver;
    float top = -1e9f;
    for (int i = 0; i < BITS; i++) if (const float k = v[size_t(i)] + 0.42f * a.e.mind.why.range(0, 1) - (i == a.marks ? 0.8f : 0.f); v[size_t(i)] > -0.9f && k > top) top = k, best = i;
    a.marks = best;
    const vec3 s = shoulder(a), up = restToWorld(a, {0, 82, 16});
    switch (best) {
        case Cheer:
            act(a, a.e.mind.why.due(0.5f) ? Act::Cheer : Act::FistPump, up, 1.2f, 1.8f), hop(0.22f), words(a.e.mind.why.due(0.75f) ? Topic::BoxCheer : Topic::BoxJoy);
            for (int i = 0; i < n; i++) if (a.e.mind.why.due(0.35f * in[size_t(i)]->e.mind.emo[JOY])) back(*in[size_t(i)], a.e.mind.why.due(0.5f) ? Act::Cheer : Act::Clap);
            break;
        case HighFive:
            look(eyes(*near)), act(a, Act::HighFive, restToWorld(*near, {-9 * toward(*near), 60, 14}), 1.3f, 1.1f), lean(0, 0.14f * toward(*near));
            back(*near, Act::HighFive, 1.1f), near->order.target = restToWorld(a, {9 * toward(*near), 60, 14}), fx.play(Snd::Slap, s, 0.22f, 1.5f);
            if (words(Topic::BoxCheer)) answer(*near, Topic::BoxCheer);
            break;
        case PeekOver: hop(0.12f), look(line && a.e.mind.why.due(0.6f) ? eyes(*line) : up + a.e.mind.why.dir() * 0.2f, 2), act(a, Act::Peer, up, 1, 1.9f), lean(0.22f, a.e.mind.why.range(-0.2f, 0.2f)); break;
        case WaveBye: look(eyes(left ? *left : *line), 2), act(a, Act::Wave, eyes(left ? *left : *line), 1.2f, 2), lean(0.12f, 0), words(Topic::BoxBye); break;
        case Gloat: look(eyes(*line), 2), act(a, a.e.mind.why.due(0.4f) ? Act::Akanbe : a.e.mind.why.due(0.5f) ? Act::PointLaugh : Act::Beckon, eyes(*line), 1.2f, 1.8f), lean(0.16f, 0), words(a.e.mind.why.due(0.6f) ? Topic::BoxBye : Topic::Boast); break;
        case Elbow: {
            const float d = toward(*near);
            look(eyes(*near)), act(a, Act::ElbowOut, restToWorld(*near, {0, 40, 0}), 1.3f, 1), a.order.arm = d > 0 ? 1 : -1, lean(0, 0.24f * d);
            Body& b = phys.bodies[size_t(near->body)];
            b.wake(), b.v += a.g.r0 * (0.16f * d), fx.play(Snd::Cloth, s, 0.35f, 1.2f);
            feel(*near, S_PUSHED, 0.22f, e.id, s);
            if (words(Topic::BoxSqueeze, 0.55f)) answer(*near, Topic::BoxSqueezeBack);
            back(*near, near->e.mind.trait[TEMPER] > 0.55f ? Act::Push : Act::PalmsOut, 1.2f);
            break;
        }
        case Calm: look(eyes(*crying), 2.4f), act(a, a.e.mind.why.due(0.5f) ? Act::Pat : Act::StrokeHead, restToWorld(*crying, {0, 56, 6}), 1.2f, 2.2f), lean(0, 0.16f * toward(*crying)), words(Topic::BoxCalm), feel(*crying, S_COMFORTED, 0.5f, e.id, s), closer(a, *crying, 0.05f); break;
        case HugHim: look(eyes(*near), 2.2f), act(a, Act::Hug, restToWorld(*near, {0, 40, 8}), 1.25f, 2.4f), lean(0, 0.22f * toward(*near)), back(*near, Act::Hug, 2.2f), feel(*near, S_HUGGED, 0.5f, e.id, s), closer(a, *near, 0.05f); break;
        case Whisper: look(eyes(*near), 2), act(a, Act::CoverMouth, eyes(*near), 1, 1.8f), lean(0, 0.24f * toward(*near)), words(a.e.mind.why.due(0.5f) ? Topic::BoxWhere : Topic::Rumour), back(*near, Act::Listen, 1.8f); break;
        case Pray: act(a, Act::Clasp, up, 1.1f, 2.6f), look(up, 2.6f), lean(0.1f, 0); if (fear > 0.4f) words(Topic::BoxWorry); break;
        case Count: act(a, Act::CountFingers, near ? eyes(*near) : up, 1.1f, 2.6f), look(near ? eyes(*near) : up, 2.4f), words(Topic::BoxWait); break;
        case Drum: act(a, Act::DrumFingers, s, 1.1f, 1.8f); for (int i = 0; i < 3; i++) fx.play(Snd::Knock, s, 0.05f, rng.range(1.5f, 1.9f)); break;
        case Sing:
            act(a, Act::Sway, up, 1.1f, 3), lean(0, 0.15f * std::sin(time * 3)), words(Topic::BoxSing);
            for (int i = 0; i < n; i++) if (a.e.mind.why.due(0.4f * in[size_t(i)]->e.mind.trait[HUMOUR] + 0.1f)) back(*in[size_t(i)], a.e.mind.why.due(0.6f) ? Act::Sway : Act::Clap, 2.6f), answer(*in[size_t(i)], Topic::BoxSing, a.e.mind.why.range(1.5f, 3));
            break;
        case Shiver: act(a, near && like > 0 ? Act::Cling : Act::HugSelf, near ? restToWorld(*near, {0, 36, 8}) : s, 1.1f, 2.4f), words(Topic::BoxWorry); if (near && near->e.mind.trait[EMPATHY] > 0.45f) answer(*near, Topic::BoxCalm), back(*near, Act::Pat, 2); break;
        case PushLid: act(a, Act::KnockUp, up, 1.35f, 2), look(up, 2), hop(0.15f), fx.play(Snd::Knock, up, 0.22f, 1.3f), words(a.e.mind.why.due(T(CLAUSTRO) * fear) ? Topic::Panic : Topic::BoxWorry); break;
        case CryFor: look(eyes(*left), 3), act(a, Act::ReachNothing, eyes(*left), 1.25f, 2.4f), lean(0.2f, 0), words(a.e.mind.why.due(0.6f) ? Topic::BoxBye : Topic::BoxWorry), m.add(SADNESS, 0.08f), back(*left, Act::Wave, 2); break;
        case Yawn: act(a, a.e.mind.why.due(0.5f) ? Act::YawnCover : Act::Stretch, s, 1, 2.2f), lean(-0.1f, 0), a.idle += 1.5f; break;
        case Hop: hop(0.34f), act(a, Act::FistPump, up, 1.1f, 0.9f), a.idle = std::min(a.idle, 0.9f); break;
        case Protest: act(a, a.e.mind.why.due(0.5f) ? Act::KnockUp : Act::ArmsWide, eye, 1.3f, 2), look(eye, 2.4f), words(Topic::Contrary, 0.55f), hop(0.2f); break;
        case HandShy: act(a, T(COWARD) > 0.5f ? Act::Shield : Act::PalmsOut, hand_.p, 1.2f, 1.6f), look(hand_.p, 1.6f), lean(-0.2f, 0), words(Topic::BoxHand, 0.55f); break;
        case Thanks: look(eye, 2.4f), act(a, a.e.mind.why.due(0.4f) ? Act::Salute : a.e.mind.why.due(0.5f) ? Act::Wave : Act::HandOnChest, eye, 1.1f, 2), lean(0.26f, 0), words(Topic::BoxThanks); break;
        case Dream: look(up, 2.6f), act(a, Act::Clasp, up, 0.9f, 2.4f), words(Topic::BoxDream); if (near) answer(*near, Topic::BoxDream, 2.2f); break;
        case Where: look(near ? eyes(*near) : up, 2), act(a, Act::TalkHands, near ? eyes(*near) : up, 1, 2.2f); if (words(Topic::BoxWhere) && near) answer(*near, near->e.mind.trait[OPTIMIST] > 0.45f ? Topic::BoxDream : Topic::BoxWorry, 1.9f), back(*near, Act::Listen, 1.6f); break;
        case Wait: act(a, a.e.mind.why.due(0.5f) ? Act::Crossed : Act::Beckon, line ? eyes(*line) : eye, 1, 2), look(line ? eyes(*line) : eye, 2), words(Topic::BoxWait); break;
        case Proud: act(a, a.e.mind.why.due(0.4f) ? Act::Flex : Act::ChestThump, s, 1.1f, 1.8f), lean(-0.18f, 0), words(Topic::Boast); break;
        case Groom: act(a, Act::Dust, s, 1, 2); break;
        case Lean: act(a, Act::HandsLap, s, 0.8f, 3), lean(0, 0.24f * toward(*near)), a.idle += 1.5f; break;
        case ThumbUp: look(eyes(*line), 1.6f), act(a, Act::ThumbUp, eyes(*line), 1.2f, 1.6f), lean(0.1f, 0); break;
        case Chat: {
            static constexpr std::pair<Topic, Topic> TALK[] = {{Topic::BoxWhere, Topic::BoxDream}, {Topic::BoxDream, Topic::BoxDream}, {Topic::BoxWait, Topic::BoxSqueeze}, {Topic::Boxed, Topic::BoxCheer}, {Topic::BoxWorry, Topic::BoxCalm}, {Topic::BoxSqueeze, Topic::BoxSqueezeBack}, {Topic::Chat, Topic::ChatBack}, {Topic::BoxCheer, Topic::BoxCheer}};
            const auto [x, y] = TALK[a.e.mind.why.turn(int(std::size(TALK)))];
            look(eyes(*near), 2.4f), act(a, a.e.mind.why.due(0.5f) ? Act::TalkHands : Act::TalkSelf, eyes(*near), 1, 2.4f), lean(0, 0.1f * toward(*near)), back(*near, a.e.mind.why.due(0.5f) ? Act::Listen : Act::ChinRub, 2);
            if (words(x)) answer(*near, y, 2);
            break;
        }
        default: break;
    }
}
