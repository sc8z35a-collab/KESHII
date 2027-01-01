// Friends and enemies: what they do for each other and to each other, how one of them dies, and what becomes of the one
// who is left behind.
#include "sim/nature.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using phys::Body;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

void Stage::comrade(Actor& a, Actor* o, vec3 at, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a);
    const bool line = rooted(a);
    const float haste = 0.25f + 0.6f * m.arousal();
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return line || travel(a, to, reach, dt, fx, h); };
    auto lean = [&](float fwd, float side = 0, float twist = 0) { a.order.lean = {fwd, side, twist}; };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    auto face = [&](const Actor& x) { return restToWorld(x, {0, 55, 8}); };
    auto one = [&](std::initializer_list<Act> l) { return fitting(a, l); };
    const bool fresh = w.t < dt * 1.5f;

    switch (now.deed) {
        // ==================================================================================== together
        case D_HUG: {
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                const Relation* r = o->e.mind.knows(e.id);
                if ((r && r->like < -0.1f) || (o->e.mind.trait[TOUCHY] > 0.75f && bond(*o, e.id) < 0.3f)) {              // not everybody wants that
                    feel(*o, S_PUSHED, 0.3f, e.id, s), act(*o, Act::Push, s, 1.2f, 0.7f), knock(a, normalize(vec3{f.x - foot(*o).x, 0, f.z - foot(*o).z}) * 0.0024f, s, 0.1f), end(-0.4f);
                    break;
                }
                talk(a, bond(a, o->e.id) > 0.3f ? Topic::Friend : Topic::Hug, 0.30f, fx, o->e.id);
                next(a.e.mind.why.pause(2.2f, 4.2f)), o->think = std::max(o->think, a.span), feel(*o, S_HUGGED, 1, e.id, s), feel(a, S_HUGGED, 0.8f, o->e.id, shoulder(*o));
                break;
            }
            if (flat(foot(*o) - f) > 0.058f || o->e.mind.ordeal.rules()) { end(0.1f); break; }
            // chest to chest, a hand on the other one's back that pats it now and then
            const vec3 back = restToWorld(*o, {0, 40, -3}), mine = restToWorld(a, {0, 40, -3});
            look(back), o->regard = mine, o->regardT = 0.3f;
            act(a, w.t > 0.6f * a.span ? Act::Pat : Act::Hug, back, 1.25f, 0.3f), lean(0.17f + 0.03f * std::sin(w.t * 2.2f), 0.05f * std::sin(w.t * 1.7f));
            if (o->e.hands() && !o->e.mind.out()) act(*o, Act::Hug, mine, 1.15f, 0.3f), o->order.lean = {0.15f, -0.05f * std::sin(w.t * 1.7f), 0};
            if (w.t > a.span) {
                closer(a, *o, 0.11f), m.emo[LONELY] *= 0.3f, o->e.mind.emo[LONELY] *= 0.3f;
                for (Actor* x : {&a, o}) x->e.mind.emo[SADNESS] *= 0.75f, x->e.mind.phys[CORTISOL] *= 0.85f, x->e.mind.phys[ENDORPHIN] = sat(x->e.mind.phys[ENDORPHIN] + 0.1f);
                end(0.9f);
            }
            break;
        }
        case D_ADVENTURE: {
            // step 100: goes along with the other one
            if (w.step >= 100) {
                if (!(o->will.busy && o->will.now.deed == D_ADVENTURE && o->will.now.who == e.id) || w.t > 44) { end(0.5f); break; }
                const float g = flat(foot(*o) - f);
                if (g > 0.050f) go(foot(*o), 0.044f, 0.30f + 1.6f * g);
                else if (o->regardT > 0) look(o->regard);
                if (g < 0.05f && e.hands() && a.order.left <= 0 && a.e.mind.why.builds(dt * 0.5f)) act(a, one({Act::Point, Act::Pat, Act::HandsBehind, Act::ChinRub, Act::Cheer}), a.e.mind.why.due(0.4f) ? face(*o) : s + a.e.mind.why.dir() * 0.1f, 0.85f, 1.3f);
                break;
            }
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                look(face(*o)), act(a, one({Act::Beckon, Act::Point, Act::Pat}), face(*o), 1.1f, 1.3f);
                talk(a, Topic::Together, 0.36f, fx, o->e.id), next(std::max(1.1f, a.speaking));
                break;
            }
            if (w.step == 1) {                               // has asked, and waits for the answer
                look(face(*o)), o->regard = face(a), o->regardT = 0.3f;
                if (w.t < a.span || (o->talking >= 0 && w.t < a.span + 8)) break;                  // and does not interrupt
                if (o->talking >= 0 || flat(foot(*o) - f) > 0.10f || !fancies(*o, D_ADVENTURE, e.id)) {      // it is not in the mood for that, and nobody drags it along
                    if (o->e.hands()) act(*o, Act::PalmsOut, face(a), 1, 1.2f);
                    a.refusedBy = o->e.id, a.refusedT = std::max(a.refusedT, 20.f), end(-0.1f);
                    break;
                }
                Offer q;
                q.deed = D_ADVENTURE, q.who = e.id, q.at = f, q.reach = 0.05f;
                o->will.interrupt(), o->will.begin(q), o->will.step = 100, o->will.was = foot(*o), o->think = 3;       // what it was at waits till they are back
                now.at = curio(a, now.thing), next(1.2f);
                break;
            }
            const bool lost = !(o->will.busy && o->will.now.deed == D_ADVENTURE);
            if (lost) { end(w.step > 2 ? 0.5f : -0.05f); break; }
            o->think = std::max(o->think, 0.6f);                     // it is not thinking of anything else now
            if (w.step & 1) { if (w.t > a.span) next(); break; }
            if (!go(now.at, 0.036f, 0.30f + 0.2f * m.trait[VIGOUR]) && w.t < 11) {
                if (flat(foot(*o) - f) > 0.13f) look(face(*o));        // waits for the other one
                break;
            }
            // they have a look at it together
            m.relation(o->e.id).shared++, o->e.mind.relation(e.id).shared++, closer(a, *o, 0.055f);
            look(now.at + vec3{0, 0.03f, 0}, 2), o->regard = now.at + vec3{0, 0.03f, 0}, o->regardT = 2;
            if (e.hands()) act(a, one({Act::Point, Act::Pat, Act::ChinRub, Act::Reach}), now.at + vec3{0, 0.03f, 0}, 1.1f, 1.6f), lean(0.2f);
            if (a.e.mind.why.due(0.65f)) talk(a.e.mind.why.due(0.5f) ? a : *o, a.e.mind.why.due(0.5f) ? Topic::Together : Topic::Explore, 0.32f, fx);
            feel(a, S_PLAYED, 0.5f, o->e.id), feel(*o, S_PLAYED, 0.5f, e.id);
            if (w.step >= 6 + 2 * int(2 * m.trait[VIGOUR])) { a.waitUp = o->waitUp = 0, o->will.finish(o->e.mind, 0.7f), queue(a, D_HUG, o->e.id, -1, true, foot(*o), 0.034f), end(0.9f); break; }
            now.at = curio(a, now.thing), next(a.e.mind.why.pause(1.2f, 2.2f));
            break;
        }
        case D_CONSOLE: {
            if (w.step == 0) {
                if (!go(at, now.reach, haste * 0.8f)) break;
                talk(a, Topic::Console, 0.30f, fx, o->e.id), next(a.e.mind.why.pause(3, 5.5f)), feel(*o, S_CONSOLED, 1, e.id, s), o->regard = face(a), o->regardT = 1.5f;
                break;
            }
            if (flat(foot(*o) - f) > 0.065f) { end(0.2f); break; }
            // first a hand on the shoulder, then both arms
            const bool embrace = w.t > 0.45f * a.span && bond(*o, e.id) > 0.12f;
            look(face(*o)), act(a, embrace ? Act::Hug : Act::Pat, restToWorld(*o, embrace ? vec3{0, 40, -3} : vec3{12, 50, 2}), 1.25f, 0.3f), lean(embrace ? 0.18f : 0.10f, 0.04f * std::sin(w.t * 1.8f));
            if (w.t > a.span) {
                Mind& q = o->e.mind;
                closer(a, *o, 0.09f), q.emo[GRIEF] *= 0.72f, q.emo[DESPAIR] *= 0.78f, q.emo[LONELY] *= 0.5f, o->loss.t += 20;
                if (o->speaking <= 0 && a.e.mind.why.due(0.7f)) talk(*o, Topic::ConsoleBack, 0.32f, fx, e.id);
                end(0.9f);
            }
            break;
        }
        case D_TEACH: {
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, a.lore & ~o->lore & ~uint32_t(L_FLYCURE) ? a.e.mind.why.due(0.5f) ? Topic::Teach : Topic::Lore : Topic::WrongLore, 0.24f, fx, o->e.id), next(3.4f), o->think = 3; break; }
            if (flat(foot(*o) - f) > 0.085f) { now.at = foot(*o), w.step = 0; break; }       // it has walked off: after it, and once more from the beginning
            o->think = std::max(o->think, 0.6f);
            look(std::fmod(w.t, 1.6f) < 0.8f ? face(*o) : restToWorld(a, {0, 34, 17})), o->regard = restToWorld(a, {0, 34, 17}), o->regardT = 0.4f;
            act(a, w.t < 1.2f ? Act::CoverMouth : Act::Scribble, restToWorld(a, {0, 34, 17}), 1.2f, 0.3f), lean(0.14f);
            if (w.t > a.span) {
                const uint32_t give = a.lore & ~o->lore;
                o->lore |= give;                                     // right or wrong, it is handed on
                if (give & L_ORDER) o->wise = std::max(o->wise, 0.45f);
                taught_[give == L_FLYCURE ? 1 : 0] += give != 0;
                talk(*o, Topic::TeachBack, 0.4f, fx, -1), act(*o, one({Act::ChinRub, Act::Cheer, Act::Clasp}), face(a), 1, 1.4f), feel(*o, S_HEARD, 0.8f, e.id, s), closer(a, *o, 0.08f);
                end(0.8f);
            }
            break;
        }
        case D_ATTEND: {                                             // drops everything and runs
            if (w.step == 0) {
                look(face(*o));
                if (fresh) call(a, o->e.id, o->dying > 0 ? Topic::DontDie : Topic::FriendHurt, 0.85f, fx);
                if (!go(at, now.reach, 1)) break;
                feel(*o, S_HELPED, 0.7f, e.id, s), next(a.e.mind.why.pause(1.2f, 1.8f)), closer(a, *o, 0.05f);
                break;
            }
            if (w.step == 1) {                                      // takes it by the shoulders, looks it over
                look(face(*o)), act(a, Act::Grip, shoulder(*o), 1.35f, 0.25f), lean(0.30f), a.order.urge = 1.35f;
                if (o->body >= 0 && a.e.mind.why.builds(dt * 3)) { Body& b = phys.bodies[size_t(o->body)]; b.wake(), b.w += vec3{0, a.e.mind.why.range(-1, 1), a.e.mind.why.range(-1, 1)}; }
                if (w.t < a.span) break;
                if (a.speaking <= 0.1f) talk(a, Topic::DontDie, 0.7f, fx);
                next();
                break;
            }
            // whatever helps most: kneaded eraser, a strip of cloth, bare hands
            if (e.hands()) {
                if (a.putty > 0) queue(a, D_PUTTY, o->e.id, -1, true, foot(*o), 0.038f);
                else if (o->e.openWounds() > 0 && (a.rag >= 0 || (!e.naked() && 41 - e.sleeve.lost > 24))) queue(a, D_DRESS, o->e.id, -1, true, foot(*o), 0.038f);
                else queue(a, D_NURSE, o->e.id, -1, true, foot(*o), 0.041f);
            } else queue(a, D_LICKWOUND, o->e.id, -1, true, foot(*o), 0.036f);
            end(0.7f), a.think = 0;
            break;
        }

        // ==================================================================================== the dead
        case D_CHECK: {
            Loss& k = a.loss;
            if (k.who != o->e.id || !o->e.dead) { end(0); break; }
            const vec3 head = face(*o), chest = restToWorld(*o, {2, 40, 8});
            switch (w.step) {
                case 0:
                    look(head);
                    if (!go(at, now.reach, 0.8f)) return;
                    if (k.checks == 0) call(a, o->e.id, Topic::DontDie, 0.8f, fx); else talk(a, Topic::CheckAlive, 0.42f, fx);
                    next(a.e.mind.why.pause(1.4f, 2.4f));
                    break;
                case 1: {                                            // shakes it
                    look(head), act(a, Act::Grip, restToWorld(*o, {0, 48, 4}), 1.4f, 0.25f), lean(0.38f + 0.05f * std::sin(w.t * 13));
                    Body& b = phys.bodies[size_t(o->body)];
                    if (a.e.mind.why.builds(dt * 7)) b.wake(), b.w += rotate(b.q, vec3{a.e.mind.why.range(-0.8f, 0.8f), a.e.mind.why.range(-1.6f, 1.6f), 0}), b.v += vec3{a.e.mind.why.range(-0.02f, 0.02f), 0.02f, a.e.mind.why.range(-0.02f, 0.02f)};
                    if (w.t > a.span) next(a.e.mind.why.pause(1.5f, 2.4f));
                    break;
                }
                case 2:                                              // an ear on its chest, and not a breath
                    look(chest), act(a, Act::HoldHand, chest, 1.35f, 0.25f), lean(0.62f, 0.18f), m.phys[BREATH] *= std::exp(-1.5f * dt);
                    if (w.t > a.span) next(a.e.mind.why.pause(1.2f, 1.8f));
                    break;
                case 3:                                              // lifts a lid
                    look(head), act(a, Act::LiftLid, restToWorld(*o, {o->e.look.spacing, 57, 9}), 1.35f, 0.25f), lean(0.45f);
                    if (w.t > a.span) next(1);
                    break;
                default: {
                    k.checks++;
                    const int enough = 1 + int(3.2f * m.trait[LOYAL] + 1.5f * m.trait[OBSESSIVE] + k.depth) - int(1.5f * m.trait[CLEVER]);
                    if (k.checks >= std::max(enough, 1)) {           // it has understood
                        k.stage = Loss::Pain, k.t = 0;
                        call(a, o->e.id, Topic::GriefNo, 0.95f, fx);
                        feel(a, S_FRIEND_DEAD, sat(0.45f + 0.6f * k.depth), o->e.id, head);
                        act(a, one({Act::ClawHead, Act::ArmsToHeaven, Act::PoundGround, Act::FrozenHands}), head, 1.4f, 2.6f), lean(-0.2f);
                        end(0);
                    } else {
                        // no. it is asleep, that is all.
                        talk(a, Topic::CheckAlive, 0.35f, fx), m.add(DISTRESS, 0.15f), end(0.1f), w.tired[D_CHECK] = 0, a.think = a.e.mind.why.pause(0.4f, 1.6f);
                    }
                }
            }
            break;
        }
        case D_HAUL: {                                               // it will not leave it lying there
            if (o->body < 0 || o->e.deadDays > 9) { a.loss.path = Loss::Talks, end(0); break; }
            const vec3 v = foot(*o);
            if (w.step == 0) { look(face(*o)); if (!go(at, now.reach, 0.5f)) break; talk(a, Topic::DragBody, 0.36f, fx), now.at = spot(a, 0.12f, 0.3f), next(a.e.mind.why.pause(12, 26)); break; }
            const float gap = flat(v - f);
            if (gap > 0.095f) { w.step = 0; break; }
            const vec3 d = now.at - v;
            const bool there = flat(d) < 0.045f;
            if (there || w.t > a.span) {
                // sits down beside it for a while and talks to it, then on they go
                a.marks++;
                if (e.hands()) act(a, Act::StrokeHead, restToWorld(*o, {0, 64, 6}), 1.2f, 3.5f), lean(0.4f);
                talk(a, Topic::GriefTalk, 0.28f, fx), look(face(*o), 3);
                m.emo[GRIEF] = sat(m.emo[GRIEF] * 0.93f), end(0.3f), w.tired[D_HAUL] *= 0.5f;
                a.think = a.e.mind.why.pause(3, 6);
                break;
            }
            act(a, Act::Reach, restToWorld(*o, {0, 50, 0}), 1.4f, 0.3f), lean(0.25f), look(a.e.mind.why.due(0.02f) ? face(*o) : a.regard, 0.3f);
            if (gap < 0.054f) go(f + normalize(vec3{d.x, 1e-4f, d.z}) * 0.05f, 0.008f, 0.22f);
            Body& q = phys.bodies[size_t(o->body)];
            const vec3 want = normalize(vec3{f.x - q.p.x, 0, f.z - q.p.z} + vec3{1e-5f, 0, 0}) * clampf((gap - 0.034f) * 6, 0, 0.060f);
            tug(*o, want, dt);
            if (a.speaking <= 0 && a.e.mind.why.builds(dt * 0.10f)) talk(a, a.e.mind.why.due(0.5f) ? Topic::DragBody : Topic::GriefTalk, 0.28f, fx);
            if (a.e.mind.why.builds(dt * 0.6f)) fx.play(Snd::Rub, v, 0.14f, 0.8f);
            break;
        }
        case D_VOW: {
            const int foe = a.vow;
            if (w.step == 0) {
                Actor* k = foe >= 0 ? find(foe) : nullptr;
                look(k ? face(*k) : eye, 3), next(2.8f);
                if (foe >= 0) call(a, foe, Topic::Vow, 0.6f, fx); else talk(a, Topic::Vow, 0.6f, fx);
                act(a, Act::HandOnChest, s, 1.25f, 1.1f);
                break;
            }
            if (w.t > 1.1f && a.order.left <= 0.1f) act(a, one({Act::ShakeFist, Act::CrackFists, Act::Rigid}), a.regard, 1.3f, 1.8f), lean(0.12f);
            if (w.t > a.span) {
                a.loss.path = Loss::Vengeance, m.add(RAGE, 0.35f), m.emo[DESPAIR] *= 0.6f;
                if (foe >= 0) { Relation& r = m.relation(foe); r.like = -1, r.fear *= 0.3f; } else m.belief[B_HAND_CRUEL] = 1, m.trust = -1;
                end(0.8f);
            }
            break;
        }

        // ==================================================================================== the enemy
        case D_STRIPROB: case D_HUMILIATE: {
            const bool mean = now.deed == D_HUMILIATE;
            if (o->e.naked()) { end(w.step ? 0.6f : 0); break; }
            if (w.step == 0) { if (go(at, now.reach, haste + 0.35f)) next(a.e.mind.why.pause(1.3f, 2.6f)), talk(a, mean ? Topic::Cruel : Topic::StripRob, 0.6f, fx, -1), o->think = std::min(o->think, 0.3f); break; }
            if (w.step == 1) {
                // both hold on to the same piece of cloth and pull
                const vec3 hem = restToWorld(*o, {0, 16, 9});
                const vec3 d = normalize(vec3{f.x - foot(*o).x, 0, f.z - foot(*o).z} + vec3{1e-4f, 0, 0});
                if (flat(foot(*o) - f) > 0.066f) { w.step = 0, w.t = 0; if (a.e.mind.why.due(0.4f)) end(-0.3f); break; }
                look(hem), act(a, Act::Grip, hem, 1.4f, 0.25f), lean(-0.12f + 0.10f * std::sin(w.t * 10), 0.06f * std::sin(w.t * 7));
                o->tug = std::max(o->tug, 0.5f + 0.4f * sat(w.t / a.span));
                o->e.sleeve.shift = std::max(-24.f, o->e.sleeve.shift - dt * 7 * might(a) / (0.4f + 0.6f * nature::paper(o->e.sleeve.wet))), o->e.sleeve.crumple = sat(o->e.sleeve.crumple + 0.3f * dt);
                if (a.e.mind.why.builds(dt * 5)) { Body &x = phys.bodies[size_t(o->body)], &y = phys.bodies[size_t(a.body)]; x.wake(), y.wake(), x.v += d * a.e.mind.why.range(0.02f, 0.07f), y.v -= d * a.e.mind.why.range(0, 0.04f), x.w += vec3{0, a.e.mind.why.range(-1.6f, 1.6f), 0}; }
                if (a.e.mind.why.builds(dt * 1.6f)) fx.play(Snd::Cloth, hem, 0.28f, rng.range(1.1f, 1.4f));
                if (o->speaking <= 0 && a.e.mind.why.builds(dt * 1.2f)) talk(*o, Topic::StripBack, 0.7f, fx, -1);
                if (o->e.hands() && !o->e.mind.out() && a.e.mind.why.builds(dt * 0.55f * chance(*o, a))) {       // it gets one in the face for that
                    feel(a, S_PUNCHED, 0.5f, o->e.id, shoulder(*o), P_FACE), knock(a, d * 0.0055f, s, 0.4f), fx.play(Snd::Slap, s, 0.4f, 1.1f), act(*o, Act::Push, s, 1.3f, 0.5f);
                    end(-0.6f);
                    break;
                }
                if (w.t < a.span) break;
                Relation& r = o->e.mind.relation(e.id);
                r.like = clampf(r.like - 0.45f, -1, 1);
                o->lastFoe = e.id, o->foeT = 60, o->tale = {mean ? S_HUMILIATED : S_ROBBED, e.id, -0.9f, 0};
                if (!mean && might(a) < 0.45f) {                     // not strong enough for the whole of it: a piece then
                    o->e.sleeve.lost += a.e.mind.why.range(4, 7), o->e.sleeve.torn = sat(o->e.sleeve.torn + 0.2f), o->e.sleeve.shift = 0, a.rag = o->e.sleeve.pattern, a.ragOf = o->e.id;
                    fx.play(Snd::Rip, hem, 0.6f, 1.3f), feel(*o, S_ROBBED, 0.7f, e.id, s), knock(a, d * 0.0030f, s, 0.2f), next(0.8f), now.thing = 1;
                    break;
                }
                Loose* l = strip(*o, fx, true, e.id);
                feel(*o, mean ? S_HUMILIATED : S_ROBBED, 1, e.id, s), fx.play(Snd::Rip, hem, 0.35f, 1.5f);
                if (l && !mean && (e.naked() || e.sleeve.lost > l->s.lost + 4 || e.sleeve.torn > l->s.torn + 0.2f)) {      // on with it at once
                    const Sleeve coat = l->s;
                    const int id = l->id;
                    if (!e.naked()) if (Loose* mine = strip(a, fx, false, -2)) mine->owner = -1;
                    for (size_t i = 0; i < loose.size(); i++) if (loose[i].id == id) { removeBody(loose[i].body), loose.erase(loose.begin() + int(i)); break; }
                    dress(a, coat, fx);
                } else if (l && l->body >= 0) {                      // away with it, as far as it goes
                    Body& b = phys.bodies[size_t(l->body)];
                    const vec3 out = normalize(vec3{d.x, 0, d.z} + a.e.mind.why.dir() * 0.5f);
                    b.v = vec3{out.x, 0, out.z} * 0.75f + vec3{0, 1.0f, 0}, b.w = a.e.mind.why.dir() * 14, act(a, Act::Cheer, s, 1.3f, 0.5f);
                }
                next(mean ? 3.2f : 1.0f);
                break;
            }
            // stands there and points
            if (mean) {
                look(face(*o));
                if (a.order.left <= 0.05f) act(a, one({Act::PointLaugh, Act::HoldSides, Act::SlowClap}), face(*o), 1.25f, 1.2f), lean(0.12f);
                if (fresh) talk(a, Topic::Humiliate, 0.65f, fx, -1), o->will.drop(), queue(*o, o->e.mind.trait[SHAMEFUL] > 0.4f ? D_HIDE : D_SOB, -1, -1, true, refuge(*o, s), 0.03f);
                if (w.t < a.span) break;
                a.gloat = 1;
            } else if (w.t < a.span) break;
            if (a.rag >= 0 && e.exposed() > 0.05f) queue(a, D_DRESS, -1, -1, true);
            end(0.8f);
            break;
        }
        case D_GOUGE: {
            const float x0 = now.thing == 1 ? -1.f : 1.f;
            if (w.step == 0) {
                if (now.thing < 0) now.thing = o->e.eye[0].gone ? 1 : o->e.eye[1].gone ? 0 : a.e.mind.why.turn(2);
                if (go(at, now.reach, haste + 0.3f)) talk(a, Topic::Cruel, 0.5f, fx, -1), next(clampf(2.2f / clampf(might(a), 0.5f, 1.4f), 1.5f, 3.4f)), a.gloat = 1;
                break;
            }
            const vec3 socket = restToWorld(*o, {x0 * o->e.look.spacing, 55.4f + o->e.look.faceY, 9});
            if (w.step == 1) {
                // knees on it, one hand on the forehead, the other thumb where it hurts most
                look(socket);
                a.order = {Act::Grip, socket, 1.45f, 0.25f, restToWorld(*o, {-x0 * 6, 64, 9}), true}, lean(0.42f + 0.05f * std::sin(w.t * 15), 0.05f * std::sin(w.t * 9));
                o->order = {}, act(*o, std::fmod(w.t, 0.9f) < 0.5f ? Act::PushAway : Act::Flail, s, 1.45f, 0.25f);
                Body& b = phys.bodies[size_t(o->body)];
                if (a.e.mind.why.builds(dt * 8)) b.wake(), b.w += rotate(b.q, a.e.mind.why.dir() * a.e.mind.why.range(1, 2.6f));
                o->e.eye[size_t(now.thing)].hurt = sat(o->e.eye[size_t(now.thing)].hurt + 0.7f * dt), o->e.mind.add(PANIC, 0.8f * dt), o->e.mind.add(FEAR, 0.8f * dt);
                if (o->speaking <= 0.05f) a.e.mind.why.due(0.5f) ? cry(*o, Voice::Scream, 0.95f, fx) : talk(*o, Topic::Plead, 0.95f, fx);
                if (length(socket - s) > 0.075f || (!o->e.mind.out() && a.e.mind.why.builds(dt * 0.35f * chance(*o, a)))) {      // throws it off
                    knock(a, normalize(s - socket + vec3{0, 0.01f, 0}) * 0.0070f, s, 0.6f), feel(a, S_PUSHED, 0.7f, o->e.id, socket), end(-0.6f);
                    break;
                }
                if (w.t > a.span) eyeOut(*o, a, now.thing, fx), talk(a, Topic::EyeGouge, 0.6f, fx, -1), o->lastFoe = e.id, o->foeT = 90, o->tale = {S_EYE_LOST, e.id, -1, 0}, next(0.9f);
                break;
            }
            Thing* ball = nullptr;
            for (Thing& t : things) if (t.kind == Thing::Eyeball && t.body >= 0 && !t.held && (!ball || flat(phys.bodies[size_t(t.body)].p - f) < flat(phys.bodies[size_t(ball->body)].p - f))) ball = &t;
            if (w.step == 2) {                                      // holds the hands up, looks at them
                if (e.hands()) act(a, Act::FrozenHands, s, 1.3f, 0.3f), look(restToWorld(a, {0, 44, 20}));
                if (w.t > a.span) { if (!ball) { end(0.8f); break; } next(); }
                break;
            }
            if (!ball || w.t > 6) { cry(a, Voice::Laugh, 0.6f, fx), end(1); break; }
            const vec3 q = phys.bodies[size_t(ball->body)].p;
            if (w.step == 3) { look(q); if (go(vec3{q.x, f.y, q.z}, 0.030f, 0.45f)) next(0.42f); break; }
            // up, and down on it with one corner
            look(q);
            if (fresh && !a.lying) { Body& b = phys.bodies[size_t(a.body)]; stopGait(a), b.wake(), kick(a, vec3{(q.x - f.x) * 2.6f, 0.62f, (q.z - f.z) * 2.6f}), a.gait.daze = 0.1f; }
            act(a, Act::Blow, q, 1.4f, 0.25f), a.order.style = Swing::Stomp, a.order.ph = sat(w.t / a.span), lean(0.25f);
            if (w.t > 0.62f * a.span) {
                fx.play(Snd::Splat, q, 0.7f, 1.4f), fx.play(Snd::Squish, q, 0.6f, 1.2f), fx.haptic(0.4f, 1);
                fluids.spray(q, {0, 1, 0}, 0.7f, 1.4f, 40, 0.0010f, 0, -1);
                fluids.soil(q, {0, 1, 0}, 0.02f, 0.0075f, 2, {0.35f, 0, 0.1f, 0}, a.e.mind.why.range(0, 6));
                removeBody(ball->body), std::erase_if(things, [&](const Thing& t) { return &t == ball; });
                a.sole = 1, a.gloat = 1, cry(a, Voice::Laugh, 0.7f, fx), act(a, Act::HoldSides, s, 1.2f, 1.6f), end(1);
            }
            break;
        }
        case D_LOOT: {
            if (w.step == 0) { if (go(at, now.reach, haste * 0.8f)) talk(a, Topic::Loot, 0.35f, fx, -1), next(a.e.mind.why.pause(1.2f, 2.0f)); break; }
            const vec3 q = restToWorld(*o, {5 * std::sin(w.t * 3), 26 + 9 * std::sin(w.t * 2.1f), 9});
            look(q), act(a, Act::Scratch, q, 1.25f, 0.25f), lean(0.42f);
            if (a.e.mind.why.builds(dt * 2)) fx.play(Snd::Cloth, q, 0.12f, 1.5f);
            if (w.t < a.span) break;
            float got = 0;
            if (worth(o->purse, 3) > 0.05f) got += pay(*o, a, 99);
            if (o->putty > 0) a.putty += o->putty, got += 0.6f, o->putty = 0;
            if (o->rag >= 0 && a.rag < 0) a.rag = o->rag, a.ragOf = o->e.id, o->rag = -1, got += 0.2f;
            if (o->ammo > 0 || o->leads > 0) a.ammo += o->ammo, a.leads += o->leads, got += 0.5f, o->ammo = o->leads = 0;
            if (Thing* t = o->item >= 0 ? thing(o->item) : nullptr; t && a.item < 0 && e.hands() && (o->gifted != t->id || o->e.dead || o->e.mind.out())) {
                o->item = -1, t->holder = e.id, t->side = e.arm[0].usable() ? 0 : 1, a.item = t->id, got += 1, feel(a, t->kind == Thing::Blade ? S_GOT_BLADE : S_ARMED, 0.8f);
                if (o->gifted == t->id) o->gifted = -1;
            }
            if (!o->e.dead) feel(*o, S_ROBBED, 0.9f, e.id, s), o->lastFoe = e.id, o->foeT = 50;
            if (got > 0) { feel(a, S_PAID, sat(got), o->e.id), a.gloat = std::max(a.gloat, 0.6f); if (a.turf.on && worth(a.purse, 3) > 0.2f) queue(a, D_STASH, -1, -1, true, a.turf.at, 0.035f); }
            end(got > 0 ? 0.8f : -0.1f);
            break;
        }

        // ==================================================================================== the needles
        case D_FREE: {
            if (!o->pinned) { end(w.step > 1 ? 1.f : 0.f); break; }
            if (line) {                                              // it will not look on any longer: down from the line and across
                a.place = AT_LOOSE, a.bolted = true, a.slot = -1, talk(a, Topic::Rescue, 0.8f, fx), stopGait(a);
                Body& b = phys.bodies[size_t(a.body)];
                b.wake(), kick(a, normalize(vec3{foot(*o).x - f.x, 0, foot(*o).z - f.z}) * 0.35f + vec3{0, 0.45f, 0});
                break;
            }
            const vec3 hand = o->arms[now.thing == 1 ? 1 : 0].w;
            if (w.step == 0) {
                look(face(*o));
                if (fresh) call(a, o->e.id, Topic::Rescue, 0.7f, fx, o->e.id);
                if (!go(vec3{o->arms[0].w.x * 0.5f + o->arms[1].w.x * 0.5f, f.y, foot(*o).z}, 0.034f, 0.85f) && w.t < 20) break;
                now.thing = o->freed < 0.5f ? 0 : 1, next(2.4f), a.marks = 0;
                break;
            }
            // the needle stays where it is; it is the hand that has to come off it
            const float force = might(a) * (bond(a, o->e.id) > 0.4f ? 1.25f : 1.f);
            look(hand), act(a, Act::Grip, hand, 1.45f, 0.25f), lean(-0.18f + 0.10f * std::sin(w.t * 5), 0.04f * std::sin(w.t * 9));
            if (a.e.mind.why.builds(dt * 0.9f)) cry(a, Voice::Effort, 0.5f, fx), feel(*o, S_WOUND_THROB, 0.5f, e.id, hand, now.thing ? P_ARM_R : P_ARM_L);
            if (force > 1.0f) o->freed += dt * 0.16f * (force - 0.8f);
            for (Limb& l : e.arm) if (l.usable()) l.blood = sat(l.blood + 0.05f * dt), l.sore = sat(l.sore + 0.04f * dt);
            if (now.thing == 0 && o->freed > 0.5f) {
                now.thing = 1;
                if (o->bind != 2) fx.play(Snd::Squish, hand, 0.5f, 1.3f), fluids.spray(hand, {0, 0.6f, 0.6f}, 0.8f, 0.8f, 40, 0.0009f, 0, o->e.id), cry(*o, Voice::Scream, 0.8f, fx);
                talk(a, Topic::PullFree, 0.6f, fx);
            } else if (o->freed >= 1) {
                const bool ropes = o->bind == 2;
                o->pinned = false, o->bind = 0, o->pinT = 0, o->freed = 0;       // the game lets go of the body as soon as it sees this
                if (!ropes) fx.play(Snd::Squish, hand, 0.6f, 1.2f), fluids.spray(hand, {0, 0.6f, 0.6f}, 0.9f, 0.8f, 60, 0.0010f, 0, o->e.id); else fx.play(Snd::Cloth, hand, 0.5f, 1.2f);
                if (o->body >= 0) { Body& b = phys.bodies[size_t(o->body)]; b.held = false, b.mask = 1, b.wake(); }
                if (site == FACTORY) o->place = AT_LOOSE, o->bolted = true;
                feel(*o, S_RESCUED, 1, e.id, s), closer(a, *o, 0.30f), talk(*o, Topic::Freed, 0.6f, fx, -1), m.add(JOY, 0.2f);
                queue(a, D_DRAG, o->e.id, -1, true, foot(*o), 0.042f);
                end(1);
            } else if (w.t > a.span) {
                w.t = 0;
                if (force <= 1.0f && ++a.marks >= 2) {              // it is not strong enough, and knows it now
                    talk(a, Topic::PullFail, 0.6f, fx), act(a, Act::PoundGround, foot(a), 1.3f, 2), m.add(DISTRESS, 0.3f), m.add(ANGER, 0.2f);
                    for (auto& k : actors) if (k.get() != &a && k.get() != o && !k->e.dead && !k->held && k->e.hands() && bond(*k, o->e.id) + bond(*k, e.id) > 0.25f && !(k->will.busy && k->will.now.deed == D_FREE)) { queue(*k, D_FREE, o->e.id, -1, true, foot(*o), 0.045f), k->think = 0; break; }
                    end(-0.6f);
                }
            }
            break;
        }

        // ==================================================================================== the pencil lead
        case D_SHOOT: {
            Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
            if (!t || t->kind != Thing::Gun || (t->rounds <= 0 && a.ammo <= 0)) { end(-0.2f); break; }
            const vec3 q = restToWorld(*o, {0, 46, 0});
            look(q);
            if (w.step == 0) { talk(a, Topic::GunOut, 0.5f, fx, -1), next(a.e.mind.why.pause(0.7f, 1.3f)), feel(*o, S_GUN_DRAWN, 1, e.id, s), o->think = 0; tell(S_GUN_DRAWN, s, 0.3f, 0.5f, e.id, e.id); break; }
            if (t->rounds <= 0) {                                    // thirty go in, and that is quickly done
                act(a, Act::Reload, s, 1.35f, 0.25f), lean(0.10f);
                a.peckT -= dt;
                if (a.peckT <= 0) a.peckT = 0.22f, fx.play(Snd::Click, s, 0.18f, 1.6f);
                if (w.step != 9) w.step = 9, w.t = 0, talk(a, Topic::Reload, 0.35f, fx);
                if (w.t > 1.3f) t->rounds = std::min(30, a.ammo), a.ammo -= t->rounds, w.step = 1, w.t = 0, a.span = 0.4f, fx.play(Snd::Latch, s, 0.3f, 1.7f);
                break;
            }
            act(a, Act::Aim, q, 1.4f, 0.25f), lean(-0.05f);
            if (length(q - s) > 0.42f || flat(q - s) < 0.02f) { end(-0.1f); break; }
            if (w.t > a.span) {
                shoot(a, *o, fx);
                m.emo[RAGE] *= 0.94f, w.step++, w.t = 0, a.span = a.e.mind.why.pause(0.55f, 1.0f);              // one at a time
                if (o->e.dead || beaten(*o) || w.step > 8) { if (!o->e.dead) feel(a, S_WON_FIGHT, 0.7f, o->e.id), a.gloat = 1; end(0.8f); }
            }
            break;
        }
        case D_CRAFT:
            if (a.leads <= 0) { end(-0.1f); break; }
            if (w.step == 0) { talk(a, Topic::Lead, 0.3f, fx), next(4.2f), a.peckT = 0.3f; break; }
            act(a, Act::Scribble, s, 1.2f, 0.25f), lean(0.24f), look(restToWorld(a, {0, 34, 17}));
            a.peckT -= dt;
            if (a.peckT <= 0) a.peckT = a.e.mind.why.pause(0.10f, 0.22f), fx.play(Snd::Snip, s, 0.10f, rng.range(1.7f, 2.1f));       // snap, snap, seventy times
            if (w.t > a.span) {
                a.leads--, a.ammo += 70;
                bool has = a.item >= 0 && thing(a.item) && thing(a.item)->kind == Thing::Gun;
                for (Thing& t : things) has |= t.kind == Thing::Gun && t.owner == e.id;
                if (!has) {                                          // a sleeve scrap, a splinter, a spring out of who knows what
                    if (a.item >= 0) dropItem(a);
                    Thing& t = put(Thing::Gun, restToWorld(a, {0, 34, 18}));
                    t.owner = e.id, t.holder = e.id, t.side = e.arm[0].usable() ? 0 : 1, a.item = t.id;
                    talk(a, Topic::Invent, 0.5f, fx), feel(a, S_GOT_BLADE, 0.8f);
                }
                if (Thing* t = a.item >= 0 ? thing(a.item) : nullptr; t && t->kind == Thing::Gun) { const int k = std::min(30 - t->rounds, a.ammo); t->rounds += k, a.ammo -= k; }
                end(0.9f);
            }
            break;
        case D_INVENT:
            if (w.step == 0) { talk(a, Topic::Study, 0.24f, fx), next(a.e.mind.why.pause(6, 9)); break; }
            act(a, w.t < 0.4f * a.span ? Act::ChinRub : Act::Scribble, s, 1.1f, 0.25f), lean(0.16f), look(restToWorld(a, {0, 34, 17}));
            if (w.t > a.span) {
                if (a.e.mind.why.due(0.35f + 0.5f * m.trait[CLEVER])) {
                    a.lore |= L_GUN, talk(a, Topic::Invent, 0.65f, fx), act(a, Act::Cheer, s, 1.3f, 1.6f), feel(a, S_FORESEEN, 0.8f), m.add(JOY, 0.3f), m.add(HOPE, 0.2f);
                    queue(a, D_ASKLEAD, -1, -1, true), end(1);
                } else act(a, Act::ClawHead, s, 1.1f, 1.2f), end(-0.1f);
            }
            break;
        case D_ASKLEAD:
            if (w.step == 0) { a.wants = a.wants ? a.wants : 1 + a.e.mind.why.turn(3), talk(a, Topic::LeadAsk, 0.5f, fx), next(3.5f); break; }
            look(eye), act(a, std::fmod(w.t, 2.2f) < 1.3f ? Act::Beckon : Act::MoneyRub, eye, 1.15f, 0.3f), lean(-0.08f);
            if (w.t > a.span) end(0.3f);
            break;

        // ==================================================================================== the inspector, the carton
        case D_SEEKHAND:
            if (!hand_.there || hand_.tool != 0 || length(hand_.p - s) > 0.34f) { end(0.1f); break; }
            look(hand_.p);
            if (w.step == 0) { if (go(vec3{hand_.p.x, f.y, hand_.p.z}, 0.032f, 0.35f)) talk(a, Topic::Trust, 0.32f, fx), next(a.e.mind.why.pause(3, 6)); break; }
            act(a, std::fmod(w.t, 3.f) < 1.6f ? Act::HoldHand : Act::Wave, hand_.p, 1.1f, 0.3f), lean(0.12f, 0.06f * std::sin(w.t * 2));
            if (w.t > a.span) m.trust = clampf(m.trust + 0.004f, -1, 1), end(0.5f);
            break;
        case D_APPEAL: {
            const bool giant = hand_.there && length(hand_.p - s) < 0.4f;
            look(w.t < 0.8f && boxR > 0 ? boxAt : giant ? hand_.p : eye);
            if (w.step == 0) { talk(a, a.passed || a.e.mind.why.due(0.5f) ? Topic::Appeal : Topic::BoxWish, 0.55f, fx), next(a.e.mind.why.pause(2.5f, 4.5f)); break; }
            if (a.order.left <= 0.05f) act(a, one({Act::Cheer, Act::Wave, Act::Point, Act::ChestThump, Act::Clasp}), a.e.mind.why.due(0.4f) && boxR > 0 ? boxAt : eye, 1.2f, a.e.mind.why.pause(0.7f, 1.2f)), lean(-0.08f, 0.06f * std::sin(w.t * 7));
            // hops, to be seen above the others
            if (!a.lying && !a.air && a.gait.kind == Gait::None && a.e.mind.why.builds(dt * 1.3f)) { Body& b = phys.bodies[size_t(a.body)]; b.wake(), kick(a, vec3{0, a.e.mind.why.range(0.28f, 0.45f), 0}); }
            if (w.t > a.span) end(0.3f);
            break;
        }
        case D_BOARD: {
            if (boxR <= 0) { end(-0.1f); break; }
            if (w.step == 0) {
                if (line) { a.place = AT_LOOSE, a.slot = -1, a.passed = a.passed || false; stopGait(a); break; }
                look(boxAt);
                if (fresh) talk(a, Topic::BoxClimb, 0.5f, fx);
                // somebody else has the same idea
                for (auto& k : actors)
                    if (k.get() != &a && !k->e.dead && !k->held && k->will.busy && k->will.now.deed == D_BOARD && flat(foot(*k) - f) < 0.050f && a.peckT <= 0) {
                        a.peckT = 1.6f, talk(a, Topic::BoxWar, 0.75f, fx, k->e.id);
                        const vec3 d = normalize(vec3{foot(*k).x - f.x, 0, foot(*k).z - f.z} + vec3{1e-4f, 0, 0});
                        act(a, Act::Push, shoulder(*k), 1.4f, 0.5f), knock(*k, d * 0.0075f, shoulder(*k), 0.5f), feel(*k, S_PUSHED, 0.8f, e.id, s), fx.play(Snd::Slap, s, 0.35f, 1.1f);
                        if (k->e.hands() && k->e.mind.why.due(0.55f)) queue(*k, D_FIGHT, e.id, -1, true, f, 0.034f), k->will.drop();
                        break;
                    }
                a.peckT = std::max(0.f, a.peckT - dt);
                if (go(vec3{boxFront.x, f.y, boxFront.z}, 0.026f, 0.9f)) next(0.9f);
                break;
            }
            // hands on the edge, one swing, and over; that is a gift, or it is not
            if (!boxOpenSide(s) || flat(boxFront - f) > 0.05f) { w.step = 0, w.t = 0; if (++a.marks > 4) end(-0.3f); break; }
            const vec3 rim = lerp(boxFront, boxAt, 0.6f) + vec3{0, 0.012f, 0};
            look(rim), act(a, Act::Climb, rim, 1.4f, 0.25f), lean(0.12f);
            if (w.t < a.span) break;
            Body& b = phys.bodies[size_t(a.body)];
            stopGait(a), b.wake();
            if (a.e.mind.why.due(0.10f + 0.85f * m.trait[AGILE] + 0.10f * m.trait[VIGOUR])) {
                boarding = e.id, talk(a, Topic::BoxIn, 0.6f, fx), feel(a, S_BOXED, 0.8f), end(1);
            } else {
                b.v += normalize(vec3{f.x - boxAt.x, 0, f.z - boxAt.z} + vec3{1e-4f, 0, 0}) * 0.25f + vec3{0, 0.30f, 0}, a.gait.daze = 0.6f, feel(a, S_FALL, 0.5f);
                if (++a.marks > 2) end(-0.4f); else w.step = 0, w.t = 0;
            }
            break;
        }
        default: end(0); break;
    }
}

