// What goes on around it, and what it makes of that. Every situation is recognised from the state of the things themselves -
// where they are, how they move, who they belong to - and answered in its own way: by what is said, done, shown and avoided.
#include "game/stage.h"

using namespace mind;
using namespace will;
// Dislike or fondness, -1..1.
static float fond(const Actor& a, int id) { const Relation* r = a.e.mind.knows(id); return !r ? 0.f : r->like < 0 ? r->like : 0.5f * (r->like + r->bond); }
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

void Stage::aware(Actor& a, float dt, Fx& fx) {
    for (float& x : a.notedT) x = std::max(0.f, x - dt);
    a.caredT = std::max(0.f, a.caredT - dt);
    if ((a.awareT -= dt) > 0) return;
    a.awareT = 0.28f + 0.35f * a.e.mind.why.pause(0, 1) + 0.3f * a.e.mind.stiff();
    if (a.e.dead || a.hidden || a.air || a.place == AT_BOX || a.dying > 0 || a.saves.id >= 0) return;
    Mind& m = a.e.mind;
    if (m.out() || m.ordeal.tier() >= 3 || m.phys[AWAKE] < 0.35f || a.will.nap > 0 || a.agony.stage >= 3) return;
    auto T = [&](Trait t) { return m.trait[t]; };
    const vec3 f = foot(a), s = shoulder(a);
    const bool free = !a.held && !a.pinned && a.talking < 0, hands = a.e.hands() > 0, still = free && a.order.left <= 0.1f && !a.lying && a.gait.kind == Gait::None && !line();
    // the strongest thing of the moment wins
    struct Way { float w = 0.30f; Notice k = Notice::Count; vec3 at; int who = -1; } best;
    auto see = [&](Notice k, float w, vec3 at, int who = -1) {
        if (a.notedT[size_t(k)] > 0) return;
        w *= a.e.mind.why.range(0.85f, 1.15f);
        if (w > best.w) best = {w, k, at, who};
    };
    // ---- the hand: what it holds, where it goes, whom it wants
    if (hand_.there) {
        const float d = length(hand_.p - s), v = length(hand_.v);
        if (d < 0.5f && seen(a, hand_.p)) {
            if (hand_.tool != a.toolSeen) {
                const int t = hand_.tool;
                a.toolSeen = t;
                if (fears(a) < 0.25f) see(t == 2 ? Notice::Cloth : Notice::Watched, 0.4f, hand_.p);      // it knows whose hand that is
                else if (t == 1 || t == 3) see(Notice::Blade, 0.7f + 0.5f * m.show(FEAR), hand_.p);
                else if (t == 4) see(Notice::Gun, 1.1f, hand_.p);
                else if (t == 2) see(Notice::Cloth, 0.35f + 0.6f * std::max(a.e.dirt, a.e.sleeve.dirt) + 0.3f * T(CLEAN), hand_.p);
            }
            const vec3 to = s - hand_.p;
            const bool toMe = v > 0.12f && dot(normalize(hand_.v), normalize(to)) > 0.86f;
            if (toMe && menaced(a) && d < 0.28f) see(Notice::Coming, 0.9f, hand_.p);
            if (!menaced(a) && d < 0.24f && hand_.holding <= 0) see(m.trust > 0.30f ? Notice::Kindly : Notice::Watched, 0.42f + 0.3f * m.trust, hand_.p);
            if (menaced(a) && v > 0.12f && !toMe) for (auto& o : actors) if (o.get() != &a && !o->e.dead && !o->held && fond(a, o->e.id) > 0.25f && length(shoulder(*o) - hand_.p) < 0.14f) see(Notice::AtFriend, 0.85f + 0.3f * fond(a, o->e.id), shoulder(*o), o->e.id);
        }
    } else a.toolSeen = 0;
    // ---- what has just happened
    for (const Happening& h : events_) {
        if (h.t > 1.6f || h.who == a.e.id) continue;
        const float d = length(h.at - s);
        if (d > (h.kind == Happening::Bang ? 0.9f : 0.42f) || (d > 0.05f && h.kind != Happening::Bang && h.kind != Happening::Death && storeyOf(h.at) != storeyOf(f))) continue;
        if (h.kind == Happening::Bang) see(Notice::Bang, 1.2f, h.at);
        else if (h.kind == Happening::Death) see(Notice::Death, 1.1f + 0.4f * std::max(0.f, fond(a, h.who)), h.at, h.who);
        else if (h.kind == Happening::Fall) see(Notice::Fall, 0.8f, h.at, h.who);
        else if (h.kind == Happening::Vomit) see(Notice::Vomit, 0.75f, h.at, h.who);
        else if (h.kind == Happening::Cough && d < 0.2f) see(Notice::Bless, 0.38f + 0.3f * T(POLITE) + 0.2f * T(EMPATHY), h.at, h.who);
    }
    if (still || (free && a.will.busy && stanceOf(a.will.now.deed) != Stance::Hostile)) {
        // ---- the others
        for (auto& up : actors) {
            Actor& o = *up;
            if (&o == &a || o.hidden || o.held) continue;
            const float d = flat(foot(o) - f);
            if (d > 0.24f || std::fabs(foot(o).y - f.y) > 0.03f || !seen(a, shoulder(o))) continue;
            const float like = fond(a, o.e.id);
            const Mind& q = o.e.mind;
            if (o.e.dead) { if (d < 0.16f) see(Notice::Corpse, 0.5f + 0.4f * std::max(like, 0.f), shoulder(o), o.e.id); continue; }
            if (o.will.nap > 0 && d < 0.13f) see(Notice::Sleeper, 0.36f + 0.3f * T(POLITE), shoulder(o), o.e.id);
            if (q.phys[TEARS] > 0.4f || o.a.mien == Mien::Weeping) see(Notice::Crying, 0.4f + 0.5f * T(EMPATHY) + 0.3f * like, shoulder(o), o.e.id);
            if (o.order.left > 0 && o.order.act == Act::Eat && m.need[N_FOOD] > 0.4f && d < 0.15f) see(Notice::Eating, 0.2f + 0.8f * m.need[N_FOOD], shoulder(o), o.e.id);
            if (o.will.busy && (o.will.now.deed == D_FIGHT || o.will.now.deed == D_GRAPPLE) && o.will.now.who != a.e.id) see(Notice::Brawl, 0.6f + 0.3f * T(CRUEL) + 0.3f * T(DRAMA), shoulder(o), o.e.id);
            if (o.item >= 0 && thing(o.item) && thing(o.item)->away < 0.5f && d < 0.18f && like < 0.3f) see(Notice::Armed, 0.45f + 0.4f * T(COWARD), shoulder(o), o.e.id);
            if (like > 0.45f && d < 0.22f && lived_ - a.metAt(o.e.id) > 40) see(Notice::Reunion, 0.7f + 0.3f * like, eyesOf(o), o.e.id);
            if (like < -0.35f && d < 0.14f) see(Notice::Enemy, 0.5f - 0.4f * like, eyesOf(o), o.e.id);
            if (d < 0.2f) a.meet(o.e.id, lived_);
            if (o.dressT > 9.5f && d < 0.2f) see(Notice::NewSleeve, 0.45f + 0.3f * T(VAIN), shoulder(o), o.e.id);
        }
        // ---- the ground and the things on it
        const vec3 ahead = f + body::dirWorld(a.g, {0, 0, 1}) * 0.02f;
        for (const Patch& p : fluids.patches) if (vec2 uv; p.n.y > 0.7f && p.at(ahead, 0.012f, uv)) {
            const float wet = p.soiled(uv);
            if (wet > 0.22f) see(Notice::Puddle, 0.30f + 0.5f * wet + 0.3f * T(CLEAN), ahead);
            break;
        }
        for (const Thing& t : things) {
            if (t.body < 0 || t.holder >= 0 || t.held) continue;
            const phys::Body& b = phys.bodies[size_t(t.body)];
            const float d = length(b.p - s);
            if (d > 0.2f || !seen(a, b.p)) continue;
            const bool rolls = length(b.v) > 0.06f && dot(b.v, f - b.p) > 0;
            if ((t.kind == Thing::Ball || t.kind == Thing::Block) && rolls) see(Notice::Rolling, 0.75f, b.p);
            else if (t.kind == Thing::Gun || t.sharp()) see(Notice::Weapon, 0.34f + 0.3f * T(COWARD) + 0.3f * T(GREED), b.p, t.id);
            else if (t.kind == Thing::Ball || t.kind == Thing::Block) see(Notice::Toy, 0.22f + 0.35f * m.emo[BOREDOM] + 0.25f * T(HUMOUR), b.p, t.id);
        }
        // ---- where it stands
        Pitfall pit[12];
        for (int k = 0, n = pitfalls(f, pit); k < n; k++) if (flat(pit[k].at - f) < pit[k].r + 0.030f) see(Notice::Edge, 0.7f, pit[k].at);
        if (site == HOME && storeyOf(f) >= 0) {
            const TankPlan& tp = planAt(f);
            if (tp.d / 2 - f.z < 0.05f) see(Notice::Window, 0.22f + 0.3f * T(CURIOUS) + 0.3f * m.need[N_FREEDOM] + 0.2f * m.emo[BOREDOM], {f.x + a.e.mind.why.range(-0.1f, 0.1f), s.y + 0.03f, tp.d / 2 + 0.25f});
            const Feeder& dish = feederAt(f);
            if (dish.there && dish.white && *dish.white + (dish.black ? *dish.black : 0.f) < 0.05f && m.need[N_FOOD] > 0.55f) see(Notice::Hungry, 0.3f + 0.6f * m.need[N_FOOD], hand_.there ? hand_.p : eye);
        }
        if (m.phys[WARMTH] > 0.80f) see(Notice::Heat, 0.6f, s);
        else if (m.phys[WARMTH] < 0.22f) see(Notice::Cold, 0.55f, s);
        if (dark > 0.55f) see(Notice::Dark, 0.25f + 0.45f * T(COWARD), s + a.g.r2 * 0.1f);
        int packed = 0;
        for (auto& o : actors) packed += o.get() != &a && !o->e.dead && !o->hidden && flat(foot(*o) - f) < 0.045f && std::fabs(foot(*o).y - f.y) < 0.02f;
        if (packed >= 2) see(Notice::Crowd, 0.35f + 0.2f * float(packed) * (1 - T(SOCIAL)) + 0.3f * T(CLAUSTRO), s);
    }
    if (best.k == Notice::Count) return;
    // ------------------------------------------------------------------------------------------- and now
    const size_t k = size_t(best.k);
    a.notedT[k] = best.k <= Notice::Coming || best.k == Notice::Bang || best.k == Notice::Death ? a.e.mind.why.range(3, 7) : a.e.mind.why.range(16, 45);
    notices[k]++;
    Actor* o = best.who >= 0 ? find(best.who) : nullptr;
    const float like = o ? fond(a, o->e.id) : 0;
    using enum Mien;
    auto wear = [&](std::initializer_list<Mien> l, float secs) { a.wear = *(l.begin() + a.e.mind.why.turn(int(l.size()))), a.wearT = secs; };
    auto pose = [&](std::initializer_list<Act> l, vec3 at, float urge, float secs, vec3 lean = {}) { if (hands && (a.order.left <= 0.25f || best.w > 0.8f)) act(a, fitting(a, l), at, urge * (0.8f + 0.35f * T(VIGOUR)), secs * a.e.mind.why.pause(0.85f, 1.2f)), a.order.lean = lean; };
    auto off = [&](vec3 from, float far = 0.08f) { if (still && !a.will.busy) { const vec3 to = onFloor(f + normalize(vec3{f.x - from.x, 0, f.z - from.z} + vec3{1e-4f, 0, 0}) * far, f); queue(a, D_WANDER, -1, -1, true, to, 0.02f); } };
    // most of it shows without a word; and it does not break into what others are saying to each other
    auto words = [&](Topic t, float force, int to = -1) { if (a.speaking <= 0.05f && (best.w > 0.9f || (convos_.empty() && a.e.mind.why.due(0.45f)))) talk(a, t, force, fx, to); };
    a.regard = best.at, a.regardT = 1.6f;
    switch (best.k) {
        case Notice::Blade: wear({Dread, Wary, Horror}, 2), pose({Act::HideBody, Act::PalmsOut, Act::HugLow, Act::Shield, Act::PointTremble}, best.at, 1.2f, 2, {-0.16f, 0, 0}), words(Topic::Scissors, 0.5f); break;
        case Notice::Gun: wear({Horror, Frozen, Panic}, 2.4f), pose({Act::PalmsOut, Act::ArmsToHeaven, Act::NapeCover, Act::Shield}, best.at, 1.4f, 2.4f, {-0.12f, 0, 0}), words(Topic::GunOut, 0.7f); if (T(COWARD) > 0.5f) off(best.at, 0.16f); break;
        case Notice::Coming: wear({Panic, HeldBreath, Dread}, 1.4f), pose({Act::PushAway, Act::ArmOverBrow, Act::NapeCover, Act::Brace}, best.at, 1.5f, 1.1f, {-0.22f, 0, 0}), a.braced = std::max(a.braced, 0.4f + 0.4f * T(FOCUS)); break;
        case Notice::Cloth: if (m.dread() < 0.30f) wear({Smile, Hopeful, Relieved}, 2.4f), pose({Act::ArmsWide, Act::Wave, Act::RubSpot, Act::ThumbUp}, best.at, 1, 2), words(Topic::Cleaning, 0.35f); else wear({Wary, Uneasy}, 2), pose({Act::HoldSleeve, Act::HugSelf, Act::Crossed}, best.at, 1, 2); break;
        case Notice::Kindly: wear({Smile, Beam, Tender}, 2.4f), pose({Act::Wave, Act::WaveBoth, Act::Reach, Act::Beckon, Act::HeartArms}, best.at, 1.1f, 2, {0.10f, 0, 0}), words(Topic::KnowKind, 0.35f); break;
        case Notice::Watched: wear({Curious, Calm, Wary}, 2), pose({Act::Peer, Act::HandsBehind, Act::ChinRub, Act::Crossed}, best.at, 0.8f, 2); break;
        case Notice::AtFriend: wear({Horror, Panic, Roar}, 2), pose({Act::Point, Act::WaveBoth, Act::ArmsWide}, best.at, 1.5f, 1.6f, {0.12f, 0, 0}), words(Topic::WarnHand, 0.8f, best.who); if (o) feel(*o, S_HAND_NEAR, 0.5f, -1, hand_.p), o->regard = hand_.p, o->regardT = 1.5f, warned_++; break;
        case Notice::Bang: wear({Shocked, Horror, Panic}, 1.5f), pose({Act::NapeCover, Act::CoverEars, Act::Shield}, best.at, 1.5f, 1.4f, {0.28f, 0, 0}); break;
        case Notice::Death:
            wear(like > 0.3f ? std::initializer_list<Mien>{Grief, Horror, Shocked} : T(CRUEL) > 0.7f ? std::initializer_list<Mien>{Gloat, Smug} : std::initializer_list<Mien>{Shocked, Hollow, Sad}, 3);
            if (T(CRUEL) > 0.7f && like < 0) pose({Act::SlowClap, Act::ThumbDown, Act::Crossed}, best.at, 1, 2.4f); else pose({Act::CoverMouth, Act::HandOnChest, Act::ClawHead, Act::Clasp}, best.at, 1.2f, 3);
            break;
        case Notice::Fall:
            if (like > 0.25f || T(EMPATHY) > 0.62f) wear({Shocked, Uneasy}, 2), pose({Act::Reach, Act::CatchLow, Act::CoverMouth}, best.at, 1.3f, 1.4f), still && !a.will.busy ? queue(a, D_COMFORT, best.who, -1, true, best.at, 0.040f) : void();
            else if (T(CRUEL) + T(HUMOUR) > 1.0f) wear({Laugh, Sneer}, 2.4f), pose({Act::PointLaugh, Act::HoldSides, Act::SlowClap}, best.at, 1.2f, 2.4f), cry(a, Voice::Laugh, 0.4f, fx);
            else wear({Wince, Shocked}, 1.6f), pose({Act::Peer, Act::ArmOverBrow, Act::CoverMouth}, best.at, 1, 1.6f);
            break;
        case Notice::Vomit: wear({Disgusted, Queasy}, 2.4f), pose({Act::HoldNose, Act::Fan, Act::CoverMouth}, best.at, 1.2f, 2.2f, {-0.18f, 0, 0}), feel(a, S_DIRT, 0.5f, best.who, best.at), off(best.at); break;
        case Notice::Bless: wear({Tender, Smile, Wary}, 1.8f), pose({Act::Pat, Act::Offer, Act::PalmsOut}, best.at, 0.9f, 1.6f), closer(a, *o, 0.004f); break;
        case Notice::Corpse: if (like > 0.2f || T(EMPATHY) > 0.5f) wear({Grief, Sad, Hollow}, 3.5f), pose({Act::Clasp, Act::Bow, Act::HandOnChest}, best.at, 0.9f, 3.2f, {0.20f, 0, 0}); else wear({Uneasy, Disgusted}, 2), pose({Act::HoldNose, Act::HugSelf, Act::Peer}, best.at, 0.9f, 2), off(best.at, 0.06f); break;
        case Notice::Sleeper: wear({Tender, Smile, Scheming}, 2.2f), pose({Act::Hush, Act::Hush, Act::Peer}, best.at, 0.7f, 2.2f), a.mute = std::max(a.mute, 6 * T(POLITE)); break;
        case Notice::Crying:
            if (T(CRUEL) > 0.65f && like < 0.1f) wear({Sneer, Scornful}, 2), pose({Act::PointLaugh, Act::ShooAway, Act::ThumbDown}, best.at, 1, 2);
            else if (like > 0.15f || T(EMPATHY) > 0.55f) wear({Tender, Sad}, 2.6f), pose({Act::Pat, Act::Offer, Act::HoldHand, Act::StrokeHead}, best.at, 1, 2.6f, {0.14f, 0, 0}), still && !a.will.busy && a.e.mind.why.due(0.5f) ? queue(a, D_COMFORT, best.who, -1, true, best.at, 0.040f) : void();
            else wear({Uneasy, Bashful}, 2), pose({Act::HandsBehind, Act::RubArm, Act::TugCollar}, s, 0.7f, 2), a.regard = s + (s - best.at), a.regardT = 2;             // does not know where to look
            break;
        case Notice::Eating:
            wear({Greedy, Hopeful, Jealous}, 2.6f), pose({Act::GripBelly, Act::BellyDrum, Act::Beg, Act::RubHands}, best.at, 1, 2.4f, {0.16f, 0, 0}), words(Topic::Demand, 0.3f);
            if (o->e.mind.trait[EMPATHY] + fond(*o, a.e.id) > 0.75f && pay(*o, a, 0.10f) > 0) shared_++, act(*o, Act::Offer, eyesOf(a), 1, 1.6f), feel(a, S_HELPED, 0.4f, best.who, best.at), closer(a, *o, 0.02f);                    // and gets something
            break;
        case Notice::Brawl:
            if (T(CRUEL) + T(TEMPER) > 1.1f) wear({Teeth, Gloat, Roar}, 2.6f), pose({Act::ShadowBox, Act::FistPump, Act::Cheer}, best.at, 1.3f, 2.4f), words(Topic::WatchFight, 0.6f);
            else if (T(EMPATHY) + T(DUTIFUL) > 1.15f) wear({Horror, Indignant}, 2), pose({Act::PalmsOut, Act::ArmsWide, Act::WaveBoth}, best.at, 1.3f, 2), words(Topic::Mediate, 0.55f, best.who);
            else wear({Shocked, Dread, Uneasy}, 2.2f), pose({Act::PeekFingers, Act::CoverMouth, Act::HugSelf}, best.at, 1, 2.2f), off(best.at, 0.10f);
            break;
        case Notice::Armed: wear({Wary, Uneasy, Nervous}, 2.2f), pose({Act::PalmsOut, Act::HandsBehind, Act::HideBody}, best.at, 1, 1.8f, {-0.10f, 0, 0}), a.e.mind.relation(best.who).fear = sat(a.e.mind.relation(best.who).fear + 0.03f), off(best.at, 0.07f); break;
        case Notice::Reunion: wear({Beam, Laugh, Relieved}, 2.6f), pose({Act::WaveBoth, Act::HeartArms, Act::ArmsWide, Act::Wave}, best.at, 1.3f, 2, {0.08f, 0, 0}), o->regard = eyesOf(a), o->regardT = 1.5f, m.add(JOY, 0.12f), words(Topic::Greet, 0.45f, best.who); break;
        case Notice::Enemy:
            if (T(COWARD) > 0.55f) wear({Uneasy, Wary}, 2), pose({Act::HugSelf, Act::HandsBehind, Act::ArmOverBrow}, best.at, 0.9f, 2), off(best.at, 0.10f);
            else wear({Glare, Scornful, Grudge}, 2.4f), pose({Act::Crossed, Act::CrackFists, Act::ThumbDown, Act::Akanbe}, best.at, 1.1f, 2.2f, {-0.08f, 0, 0});
            break;
        case Notice::NewSleeve: if (like > 0 || T(POLITE) > 0.5f) wear({Smile, Curious}, 2), pose({Act::ThumbUp, Act::Clap, Act::Peer}, best.at, 1, 1.8f), feel(*o, S_TALKED, 0.3f, a.e.id, s), o->e.mind.add(SWAGGER, 0.08f); else wear({Jealous, Scornful}, 2), pose({Act::ThumbDown, Act::Crossed}, best.at, 1, 1.8f), m.add(ENVY, 0.1f); break;
        case Notice::Puddle: wear({Disgusted, Wince, Uneasy}, 1.8f), pose({Act::HoldNose, Act::Dust, Act::Balance}, best.at, 1, 1.6f, {-0.12f, 0, 0}), a.gait.press = 0.04f, words(Topic::Filth, 0.3f), off(best.at, 0.06f); break;
        case Notice::Rolling: wear({Curious, Smile, Shocked}, 1.4f), pose({Act::CatchLow, Act::CatchLow, Act::PalmsOut}, best.at, 1.3f, 1.2f, {0.16f, 0, 0}); break;
        case Notice::Weapon: if (T(GREED) + T(DOMINANT) > 1.1f) wear({Scheming, Greedy}, 2.2f), pose({Act::RubHands, Act::Hush, Act::Peer}, best.at, 1, 2); else wear({Wary, Dread}, 2.2f), pose({Act::Point, Act::PalmsOut, Act::Peer}, best.at, 1, 2, {-0.1f, 0, 0}); break;
        case Notice::Toy: wear({Smile, Curious, Beam}, 2), pose({Act::Juggle, Act::Point, Act::Balance, Act::Swim}, best.at, 1, 2.2f); break;
        case Notice::Edge: wear({HeldBreath, Dread, Teeth}, 1.8f), pose({Act::Balance, Act::Balance, Act::Peer}, best.at, 1.2f, 1.8f, {-0.10f, 0, 0}); break;
        case Notice::Window: wear({Curious, Hopeful, Forlorn}, 3), pose({Act::Telescope, Act::TipToe, Act::ArmOverBrow, Act::Peer}, best.at, 0.9f, 3, {0.06f, 0, 0}); break;
        case Notice::Hungry: wear({Begging, Forlorn, Annoyed}, 2.6f), pose({Act::BellyDrum, Act::GripBelly, Act::WaveBoth, Act::Beg}, best.at, 1.1f, 2.4f), words(Topic::Feeder, 0.4f); break;
        case Notice::Heat: wear({Groan, Winded}, 2.4f), pose({Act::Fan, Act::WipeBrow, Act::TugCollar}, best.at, 1, 2.6f); break;
        case Notice::Cold: wear({Shivering, Uneasy}, 2.6f), pose({Act::HugSelf, Act::RubArm, Act::RubHands}, best.at, 1.2f, 2.8f); break;
        case Notice::Dark: wear({Wary, Uneasy, Nervous}, 2.4f), pose({Act::CatchLow, Act::Reach, Act::Listen}, best.at, 0.7f, 2.2f), words(Topic::Dark, 0.3f); break;
        case Notice::Crowd: wear({Annoyed, Uneasy, Wince}, 2), pose({Act::ElbowOut, Act::PushAway, Act::PalmsOut}, best.at, 1, 1.6f); break;
        case Notice::Count: break;
    }
}

