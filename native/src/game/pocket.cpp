// The inspector's own hand: blood that stays on it, hunger that makes it shake, and the pocket with whoever is inside.
#include "game/game.h"

using namespace mind;
using namespace rules;

// 0 steady .. 1 hardly able to hold anything.
float Game::unsteady() const { return sat(std::max((40 - food) / 40, (34 - drink) / 34)); }

void Game::handState(float dt, Fx& fx) {
    // ---- empty stomach, dry mouth: the fingers tremble, and now and then they jump
    const float k = unsteady(), t = phaseT_ + shiftT_;
    twitchT_ -= dt * (0.3f + 1.7f * k);
    if (k > 0.12f && twitchT_ < 0) twitchT_ = rng.range(1.6f, 4.5f), twitch_ = rng.chance(0.5f) ? 1.f : -1.f, fx.haptic(0.25f * k);
    twitch_ = approach(twitch_, 0, 9, dt);
    tremor_ = vec2{noise1(t * 8.5f, 31) + 0.5f * noise1(t * 17, 32), noise1(t * 9.3f, 33) + 0.5f * noise1(t * 19, 34)} * (0.0085f * k) + vec2{0.7f, -0.5f} * (0.042f * k * twitch_);
    Actor* a = held.kind == 1 ? stage().find(held.id) : nullptr;
    if (a && !a->e.dead && k > 0.3f && std::fabs(twitch_) > 0.96f) {
        // the grip closes harder than it should
        stage().feel(*a, S_SQUEEZE, 0.3f + 0.6f * k, -1, held.at);
        a->e.bruise = sat(a->e.bruise + 0.06f * k), a->squash = 0;
        if (k > 0.65f && rng.chance(0.3f)) a->e.inner = sat(a->e.inner + 0.25f), a->retchT = 0.6f;
    }
    // ---- blood on the glove
    if (a) stainFrom(*a, dt);
    if (held.kind == 2) glove = sat(glove + dt * 0.10f);
    if (washT_ > 0) {
        washT_ -= dt, glove = std::max(0.f, glove - dt * 1.1f);
        if (washT_ <= 0) glove = 0, fx.haptic(0.2f);
    }
    gloveT_ -= dt;
    if (glove > 0.22f && hand_.there && gloveT_ < 0) gloveT_ = 0.6f, stage().tell(S_GLOVE, hand_.p, 0.26f, sat(0.25f + glove), held.id);
}
void Game::stainFrom(Actor& a, float dt) {
    const float b = a.e.bleeding();
    glove = sat(glove + dt * (0.22f * sat(b) + 0.10f * std::max(a.e.mouth, a.e.eyes)));
}