// ------------------------------------------------------------------------------------------------ after the fight
// The blows are over; what comes now shows who they are.
void Stage::aftermath(Actor& w, Actor& l, Fx& fx) {
    Mind &m = w.e.mind, &q = l.e.mind;
    w.will.chained = l.will.chained = 0;
    w.lastFoe = l.e.id, w.foeT = 45, l.lastFoe = w.e.id, l.foeT = 90;
    l.tale = {S_PUNCHED, w.e.id, -0.8f, 0};
    const vec3 there = foot(l);
    const bool line = rooted(w);
    const float scum = m.scum();
    const bool hurt = w.e.exposed() > 0.05f || w.e.bleeding() > 0.05f, bare = l.e.naked();
    if (line) { queue(w, D_PANT); if (scum > 0.4f) queue(w, D_STRUT); }
    else if (w.guilt > 0.5f) {                                    // what have I done
        queue(w, D_PANT), queue(w, D_SORRY, l.e.id, -1, false, there, 0.07f);
        if (l.e.exposed() > 0.05f) queue(w, w.putty > 0 ? D_PUTTY : w.e.naked() ? D_LICKWOUND : D_DRESS, l.e.id, -1, false, there, 0.038f);
        queue(w, D_GO, -1, -1, false, spot(w, 0.06f, 0.2f), 0.025f);
    } else if (m.trait[CRUEL] > 0.62f && w.e.mind.why.due(m.trait[CRUEL]) && w.e.hands()) {
        // off with it to a place where nobody looks on, and there it goes on
        if (site == HOME && storeyOf(there) >= 0 && l.lying && w.lastHaul != l.e.id && w.e.mind.why.due(0.55f * m.trait[CRUEL])) w.lastHaul = l.e.id, queue(w, D_HAULOFF, l.e.id, -1, false, there, 0.040f);
        else if (!bare && w.e.mind.why.due(0.6f)) queue(w, D_HUMILIATE, l.e.id, -1, false, there, 0.034f);
        if (l.e.sees() > 0 && l.lying && w.e.mind.why.due(0.5f * m.trait[CRUEL])) queue(w, D_GOUGE, l.e.id, -1, false, there, 0.034f);
        queue(w, D_LOOT, l.e.id, -1, false, there, 0.038f), queue(w, D_STRUT);
    } else if (scum > 0.42f) {
        if (worth(l.purse, 3) > 0.1f || l.item >= 0 || l.putty > 0 || l.ammo > 0) queue(w, D_LOOT, l.e.id, -1, false, there, 0.038f);
        else if (!bare && w.e.hands() && w.e.mind.why.due(0.3f)) queue(w, D_STRIPROB, l.e.id, -1, false, there, 0.034f);
        queue(w, D_STRUT), queue(w, D_PANT);
        if (hurt && w.e.hands()) queue(w, w.putty > 0 ? D_PUTTY : w.e.naked() ? D_LICKWOUND : D_DRESS);
        queue(w, D_GO, -1, -1, false, spot(w, 0.06f, 0.2f), 0.025f);
    } else {
        queue(w, D_PANT);
        if (hurt && w.e.hands()) queue(w, D_CHECKUP), queue(w, w.putty > 0 ? D_PUTTY : w.e.naked() ? D_LICKWOUND : D_DRESS);
        queue(w, D_GO, -1, -1, false, spot(w, 0.06f, 0.2f), 0.025f);
    }
    // (to go off after that is no walk for pleasure: one does it hurt and angry, too)
    // the one who lost: away from there, then it looks at itself
    const bool bleeding = l.e.exposed() > 0.05f || l.e.bleeding() > 0.05f;
    if (!line) {
        queue(l, D_CHECKUP);
        if (bleeding && l.e.hands()) queue(l, l.putty > 0 ? D_PUTTY : l.e.naked() ? D_LICKWOUND : D_DRESS);
        Actor* pal = dearest(l, 0.08f);
        if (pal && way(foot(l), foot(*pal)) < 0.6f && w.e.mind.why.due(0.75f)) queue(l, D_TELLON, pal->e.id, w.e.id, false, foot(*pal), 0.08f);
        else if (q.trait[TEARFUL] > 0.45f || q.weeper) queue(l, D_SOB);
        if (q.trait[GRUDGE] > 0.6f && l.vow == -1 && q.relation(w.e.id).like < -0.55f) l.vow = w.e.id;
        queue(l, q.trait[GRUDGE] > 0.6f ? D_PLOT : D_GO, -1, -1, false, spot(l, 0.05f, 0.15f), 0.025f);
    } else queue(l, D_CHECKUP);
    // whoever has been watching has something to say about it
    int said = 0;
    for (auto& k : actors) {
        if (k.get() == &w || k.get() == &l || k->e.dead || k->held || length(foot(*k) - there) > 0.32f) continue;
        k->e.mind.relation(w.e.id).respect = sat(k->e.mind.relation(w.e.id).respect + 0.06f);
        if (std::fabs(k->tale.charge) < 0.5f) k->tale = {S_PUNCHED, w.e.id, -0.55f, 0};
        if (!said && k->speaking <= 0 && k->e.mind.why.due(0.35f)) said++, answers_.push_back({k->e.mind.why.pause(0.9f, 2.2f), k->e.id, -1, Topic::WatchFight, 0.35f});
    }
    (void)fx;
}

