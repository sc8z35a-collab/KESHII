// What goes on before the inspector's eyes: flaws behind a hand, neighbours denounced, his habits read, and somebody from head office.
#include "game/game.h"

using namespace mind;
using namespace rules;

static void startle(Mind& m, float k) { m.phys[ADRENALINE] = sat(m.phys[ADRENALINE] + 0.5f * k), m.add(INTEREST, 0.5f * k), m.add(FEAR, 0.10f * k * (0.5f + m.trait[JUMPY])); }

// ------------------------------------------------------------------------------------------------ his habits
// What usually comes after the last thing he did with this one.
Step Game::expected(const Actor& a, float& sure) const {
    const float* row = routine[a.step < STEPS ? a.step : 0];
    float sum = 1.2f, best = 0;
    int at = G_NONE;
    for (int i = 0; i < STEPS; i++) {
        sum += row[i];
        if (row[i] > best) best = row[i], at = i;
    }
    sure = best / sum;
    return Step(at);
}
void Game::step(Actor& a, Step what, Fx& fx) {
    if (a.e.dead) { a.step = what; return; }
    const Step was = Step(a.step);
    if (was == what && what != G_THROW) return;
    float sure = 0;
    const Step guess = expected(a, sure);
    Mind& m = a.e.mind;
    if (a.wise > 0.15f && sure > 0.42f) {
        if (guess == what) stage().feel(a, S_FORESEEN, a.wise), a.braced = std::max(a.braced, 0.9f * a.wise);
        else {
            // ready for something else altogether
            startle(m, 0.6f * a.wise), m.add(FEAR, 0.30f * a.wise * (0.4f + m.trait[COWARD])), a.braced = 0;
            a.wise *= 0.94f;
            if (a.wise > 0.4f) stage().cry(a, Voice::Gasp, 0.35f, fx);
        }
    } else a.braced = 0;
    for (float& r : routine[was < STEPS ? was : 0]) r *= 0.94f;
    routine[was < STEPS ? was : 0][what] += 1;
    a.step = what;
    // everybody who can see it draws his own conclusions
    const vec3 here = stage().foot(a);
    for (auto& w : factory.actors) {
        if (w.get() == &a || w->e.dead || w->hidden || &stage() != &factory) continue;
        const float d = length(factory.foot(*w) - here);
        if (d > 0.8f) continue;
        Mind& k = w->e.mind;
        const float quick = 0.045f * (0.25f + k.trait[LEARNING] + 0.5f * k.trait[FOCUS] + 0.4f * k.trait[MEMORY] - 0.6f * k.emo[PANIC] - 0.5f * k.emo[DESPAIR]) * (1.1f - d);
        if (w->wise > 0.35f && sure > 0.5f && guess != what) {
            // "that is not what comes next": they look at each other
            startle(k, 0.35f * w->wise), k.add(FEAR, 0.12f * w->wise), w->regard = here + vec3{0, 0.05f, 0}, w->regardT = 1.2f;
            w->wise *= 0.97f;
        } else w->wise = sat(w->wise + std::max(quick, 0.f) * (1 - w->wise));
    }
}