// ------------------------------------------------------------------------------------------------- the pocket
void Game::intoPocket(Actor& a, Fx& fx) {
    Stage& s = stage();
    const int id = a.e.id, twin = a.fused;
    s.feel(a, S_POCKETED, 1);
    const vec3 at = held.at;
    const bool runaway = a.escapee;
    drop({}, fx);
    auto up = s.take(id);
    up->place = AT_POCKET, up->escapee = up->lodger = false, up->tile = (tiles.drop(up->tile), -1);
    pocket.push_back(std::move(up));
    if (twin >= 0) if (auto t = s.take(twin)) t->place = AT_POCKET, t->escapee = t->lodger = false, t->tile = (tiles.drop(t->tile), -1), pocket.push_back(std::move(t));      // where the one goes the other goes
    // taking a runaway home is the one theft nobody minds
    if (!runaway && s.site == FACTORY) factory.misdeeds.push_back({2, 0.8f, at});
    fx.play(Snd::Swish, ear, 0.6f, 0.7f), fx.haptic(0.5f, 1);
    stirT_ = rng.range(1.5f, 4);
}
// Pulled out between two fingers, whenever he likes; what then becomes of it is up to him.
void Game::outOfPocket(Touch& t, Fx& fx) {
    if (pocket.empty() || held.kind) return;
    Stage& s = stage();
    if (s.site == PIT) return;
    std::unique_ptr<Actor> up = std::move(pocket.back());
    pocket.pop_back();
    vec3 o, d;
    ray(t.p, o, d);
    const vec3 at = o + d * (atHome() ? clampf(dist_ * 0.8f, 0.14f, 0.6f) : 0.34f);
    up->place = atHome() ? AT_HOME : AT_LOOSE;
    Actor& a = s.spawn(std::move(up), at - vec3{0, 0.045f, 0}, std::atan2(cam.pos.x - at.x, cam.pos.z - at.z));
    s.repaint(a, fx);
    if (a.fused >= 0) for (size_t i = 0; i < pocket.size(); i++) if (pocket[i]->e.id == a.fused) {
        std::unique_ptr<Actor> t = std::move(pocket[i]);
        pocket.erase(pocket.begin() + long(i));
        t->place = a.place;
        Actor& q = s.spawn(std::move(t), s.foot(a) + toMat(s.phys.bodies[size_t(a.body)].q) * vec3{0.0295f, 0, 0}, std::atan2(cam.pos.x - at.x, cam.pos.z - at.z));
        s.repaint(q, fx);
        break;
    }
    if (s.site == FACTORY) factory.misdeeds.push_back({2, 0.35f, at});       // the camera sees where it came from
    t.role = Touch::Grab, t.kind = 1, t.target = a.e.id, t.hit = s.boxOf(a).c, t.lifted = false;
    grab(t, fx);
    fx.play(Snd::Swish, ear, 0.5f, 1.1f);
}
// They can be felt and heard in there. Some keep still, some cannot bear the dark, and the boss has ears.
void Game::pocketLife(float dt, Fx& fx) {
    stir_ = approach(stir_, 0, 5, dt);
    if (pocket.empty()) return;
    bool hush = false;
    for (const Touch& t : touches) hush |= t.role == Touch::Button && t.button == B_POCKET && t.t > 0.35f && length(t.p - t.p0) < 0.04f;
    float worst = 0;
    Actor* loud = nullptr;
    for (auto& a : pocket) {
        Mind& m = a->e.mind;
        Context c = a->e.context(AT_POCKET);
        c.dt = dt, c.dark = 1, c.company = float(pocket.size() - 1), c.privacy = 0.7f, c.day = day;
        m.tick(c);
        // tight and dark: how that is borne is a matter of character
        const float bad = 0.55f * m.trait[CLAUSTRO] + 0.35f * m.trait[COWARD] + 0.25f * m.trait[TEMPER] - 0.35f * m.trait[TRUSTING] - 0.3f * m.belief[B_HAND_KIND] - (m.contrary ? 0.7f : 0.f);
        if (!hush) m.emo[PANIC] = std::max(m.emo[PANIC], approach(m.emo[PANIC], sat(bad), 0.55f, dt));
        const float u = sat(0.75f * m.emo[PANIC] + 0.45f * m.emo[FEAR] + 0.45f * m.emo[RAGE] + 0.25f * m.painTotal() - 0.3f * m.emo[DESPAIR]);
        if (u + 0.15f * rng.f() > worst) worst = u + 0.15f * rng.f(), loud = a.get();
    }
    if (hush) {
        // a palm laid gently over it
        hushT_ -= dt;
        if (hushT_ < 0) {
            hushT_ = 0.9f, fx.haptic(0.12f);
            for (auto& a : pocket) a->e.mind.feel(S_HUSHED, 0.9f), a->e.mind.feel(S_STROKE, 0.4f);
        }
        stirT_ = std::max(stirT_, 1.5f);
        return;
    }
    if ((stirT_ -= dt) > 0 || !loud) return;
    stirT_ = rng.range(2.5f, 9) * (1.35f - worst);
    const float force = sat(0.25f + 0.9f * worst);
    stir_ = force;
    fx.haptic(0.15f + 0.6f * force, force > 0.6f ? 1 : 0);
    const size_t n = fx.sounds.size();
    Stage& s = stage();
    if (worst > 0.5f) {
        if (rng.chance(0.55f)) s.say(*loud, loud->e.mind.emo[RAGE] > 0.4f ? Topic::Hate : Topic::Panic, 0.5f + 0.4f * worst, fx);
        else s.cry(*loud, loud->e.mind.emo[RAGE] > 0.4f ? Voice::Angry : Voice::Scream, 0.4f + 0.4f * worst, fx);
        fx.play(Snd::Knock, ear, 0.25f * force, 1.6f);
    } else if (rng.chance(0.6f)) s.say(*loud, loud->e.mind.contrary ? Topic::Calm : Topic::Pocket, 0.25f, fx);
    else s.cry(*loud, Voice::Whimper, 0.25f, fx);
    const vec3 where = cam.pos + cam.right * -0.16f - vec3{0, 0.24f, 0} + cam.fwd * 0.05f;
    for (size_t i = n; i < fx.sounds.size(); i++) fx.sounds[i].at = where, fx.sounds[i].wall = 1.4f;
    // whoever listens
    if (phase == Phase::Work && worst > 0.5f) {
        const bool boss = bossT_ > 4 && bossT_ < 13, visitor = auditT_ > 0;
        suspicion += (boss || visitor ? 0.45f : 0.05f) * worst;
        if ((boss || visitor) && rng.chance(0.45f)) scold_ = 2;
        factory.tell(S_NOISE, cam.pos, 0.6f, 0.4f);
    }
}