// ------------------------------------------------------------------------------------------------ dying, and after
// The blood has run out. A minute is left, less if nobody comes.
void Stage::passing(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    const float bl = e.bleeding();
    a.fading = lived_;
    // its life passes before its eyes: that takes its time, and it looks at nothing here any more
    if (!a.past.empty()) {
        if (a.lantern <= 0) a.dying = std::max(a.dying, a.past.size() > 1 ? 13.f : 9.f), a.lantern = 0.001f;
        a.lantern += dt;
        const bool looks = a.lantern > 1 && std::fmod(a.lantern, 7.f) < 4.5f;
        if (looks && !a.held) a.regard = restToWorld(a, {6, 95, 60}), a.regardT = 0.3f, m.emo[PANIC] *= std::exp(-0.9f * dt), m.emo[FEAR] *= std::exp(-0.6f * dt), m.emo[RELIEF] = std::max(m.emo[RELIEF], 0.45f);
    }
    a.dying -= dt * (0.55f + 1.2f * sat(bl * 2));
    m.phys[ADRENALINE] *= std::exp(-0.4f * dt), m.phys[HEART] = std::max(m.phys[HEART] - 0.05f * dt, 0.05f), m.phys[SHOCK] = sat(m.phys[SHOCK] + 0.05f * dt);
    e.blood = std::max(e.blood, rules::BLOOD_FATAL + 0.002f);
    // somebody has stopped the blood in time, and there is nothing else that is killing it
    if (bl < 0.035f && a.dying > 1.5f && e.organs.oxygen > 0.3f && e.leak < 0.3f && e.doom(nullptr, rules::BLOOD_FATAL + 0.09f) < 0.96f) {
        a.dying = 0, a.lantern = 0, a.farewell = false, e.blood = std::max(e.blood, rules::BLOOD_FATAL + 0.09f), e.toll.cause = 0;
        e.toll.worn = std::min(e.toll.worn + 0.16f, 1.5f);          // nobody comes back from there as often as he likes
        feel(a, S_RESCUED, 0.9f, a.struckBy), talk(a, Topic::HelpBack, 0.3f, fx);
        return;
    }
    Actor* pal = dearest(a, 0.15f);
    if (pal && a.e.mind.why.builds(dt * 0.8f)) feel(*pal, S_FRIEND_DYING, sat(0.4f + bond(*pal, e.id)), e.id, restToWorld(a, {0, 50, 8}));
    if (a.order.left <= 0.05f && e.hands()) {
        if (pal && length(foot(*pal) - foot(a)) < 0.08f) act(a, Act::HoldHand, restToWorld(*pal, {0, 34, 9}), 1.5f, 1), a.regard = restToWorld(*pal, {0, 55, 8}), a.regardT = 1;
        else if (pal && length(foot(*pal) - foot(a)) < 0.6f) act(a, Act::ReachNothing, restToWorld(*pal, {0, 50, 8}), 1.5f, 1), a.regard = restToWorld(*pal, {0, 55, 8}), a.regardT = 1;
        else act(a, a.e.mind.why.due(0.5f) ? Act::PressWound : Act::ReachNothing, sorest(a), 1.4f, 1.2f);
    }
    if (!a.farewell && a.dying < 5.5f && a.speaking <= 0.1f && m.phys[AWAKE] > 0.12f) {
        a.farewell = true;
        if (pal) {
            call(a, pal->e.id, Topic::LastWords, 0.42f, fx);
            if (length(foot(*pal) - foot(a)) < 0.35f) answers_.push_back({a.speaking + 2.6f, pal->e.id, e.id, Topic::LastReply, 0.6f});
            // what it leaves it
            if (length(foot(*pal) - foot(a)) < 0.10f && worth(a.purse, 3) > 0.1f) pay(a, *pal, 99);
        } else say(a, Topic::LastWords, 0.36f, fx);
        a.dying = std::max(a.dying, a.speaking + 1.2f);
    }
    if (a.dying <= 0) a.dying = 0, kill(a, fx);
}