// ------------------------------------------------------------------------------------------------ deceit
// Caught: the hand comes away and there it is.
void Game::unmask(Actor& a, Fx& fx) {
    if (a.sly <= 0.05f) return;
    Stage& s = stage();
    Mind& m = a.e.mind;
    a.sly = 0, a.order.left = 0;
    if (a.faked) a.faked = false, a.e.seenShape = sat(a.e.shape - 0.8f * a.e.damage()), fx.play(Snd::Deny, s.foot(a), 0.4f, 1.2f), fx.haptic(0.4f, 1);
    m.add(SHAME, 0.55f), startle(m, 0.4f);
    if (m.trait[TEMPER] + m.trait[BRAVADO] + 0.5f * m.trait[PRIDE] > 1.45f) {
        m.add(ANGER, 0.5f), s.say(a, Topic::InsultBack, 0.7f, fx);
        a.order = {Act::HandsHips, cam.pos, 1.1f, 2.4f};
    } else {
        m.add(FEAR, 0.45f), m.add(DISTRESS, 0.3f), s.say(a, Topic::Plead, 0.7f, fx);
        a.order = {Act::Beg, cam.pos, 1.1f, 3};
    }
    shown_ = a.e.id, shownT_ = 3;
}
void Game::wiles(float dt, Fx& fx) {
    tattleT_ -= dt;
    for (size_t i = 0; i < factory.actors.size(); i++) {
        Actor& a = *factory.actors[i];
        Eraser& e = a.e;
        Mind& m = e.mind;
        a.braced = std::max(0.f, a.braced - 0.25f * dt);
        if (e.dead || a.escapee || a.hidden || a.place == AT_BOX) { a.sly = 0; continue; }
        const vec3 f = factory.foot(a);
        const float near = length(f - cam.pos);
        // ---- has it anything to hide, and is it the kind that does?
        const bool torn = e.damage() > 0.012f, bent = e.shape < 0.52f;
        if (a.tellT == 0) {
            a.tellT = a.e.mind.why.range(5, 16);
            const float wants = 0.75f * m.trait[DECEIT] + 0.35f * m.need[N_SHIPPING] + 0.25f * m.trait[GREED] + 0.2f * m.trait[VAIN] - 0.45f * m.trait[DUTIFUL] - 0.8f * m.emo[DESPAIR] - 0.4f * m.emo[PANIC];
            if ((torn || bent) && wants > 0.52f && !m.contrary) a.sly = sat(0.45f + wants - 0.52f);
        }
        a.tellT = std::max(a.tellT - dt, 0.001f);
        if (a.sly > 0.05f) {
            // the longer it is looked at closely, the harder it gets
            const float stare = a.held ? 0.05f + 0.10f * sat(1 - near / 0.45f) : a.place == AT_TABLE ? 0.03f : 0.f;
            a.sly -= dt * stare * (0.4f + m.trait[COWARD] + 0.5f * m.trait[JUMPY] - 0.3f * m.trait[BRAVADO]);
            m.phys[SWEAT] = std::max(m.phys[SWEAT], 0.35f + 0.6f * (1 - a.sly)), m.phys[TREMOR] = std::max(m.phys[TREMOR], 0.18f + 0.3f * (1 - a.sly));
            if (m.emo[PANIC] > 0.6f || m.painTotal() > 0.75f || m.ordeal.rules()) a.sly = 0;       // no strength left for that
            else if (a.sly < 0.14f) a.sly = 0.10f, unmask(a, fx);
            else if (near < 0.75f && (a.held || a.place == AT_TABLE || a.place == AT_TRAY || (a.place == AT_BELT && i < 4))) {
                const vec3 r = torn ? factory.sorest(a) : vec3{0, 26, 9};
                a.order = {torn ? Act::HoldWound : Act::HugSelf, factory.restToWorld(a, r), 1.25f, 0.3f};
                if (a.e.mind.why.builds(dt * 0.25f) && a.speaking <= 0) factory.say(a, m.trait[PRIDE] > 0.55f ? Topic::Boast : Topic::BoxJoy, 0.4f, fx);
            }
        }
        // ---- it knows what comes next and gets ready
        if (a.wise > 0.28f && a.sly <= 0.05f && (a.held || a.place == AT_TABLE) && a.order.left <= 0 && m.emo[DESPAIR] < 0.6f && !m.ordeal.rules()) {
            float sure = 0;
            const Step g = expected(a, sure);
            if (sure > 0.42f) {
                const Act k = g == G_THROW ? Act::Brace : g == G_STRIP ? Act::HoldSleeve : g == G_PULL ? Act::HugSelf : g == G_PIN ? Act::ArmOverBrow : g == G_PIT ? Act::PushAway : g == G_BOX || g == G_TRAY ? Act::RubHands : Act::Count;
                if (k != Act::Count) a.order = {k, g == G_PIT ? cam.pos : factory.restToWorld(a, {0, 30, 9}), 0.55f + 0.7f * a.wise * sure, 0.5f};
                a.braced = std::max(a.braced, 0.6f * a.wise * sure);
            }
        }
        // ---- "look at that one rather than at me"
        if (tattleT_ > 0 || a.held || a.speaking > 0 || a.foe >= 0 || a.bolted || near > 1.1f || a.order.left > 0 || m.ordeal.rules()) continue;
        if (a.place != AT_BELT && a.place != AT_TRAY && a.place != AT_TABLE) continue;
        const float spite = 0.45f * m.trait[DECEIT] + 0.4f * m.trait[SELFISH] + 0.35f * m.trait[JEALOUS] + 0.3f * m.need[N_SHIPPING] - 0.6f * m.trait[EMPATHY] - 0.2f * m.trait[DUTIFUL] - 0.5f * m.emo[DESPAIR];
        if (spite < 0.52f || a.e.mind.why.range(0, 1) > dt * 0.20f * spite) continue;
        Actor* o = nullptr;
        float best = 0.05f;
        for (auto& q : factory.actors) {
            if (q.get() == &a || q->e.dead || q->hidden || length(factory.foot(*q) - f) > 0.22f) continue;
            const float flaw = 2.5f * q->e.damage() + sat(0.6f - q->e.shape) + 0.5f * q->sly + 0.3f * q->e.dirt - 0.5f * std::max(0.f, m.relation(q->e.id).like);
            const float lie = m.trait[DECEIT] > 0.7f ? 0.12f : 0.f;                       // some do not need a reason
            if (flaw + lie > best) best = flaw + lie, o = q.get();
        }
        if (!o) continue;
        tattleT_ = a.e.mind.why.range(9, 22);
        a.order = {Act::Point, factory.restToWorld(*o, {0, 34, 8}), 1.3f, 2.8f};
        a.regard = cam.pos, a.regardT = 2.4f, a.gloat = 0.5f;
        factory.say(a, Topic::Rumour, 0.55f, fx);
        factory.feel(*o, S_ACCUSED, 0.9f, a.e.id, f + vec3{0, 0.05f, 0});
        if (o->sly > 0.05f && a.e.mind.why.due(0.45f)) unmask(*o, fx);
        else o->regard = f + vec3{0, 0.05f, 0}, o->regardT = 2;
    }
}