// Two houses of glass, and friends in both of them. Now and then one goes to the wall that is nearest to the other, lays its hands
// on it and looks across; and when the other sees that, it comes to its own wall.
void Stage::yearning(float dt, Fx& fx) {
    if (site != HOME || second.w <= 0) return;
    auto gate = [&](int h, float y, float z) {
        const TankPlan& p = plan(h);
        const float to = plan(1 - h).x0 > p.x0 ? 1.f : -1.f;
        return vec3{p.x0 + to * (p.w / 2 - 0.021f), y, clampf(z, -p.d / 2 + 0.045f, p.d / 2 - 0.028f)};
    };
    for (auto& up : actors) {
        Actor& a = *up;
        const vec3 f = foot(a);
        const int h = houseOf(f);
        a.yearnT -= dt;
        if (h < 0 || !spare(a) || cages[0].cloth || cages[1].cloth || inPod(f)) { a.paneT = 0; continue; }
        Mind& m = a.e.mind;
        Actor* o = nullptr;
        float best = 0.40f;
        for (auto& k : actors) {
            if (k->e.dead || k->hidden || houseOf(foot(*k)) != 1 - h) continue;
            const Relation* r = m.knows(k->e.id);
            if (const float x = r ? std::max(r->like, r->bond) + 0.15f * float(k->paneT > 0) : 0; x > best) best = x, o = k.get();
        }
        if (!o) { a.paneT = 0; continue; }
        const vec3 there = gate(h, f.y, foot(*o).z);
        const bool at = std::fabs(f.x - there.x) < 0.016f && !a.air;
        if (at && a.paneT > 0) {
            // at the glass
            // what it had meant to do next waits until they have seen enough of each other; only what is urgent takes it away
            if (a.will.busy) {
                if (a.perilT > 0 || will::stanceOf(a.will.now.deed) == will::Stance::Scared || will::stanceOf(a.will.now.deed) == will::Stance::Hostile) { a.paneT = 0; continue; }
                a.will.interrupt();
            }
            a.will.waits = std::max(a.will.waits, 0.3f);
            a.paneT -= dt, a.think = std::max(a.think, 0.3f);
            const bool both = o->paneT > 0 && std::fabs(foot(*o).x - gate(1 - h, 0, 0).x) < 0.016f;
            const vec3 pane = vec3{0.5f * (f.x + foot(*o).x), shoulder(a).y + 0.004f, f.z};
            a.regard = eyesOf(*o), a.regardT = 0.5f;
            if (a.order.left <= 0) {
                static const Act ALONE[] = {Act::PalmsOut, Act::Reach, Act::PalmsOut, Act::HandOnChest, Act::Wave}, BOTH[] = {Act::PalmsOut, Act::HeartArms, Act::WaveBoth, Act::PalmsOut, Act::HandOnChest, Act::Reach};
                act(a, both ? BOTH[a.e.mind.why.turn(6)] : ALONE[a.e.mind.why.turn(5)], pane, 1.15f, a.e.mind.why.pause(1.6f, 3.4f));
                a.wear = both ? a.e.mind.why.due(0.6f) ? Mien::Beam : Mien::Weeping : a.e.mind.why.due(0.5f) ? Mien::Forlorn : Mien::Despair, a.wearT = 2.2f;
                if (a.e.mind.why.due(0.4f)) fx.play(Snd::StepGlass, pane, 0.12f, rng.range(0.8f, 1.1f));
            }
            if (both) {
                m.add(JOY, 0.05f * dt), m.add(SADNESS, 0.03f * dt), m.need[N_COMPANY] *= std::exp(-0.05f * dt);
                Relation& r = m.relation(o->e.id);
                r.bond = sat(r.bond + 0.0006f * dt);
                if (!a.paired) a.paired = o->paired = true, mutual_++, a.order.left = 0, a.paneT = o->paneT = std::max({a.paneT, o->paneT, 6.f});      // there it is!
            } else {
                a.paired = false;
                m.add(SADNESS, 0.05f * dt);
                if (a.e.mind.why.builds(dt / 9) && a.speaking <= 0) cry(a, m.trait[TEARFUL] > 0.55f ? Voice::Sob : Voice::Sigh, 0.3f, fx);
            }
            // seen from over there?
            if (o->paneT <= 0 && o->yearnT > 1.5f && a.e.mind.why.builds(dt * 0.5f) && spare(*o)) if (const Relation* r = o->e.mind.knows(a.e.id); r && std::max(r->like, r->bond) > 0.2f) o->yearnT = a.e.mind.why.pause(0.2f, 1.2f), a.paneT = std::max(a.paneT, 9.f);      // it has been seen, and waits for the other
            if (a.paneT <= 0) {
                a.paneT = 0, a.paired = false, a.yearnT = a.e.mind.why.pause(50, 130), a.order.left = 0;
                act(a, a.e.mind.why.due(0.5f) ? Act::Wave : Act::HugSelf, eyesOf(*o), 1.1f, 1.8f);
            }
            continue;
        }
        // the friend stands there and waves: what it is at can wait, unless it is something it has set out to do
        if (a.yearnT <= 0 && o->paneT > 0 && a.will.busy && !a.will.now.meant && a.perilT <= 0 && will::stanceOf(a.will.now.deed) != will::Stance::Scared) a.will.interrupt();
        if (a.yearnT > 0 || a.will.busy || a.lying) continue;
        if (at) { a.paneT = a.e.mind.why.pause(7, 16) * (0.7f + best), gazes_++; continue; }
        queue(a, will::D_WANDER, -1, -1, true, there, 0.012f), a.yearnT = 0.5f;
        if (m.trait[LAZY] > 0.8f && a.e.mind.why.due(0.02f)) a.yearnT = a.e.mind.why.pause(20, 60);
    }
}