// Whoever loved it has lost it, whether they were there or not.
void Stage::bereave(Actor& d, int killer) {
    for (auto& up : actors) {
        Actor& a = *up;
        if (&a == &d || a.e.dead) continue;
        forsook(a, d);
        const float love = bond(a, d.e.id);
        if (a.mate == d.e.id) a.mate = -1;
        if (love < 0.22f) continue;
        Loss& l = a.loss;
        if (l.stage != Loss::Nobody && l.stage != Loss::After && l.depth > love) { a.e.mind.add(GRIEF, 0.5f * love); continue; }
        l = {}, l.stage = Loss::Denial, l.who = d.e.id, l.depth = love, l.killer = killer;
        a.will.chained = 0;
        // it sees it happen, or it does not know yet and will find it
        const bool saw = length(foot(a) - foot(d)) < 0.5f && !a.hidden;
        if (saw && !a.held) queue(a, D_CHECK, d.e.id, -1, true, foot(d), 0.040f), a.will.drop(), a.think = 0.4f;
        if (killer >= 0) { Relation& r = a.e.mind.relation(killer); r.like = clampf(r.like - 0.9f * love, -1, 1); }
    }
}
// Grief is not one thing. Each of them has a way of its own, and it does not come out as it went in.
void Stage::grieve(Actor& a, float dt, Fx& fx) {
    Loss& l = a.loss;
    Eraser& e = a.e;
    Mind& m = e.mind;
    l.t += dt;
    Actor* d = l.who >= 0 ? find(l.who) : nullptr;
    if (l.stage == Loss::Denial) {
        m.add(DISTRESS, 0.05f * l.depth * dt);
        if ((!d && l.t > 6) || l.t > 90) l.stage = Loss::Pain, l.t = 0, feel(a, S_FRIEND_DEAD, sat(0.4f + 0.6f * l.depth), l.who);          // nothing left to look at
        return;
    }
    if (l.stage != Loss::Pain) return;
    m.emo[GRIEF] = std::max(m.emo[GRIEF], (l.path == Loss::Empty ? 0.65f : 0.45f) * l.depth * std::exp(-l.t / 400));
    if (l.path == Loss::Open && l.t > 5) {
        // somebody who was everything to it is not left lying there
        if (d && a.keep.how == life::Keep::None && a.keep.who != l.who) if (const auto how = keepsHow(a, *d); how != life::Keep::None) {
            const int token = a.keep.token;
            a.keep = {}, a.keep.how = how, a.keep.who = l.who, a.keep.token = token;
            m.add(DESPAIR, 0.9f * l.depth), m.stress += 6 * l.depth;
            l.path = how == life::Keep::Lives ? Loss::Hauls : Loss::Talks;
            queue(a, D_KEEP, d->e.id, -1, true, foot(*d), 0.042f);
            return;
        }
        // which way it goes
        struct Way { Loss::Path p; float w; } ways[] = {
            {Loss::Keeps, 0.45f + 0.5f * m.trait[LOYAL] + 0.3f * m.trait[OBSESSIVE]},
            {Loss::Hauls, d && d->body >= 0 && e.hands() && site != FACTORY ? -0.25f + 0.8f * m.trait[LOYAL] + 0.6f * m.trait[OBSESSIVE] + 0.5f * l.depth - 0.4f * m.trait[CLEAN] : -1.f},
            {Loss::Empty, -0.05f + 0.6f * m.trait[TEARFUL] + 0.5f * (1 - m.trait[RESILIENT]) + 0.4f * m.emo[DESPAIR]},
            {Loss::Vengeance, l.killer != -1 ? -0.1f + 0.7f * m.trait[GRUDGE] + 0.6f * m.trait[TEMPER] + 0.3f * m.trait[BRAVADO] - 0.4f * m.trait[COWARD] : -1.f},
            {Loss::ForOthers, -0.15f + 0.8f * m.trait[EMPATHY] + 0.4f * m.trait[RESILIENT] + 0.3f * m.social},
            {Loss::Talks, 0.05f + 0.5f * m.trait[TALKATIVE] + 0.4f * m.trait[SUPERSTITIOUS] + 0.4f * m.phys[DEMENTIA]}};
        float top = -1;
        for (const Way& w : ways) if (const float s = w.w + 0.35f * a.e.mind.why.range(0, 1); s > top) top = s, l.path = w.p;
        switch (l.path) {
            case Loss::Vengeance: l.path = Loss::Open, l.t = -1e4f, a.vow = l.killer, queue(a, D_VOW, -1, l.killer, true); break;          // the vow itself settles it
            case Loss::Hauls: if (d) queue(a, D_HAUL, d->e.id, -1, true, foot(*d), 0.040f); break;
            case Loss::Empty: say(a, Topic::GriefNumb, 0.22f, fx), m.add(DESPAIR, 0.6f * l.depth); break;
            case Loss::Keeps: if (d) queue(a, D_MOURN, d->e.id, -1, true, foot(*d), 0.045f); break;
            default: queue(a, D_SOB); break;
        }
        // nobody left at all
        bool other = false;
        for (const Relation& r : m.relations) if (r.id != l.who && r.bond > 0.2f) if (Actor* o = find(r.id); o && !o->e.dead) other = true;
        if (!other && l.depth > 0.35f) queue(a, D_SOB), answers_.push_back({a.e.mind.why.pause(5, 9), e.id, -1, Topic::AllAlone, 0.32f}), m.add(LONELY, 0.7f), m.add(DESPAIR, 0.3f * l.depth);
        return;
    }
    if (a.speaking <= 0 && !a.held && a.e.mind.why.builds(dt * 0.035f)) {
        if (l.path == Loss::Talks) { if (d && length(foot(*d) - foot(a)) < 0.12f) a.regard = restToWorld(*d, {0, 55, 8}), a.regardT = 3; talk(a, Topic::GriefTalk, 0.26f, fx); }
        else if (l.path == Loss::Keeps && (a.relic || a.keep.token)) talk(a, Topic::Keepsake, 0.26f, fx);
        else if (l.path == Loss::Empty) talk(a, Topic::GriefNumb, 0.2f, fx);
        else talk(a, Topic::GriefCry, 0.4f, fx);
    }
}