// ------------------------------------------------------------------------------------------ from head office
void Game::audit(float dt, Fx& fx) {
    if (auditIn > 0 || phase != Phase::Work) return;
    if (auditT_ < 0) {
        // some time during that day; the manager keeps out of the way
        if (auditAt_ <= 0) auditAt_ = clock + why.range(45, 170);
        if (clock < auditAt_ || bossT_ >= 0 || site_ != FACTORY) return;
        auditT_ = AUDIT_SECONDS, blame_ = 0, praise_ = 0, stepT_ = 0, auditDone_ = 0;
        fx.play(Snd::Door, {-2.5f, 0.3f, 1}, 0.6f, 0.65f);
        bossWait_ = std::max(bossWait_, 70.f);
    }
    const float t = AUDIT_SECONDS - auditT_;               // since he came in
    auditT_ -= dt, stepT_ -= dt;
    if (stepT_ <= 0 && (t < 6 || auditT_ < 5)) {
        stepT_ = 0.72f;
        const float d = t < 6 ? 1 - t / 6 : 1 - auditT_ / 5;
        fx.play(Snd::Step, cam.pos + vec3{-1.9f * d * 2, -0.9f, 0.7f}, 0.85f * (1 - 0.75f * d), 0.82f);
    }
    if (t > 5 && why.builds(dt * 0.5f)) factory.tell(S_MANAGER, {0.1f, 0.1f, 0.2f}, 1.6f, 0.9f);
    // what lies about speaks for itself
    if (t > 8 && !(auditDone_ & 1)) {
        auditDone_ |= 1;
        float blood = 0;
        for (const Patch& p : factory.fluids.patches) blood += p.bloody();
        int dead = 0;
        for (auto& a : factory.actors) dead += a->e.dead;
        blame_ += 0.6f * sat(blood * 5) + 0.7f * float(dead) + 0.4f * sat(glove);
    }
    // ---- one after the other they make up their minds: point at him, keep quiet, or speak up for him
    if (t > 6 && auditT_ > 5 && why.builds(dt * 1.1f)) {
        std::vector<Actor*> asked;
        for (auto& a : factory.actors) if (!a->e.dead && !a->held && !a->hidden && a->place != AT_BOX && a->speaking <= 0 && !(a->heard)) asked.push_back(a.get());
        if (!asked.empty()) {
            Actor& a = *asked[size_t(a.e.mind.why.turn(int(asked.size())))];
            Mind& m = a.e.mind;
            a.heard = true;
            const float wrong = m.belief[B_HAND_CRUEL] - 0.8f * m.belief[B_HAND_KIND] + 0.35f * m.expects(C_HAND, O_PAIN) + 0.6f * (0.4f - m.grip) + 0.4f * m.trait[GRUDGE] * m.emo[ANGER];
            const float nerve = 0.55f * m.trait[BRAVADO] + 0.45f * m.trait[TEMPER] + 0.3f * m.trait[IMPULSE] - 0.65f * m.trait[COWARD] - 0.8f * m.emo[DESPAIR] + 0.25f;
            const vec3 him = cam.pos - vec3{0, 0.03f, 0};
            if (wrong > 0.18f && nerve > 0.10f) {
                // the finger is meant for whoever is holding the phone
                blame_ += 0.55f + 0.6f * sat(wrong);
                a.order = {Act::Point, him, 1.6f, 6}, a.regard = him, a.regardT = 5;
                m.add(ANGER, 0.4f), factory.say(a, a.e.mind.why.due(0.5f) ? Topic::KnowCruel : Topic::Hate, 0.95f, fx), fx.haptic(0.35f, 1);
                factory.tell(S_WARNED, factory.foot(a), 0.4f, 0.3f, a.e.id, a.e.id);
            } else if (wrong > 0.18f) {
                // it would have so much to tell; but he will still be here tomorrow, and the visitor will not
                m.add(FEAR, 0.35f), a.order = {Act::CoverMouth, him, 1.2f, 4}, a.regard = him, a.regardT = 3;
            } else if (m.belief[B_HAND_KIND] > m.belief[B_HAND_CRUEL] + 0.08f && m.trait[TRUSTING] + m.trait[DUTIFUL] + m.trait[POLITE] > 1.0f) {
                praise_ += 0.8f;
                a.order = {a.e.mind.why.due(0.5f) ? Act::HandOnChest : Act::Wave, him, 1.3f, 4}, a.regard = him, a.regardT = 3;
                factory.say(a, Topic::KnowKind, 0.6f, fx);
            }
        }
    }
    if (auditT_ > 0) return;
    // ---- he writes it down and leaves
    auditT_ = -1, auditAt_ = 0, auditIn = float(AUDIT_FROM + why.turn(AUDIT_SPAN));
    for (auto& a : factory.actors) a->heard = false;
    const float left = blame_ - 0.7f * praise_;
    if (left > 0.4f) {
        const int fine = int(lround(std::min(left, 4.f) * FINE_AUDIT / 10)) * 10;
        tally.audit = -fine, career.merit = std::max(0.f, career.merit - 1.6f * std::min(left, 4.f)), suspicion = std::min(0.9f, suspicion + 0.2f);
        scold_ = 3, scoldT_ = 3.2f, scoldYen_ = fine, coin_ = -fine, coinT_ = 3;
        fx.play(Snd::Sting, ear, 0.8f, 0.9f), fx.play(Snd::Stamp, ear, 0.9f, 0.7f), fx.haptic(1, 2);
    } else if (praise_ > 0.5f) {
        tally.audit = AUDIT_BONUS, career.merit = std::min(MERIT_MAX, career.merit + 1.5f), coin_ = AUDIT_BONUS, coinT_ = 3;
        fx.play(Snd::Coin, ear, 0.8f, 1), fx.haptic(0.5f, 1);
    }
    blame_ = praise_ = 0;
}
