// Seeing, hearing and reading each other (regard.h), and what follows from it between those who hardly know each other: one asks what is
// wrong, one watches from where it stands, one keeps out of the way, one calls for somebody who can help.
#include "game/stage.h"

using namespace mind;
using namespace will;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

float Glimpse::plight() const {
    return sat(std::max({wound, 0.95f * hurt, 0.75f * sad, 0.85f * float(tied), 0.40f * float(bare), 0.72f * afraid, still && !dead ? 0.35f + 0.5f * weak : 0.f, doing == Lies ? 0.35f + 0.4f * weak : 0.f, 0.45f * hungry}));
}

// ------------------------------------------------------------------------------------------------- what a face says
namespace {
struct Face { float hurt = 0, sad = 0, afraid = 0, angry = 0, scorn = 0, glad = 0; };
Face reads(Mien m) {
    using enum Mien;
    switch (m) {
        case Smile: case Hopeful: case Relieved: case Tender: case Wink: case Innocent: return {0, 0, 0, 0, 0, 0.6f};
        case Beam: case Laugh: case High: return {0, 0, 0, 0, 0, 1};
        case Proud: return {0, 0, 0, 0, 0.1f, 0.5f};
        case Smug: case TongueOut: return {0, 0, 0, 0, 0.6f, 0.4f};
        case Sneer: case Gloat: case Scornful: return {0, 0, 0, 0.2f, 1, 0.1f};
        case Greedy: case Scheming: return {0, 0, 0, 0, 0.5f, 0};
        case Annoyed: case Indignant: return {0, 0, 0, 0.5f, 0.1f, 0};
        case Jealous: return {0, 0, 0, 0.45f, 0.2f, 0};
        case Glare: case Grudge: return {0, 0, 0, 0.8f, 0.2f, 0};
        case Furious: case Roar: return {0, 0, 0, 1, 0, 0};
        case Uneasy: case Wary: return {0, 0, 0.35f, 0, 0, 0};
        case Nervous: return {0, 0, 0.5f, 0, 0, 0};
        case Dread: case Begging: return {0, 0.25f, 0.75f, 0, 0, 0};
        case Terror: case Panic: case Frozen: case Cower: case Horror: return {0, 0.1f, 1, 0, 0, 0};
        case Bashful: return {0, 0, 0.1f, 0, 0, 0.2f};
        case Mortified: return {0, 0.45f, 0.2f, 0, 0, 0};
        case Disgusted: return {0, 0, 0, 0.3f, 0.3f, 0};
        case Queasy: return {0.35f, 0, 0, 0, 0, 0};
        case Sad: case Resigned: case Forlorn: return {0, 0.6f, 0, 0, 0, 0};
        case Weeping: case Bawling: case Grief: return {0, 1, 0, 0, 0, 0};
        case Despair: case Hollow: case Lifeless: return {0.1f, 0.8f, 0, 0, 0, 0};
        case Wince: case OneEye: case Flinch: case Winded: case HeldBreath: return {0.5f, 0, 0, 0, 0, 0};
        case Ouch: case Grimace: case Teeth: case Groan: case Shivering: case Dazed: return {0.7f, 0, 0, 0, 0, 0};
        case Scream: case Howl: case AgonyShut: case AgonyWide: case Contorted: case RolledEyes: case Swooning: case Choking: case SpitBlood: case Delirious: return {1, 0, 0.2f, 0, 0, 0};
        case Shocked: return {0.2f, 0, 0.5f, 0, 0, 0};
        default: return {};
    }
}
// What somebody is seen to be at. What it only means to do cannot be seen: on its way to somebody it is just walking.
Glimpse::Doing seenDoing(const Actor& o, float toVictim) {
    if (o.will.nap > 0) return Glimpse::Sleeps;
    if (o.talking >= 0) return Glimpse::Talks;
    if (!o.will.busy) return o.lying ? Glimpse::Lies : Glimpse::Stands;
    const bool there = o.will.step > 0 || toVictim < 0.055f;
    switch (o.will.now.deed) {
        case D_FIGHT: case D_BULLY: case D_STAB: case D_SKIN: case D_GOUGE: case D_HUMILIATE: case D_STRIPROB: case D_SHOOT: case D_ROB: case D_GRAPPLE: case D_SHOVE: case D_HOLDARM: case D_HAULOFF: case D_STRIKE: case D_WALL:
            return there ? Glimpse::Attacks : Glimpse::Stands;
        case D_QUARREL: case D_INSULT: case D_MOCK: case D_THREAT: case D_GLARE: case D_TOLL: return there ? Glimpse::Quarrels : Glimpse::Stands;
        case D_FLEE: case D_HIDE: case D_BOLT: case D_RETREAT: return Glimpse::Flees;
        case D_HELP: case D_NURSE: case D_DRESS: case D_LICKWOUND: case D_PUTTY: case D_COMFORT: case D_CONSOLE: case D_ATTEND: case D_DRAG: case D_FREE: case D_SHIELD: case D_HUG: case D_SHARE:
            return there && o.will.now.who >= 0 ? Glimpse::Cares : o.lying ? Glimpse::Lies : Glimpse::Stands;
        case D_EAT: case D_FEAST: case D_SERVER: case D_LICK: case D_EATFLY: return there ? Glimpse::Eats : Glimpse::Stands;
        case D_BEG: case D_BORROW: return Glimpse::Begs;
        case D_PLAY: case D_HUM: case D_STRUT: return Glimpse::Plays;
        case D_SOB: case D_MOURN: case D_KEEP: case D_HAUL: return Glimpse::Mourns;
        case D_SCRUB: case D_BALE: case D_CRAFT: case D_INVENT: case D_NEST: case D_DIG: case D_MAKE: case D_WEB: case D_STASH: return Glimpse::Works;
        default: return o.lying ? Glimpse::Lies : Glimpse::Stands;
    }
}
}  // namespace

const Glimpse* Actor::regards(int id) const {
    for (const Glimpse& r : regard_) if (r.who == id && id >= 0) return &r;
    return nullptr;
}
Glimpse& Actor::regardOf(int id) {
    Glimpse* old = &regard_[0];
    for (Glimpse& r : regard_) { if (r.who == id) return r; if (r.who < 0 || r.at < old->at) { if (old->who >= 0) old = &r; } }
    *old = {};
    old->who = id;
    return *old;
}

// ------------------------------------------------------------------------------------------------- eyes
// Nothing that cannot be seen through stands between the two.
bool Stage::clearView(vec3 from, vec3 to) const {
    const vec3 d = to - from;
    const float l = length(d);
    if (l < 0.02f) return true;
    return phys.cast(from, d * (1 / l), l - 0.006f, [&](int i) { const phys::Static& s = phys.statics[size_t(i)]; return s.id != ST_GLASS && s.rides < 0; }) < 0;
}

// Who is before it, and what does it look like? A few times a second; what is not seen any more fades, and with it how sure one is.
void Stage::looks(Actor& a, float dt) {
    if ((a.lookT -= dt) > 0) return;
    const float gap = 0.16f + 0.01f * float(a.e.id % 5);
    a.lookT = gap;
    Mind& m = a.e.mind;
    const vec3 head = restToWorld(a, {0, 56, 8}), s = shoulder(a);
    const float eyes = a.will.nap > 0 || m.out() || a.e.dead ? 0.f : 0.5f * float(a.e.sees());
    const float heart = m.trait[EMPATHY], wit = 0.35f + 0.40f * heart + 0.30f * m.trait[CLEVER];
    for (auto& up : actors) {
        const Actor& o = *up;
        if (&o == &a || o.hidden != a.hidden) continue;
        const vec3 c = boxOf(o).c, face = restToWorld(o, {0, 55, 8});
        const float d = length(c - s);
        if (d > 0.42f) continue;
        const bool touch = d < 0.035f;
        if (!touch && !(eyes > 0.05f && (seen(a, face) || seen(a, c)))) continue;
        const bool gaze = a.regardT > 0 && length(a.regard - face) < 0.05f;
        const float well = touch && eyes < 0.05f ? 0.35f : sat(1.12f - 0.55f * d / 0.34f) * sat(1.6f * eyes) * (gaze ? 1.f : 0.72f);
        Glimpse& r = a.regardOf(o.e.id);
        const float k = 1 - std::exp(-gap * (gaze ? 5.5f : 2.6f));                          // a glance is not enough to take it all in
        const bool first = lived_ - r.at > 40;
        r.at = lived_, r.where = c, r.sure += (well - r.sure) * k;
        // ---- the body is there for everybody to see
        const Mind& om = o.e.mind;
        r.dead = o.e.dead && (r.sure > 0.35f || touch), r.bare = o.e.naked(), r.tied = o.tied();
        const Thing* t = o.item >= 0 ? const_cast<Stage*>(this)->thing(o.item) : nullptr;
        r.armed = t && (t->sharp() || t->kind == Thing::Gun);
        const float toHim = o.will.busy && o.will.now.who >= 0 ? [&] { const Actor* v = find(o.will.now.who); return v ? length(foot(*v) - foot(o)) : 1.f; }() : 1.f;
        r.still = o.lying && (om.out() || o.dying > 0 || o.e.dead) && o.will.nap <= 0;
        r.doing = o.e.dead ? Glimpse::Lies : seenDoing(o, toHim), r.on = r.doing == Glimpse::Attacks || r.doing == Glimpse::Quarrels || r.doing == Glimpse::Cares || r.doing == Glimpse::Talks ? (o.talking >= 0 ? o.talking : o.will.now.who) : -1;
        const float wound = sat(2.2f * o.e.bleeding() + 0.75f * o.e.exposed() + (o.dying > 0 ? 1.f : 0.f));
        const float weak = sat(0.8f * (1 - o.e.blood) + 0.35f * float(o.lying) + 0.5f * float(o.e.hands() == 0) + (r.still ? 0.6f : 0.f) + 0.5f * o.e.ill);
        r.wound += (wound - r.wound) * k, r.weak += (weak - r.weak) * k;
        // ---- its face: whoever has no eye for that sees only the strong ones, and whoever expects ill of the others finds it
        Face q = dot(normalize(head - face + vec3{1e-5f, 0, 0}), body::dirWorld(o.g, {0, 0, 1})) > -0.25f && !o.e.dead ? reads(o.a.mien) : Face{};
        if (om.phys[TEARS] > 0.25f) q.sad = std::max(q.sad, sat(1.2f * om.phys[TEARS]));
        q.afraid = std::max(q.afraid, 0.7f * smooth(0.45f, 0.9f, om.phys[TREMOR]));
        const Relation* rel = m.knows(o.e.id);
        const float like = rel ? rel->like : 0, known = rel ? rel->known : 0;
        const float fine = sat(wit + 0.35f * known) * r.sure;                                // how small a thing it still notices
        auto notice = [&](float x) { return x * smooth(0.75f - 0.75f * fine, 1.0f - 0.75f * fine, x + 0.12f); };
        const float touchy = 0.30f * m.trait[TOUCHY] + 0.25f * std::max(-like, 0.f) + 0.20f * m.trait[COWARD] - 0.35f * m.trait[TRUSTING] - 0.3f * std::max(like, 0.f);
        const bool blank = q.angry + q.scorn + q.glad + q.sad + q.afraid + q.hurt < 0.2f;
        const float amiss = blank ? sat(touchy) * m.why.lean(uint32_t(o.e.id) * 977u + 41u) : 0;       // "what is he looking at?"
        auto to = [&](float& x, float y) { x += (y - x) * k; };
        to(r.hurt, notice(q.hurt)), to(r.sad, notice(q.sad)), to(r.afraid, notice(q.afraid)), to(r.angry, std::max(notice(q.angry), 0.5f * amiss)), to(r.scorn, std::max(notice(q.scorn), 0.6f * amiss)), to(r.glad, notice(q.glad));
        r.hungry *= 1 - 0.01f * gap;
        if (r.doing == Glimpse::Begs) r.hungry = std::max(r.hungry, 0.35f);
        // ---- what it might do to me
        const float force = std::min(might(o) / std::max(might(a), 0.12f), 2.5f);
        const bool atMe = r.on == a.e.id;
        const float ill = 0.45f * r.angry + 0.15f * r.scorn + (r.doing == Glimpse::Attacks ? (atMe ? 0.7f : 0.35f) : r.doing == Glimpse::Quarrels ? (atMe ? 0.35f : 0.12f) : 0.f) + (r.armed ? 0.22f + 0.30f * std::max(0.f, 1 - known / 0.35f) : 0.f) + (rel ? 0.45f * rel->fear : 0.f) - 0.35f * r.glad - 0.35f * std::max(like, 0.f);
        to(r.threat, o.e.dead || r.still ? 0.f : sat(ill * (0.45f + 0.4f * force) * (0.65f + 0.7f * m.trait[COWARD] - 0.3f * m.trait[BRAVADO])));
        if (first && r.sure < 0.2f) r.judged = r.judged && lived_ - r.eyed < 400;
        if (!r.judged && r.sure > 0.42f && !r.dead) r.judged = true, impressed(a, o, r);
    }
    for (Glimpse& r : a.regard_) if (r.who >= 0 && r.at < lived_ - 0.01) {
        const float out = std::exp(-gap / 30);
        r.sure *= std::exp(-gap / 75), r.threat *= out, r.hurt *= out, r.sad *= out, r.afraid *= out, r.angry *= out, r.scorn *= out, r.glad *= out, r.wound *= std::exp(-gap / 200), r.weak *= std::exp(-gap / 200);
        if (r.sure < 0.03f && lived_ - r.at > 240) r = {};
    }
}

// The first look at somebody one has never met: like it or not, there is an opinion at once. It comes from what the one is like and from how the
// other appears; both can be wrong, and it is soon overruled by what they do to each other.
void Stage::impressed(Actor& a, const Actor& o, const Glimpse& r) {
    Mind& m = a.e.mind;
    if (const Relation* k = m.knows(o.e.id); k && k->known > 0.03f) return;
    auto T = [&](Trait t) { return m.trait[t]; };
    Relation& rel = m.relation(o.e.id);
    const float taste = m.why.lean(uint32_t(o.e.seed >> 7) * 131u + 7u) - 0.5f;
    const float x = 0.06f + 0.16f * (T(TRUSTING) - 0.4f) + 0.12f * (T(SOCIAL) - 0.4f) + 0.16f * T(EMPATHY) * r.plight() - 0.12f * (T(TOUCHY) - 0.4f) + 0.12f * r.glad - 0.22f * r.angry - 0.24f * r.scorn - 0.12f * r.threat - 0.10f * float(r.bare) * (1 - T(EMPATHY)) - 0.14f * r.wound * T(CLEAN) * (1 - T(EMPATHY)) + 0.16f * taste;
    rel.like = clampf(rel.like + clampf(x, -0.22f, 0.26f), -0.3f, 0.35f), rel.fear = sat(std::max(rel.fear, 0.5f * r.threat)), rel.known = std::max(rel.known, 0.03f);
    impressions_++;
    if (a.regardT < 0.3f && !a.held && a.talking < 0) a.regard = restToWorld(o, {0, 55, 8}), a.regardT = m.why.pause(0.9f, 1.8f);           // who is that?
}

// ------------------------------------------------------------------------------------------------- ears
// A cry goes round corners. Whoever hears it knows that somebody there is hurt, weeps, rages or laughs, and more or less where.
void Stage::overhears(const Actor& by, Voice v, float force) {
    using enum Voice;
    Face q;
    switch (v) {
        case Sob: q.sad = 1; break;
        case Whimper: q.sad = 0.6f, q.afraid = 0.4f; break;
        case Moan: q.hurt = 0.8f; break;
        case Scream: q.hurt = 0.8f, q.afraid = 0.7f; break;
        case Plead: case Beg: q.afraid = 0.7f, q.sad = 0.4f; break;
        case Angry: q.angry = 0.9f; break;
        case Taunt: q.scorn = 0.9f; break;
        case Laugh: case Happy: case Hum: q.glad = 0.8f; break;
        default: return;
    }
    const vec3 from = restToWorld(by, {0, 55, 8});
    for (auto& up : actors) {
        Actor& a = *up;
        if (&a == &by || a.e.dead || a.hidden != by.hidden || a.e.mind.out() || (a.will.nap > 0 && force < 0.5f)) continue;
        const float d = length(shoulder(a) - from), ears = a.e.organs.hears() * sat(1.15f - d / (0.35f + 0.45f * force));
        if (ears < 0.12f) continue;
        Glimpse& r = a.regardOf(by.e.id);
        const bool eyes = r.fresh(lived_) && r.sure > 0.4f;
        auto up_ = [&](float& x, float y) { x = std::max(x, y * std::min(1.f, 0.4f + ears)); };
        up_(r.hurt, q.hurt), up_(r.sad, q.sad), up_(r.afraid, q.afraid), up_(r.angry, q.angry), up_(r.scorn, q.scorn), up_(r.glad, q.glad);
        if (!eyes) r.sure = std::max(r.sure, 0.45f * ears), r.where = from + a.e.mind.why.dir() * (0.03f * (1 - ears)), r.at = lived_;
        // it turns its head to that, unless it has something better to look at
        if (!eyes && a.regardT <= 0 && a.e.sees() > 0.1f && std::max(q.hurt, q.sad) > 0.5f) a.regard = r.where, a.regardT = 1.2f;
    }
}

// What it says about itself (true or not), and what its stomach says without being asked.
void Stage::betrays(const Actor& by, int state, float far) {
    namespace K = says::State;
    for (auto& up : actors) {
        Actor& a = *up;
        if (&a == &by || a.e.dead || a.hidden != by.hidden || a.will.nap > 0 || a.e.mind.out()) continue;
        const float ears = a.e.organs.hears() * sat(1.3f - length(shoulder(a) - shoulder(by)) / far);
        if (ears < 0.25f) continue;
        Glimpse& r = a.regardOf(by.e.id);
        auto least = [&](float& x, float y) { x = std::max(x, y); };
        switch (state) {
            case K::Pain: least(r.hurt, 0.65f); break;
            case K::Bleeding: least(r.wound, 0.6f); break;
            case K::Hungry: least(r.hungry, far < 0.3f ? 0.4f : 0.8f); break;
            case K::Scared: least(r.afraid, 0.6f); break;
            case K::Sad: case K::Grief: case K::Lonely: least(r.sad, 0.6f); break;
            case K::Angry: least(r.angry, 0.6f); break;
            case K::Sick: case K::Old: case K::Tired: least(r.weak, 0.5f); break;
            case K::Fine: case K::Great: r.hurt *= 0.6f, r.sad *= 0.6f, r.afraid *= 0.6f, r.angry *= 0.6f, r.hungry *= 0.4f; break;       // well, if it says so
            default: break;
        }
        if (!r.fresh(lived_)) r.at = lived_, r.where = shoulder(by), least(r.sure, 0.4f * ears);
    }
}

// ------------------------------------------------------------------------------------------------- those who hardly know each other
// How much of an unknown quantity the other one is.
float Stage::strange(const Actor& a, int who) const {
    const Relation* r = a.e.mind.knows(who);
    return r ? sat(1 - r->known / 0.35f - r->bond) : 1.f;
}
void Stage::approaches(Actor& a, Actor& o, const Glimpse& r, std::vector<Offer>& out) {
    Mind& m = a.e.mind;
    const vec3 f = foot(a), c = boxOf(o).c;
    const float d = flat(c - f), odd = strange(a, o.e.id), need = r.plight();
    const bool line = rooted(a);
    bool tended = false;                                                      // somebody is already looking after it: that takes the weight off one's own shoulders
    for (const Glimpse& k : a.regard_) tended |= k.who >= 0 && k.who != o.e.id && k.fresh(lived_) && k.doing == Glimpse::Cares && k.on == o.e.id;
    auto since = [&](double t, float s) { return smooth(0.35f * s, s, float(std::min(lived_ - t, 1e6))); };
    auto offer = [&](Deed k, vec3 at, float reach, float value) { return propose(a, out, k, at, reach, value, o.e.id); };
    // is something wrong with it? then one can ask
    const bool mute = a.e.organs.speaks() < 0.12f || m.ordeal.rules();
    if (need > 0.22f && !mute && a.speaking <= 0 && a.talking < 0 && o.talking < 0 && r.doing != Glimpse::Attacks && r.doing != Glimpse::Cares && !(a.refusedBy == o.e.id && a.refusedT > 0) && since(r.asked, 70) > 0.5f)
        offer(D_ASK, line ? f : c, line ? 1 : 0.075f, (tended ? 0.5f : 1.f) * need * since(r.asked, 70));
    // one can also look first
    const float puzzle = std::max({0.55f * odd * (1 - smooth(20, 90, float(std::max(0., 120. - (lived_ - r.eyed))))), 0.8f * need, 1.3f * r.threat, 0.7f * float(r.armed), 0.3f * float(r.doing == Glimpse::Works || r.doing == Glimpse::Plays)});
    if (a.e.sees() > 0.15f && since(r.eyed, 45) > 0.3f) offer(D_EYE, f, 1, puzzle * since(r.eyed, 45));
    // or have nothing to do with it
    if (!line && since(r.kept, 40) > 0.3f && d < 0.24f) offer(D_KEEPOFF, aside(a, c), 0.026f, sat(0.42f * odd + 1.1f * r.threat + 0.25f * need + 0.30f * sat(2 * (m.trait[TOUCHY] - 0.5f)) * odd) * since(r.kept, 40) * sat(1.25f - d / 0.24f));
    // or fetch somebody who can do more
    if (need > 0.5f && !tended && !mute && a.speaking <= 0 && since(r.called, 90) > 0.5f) {
        int ears = 0;
        for (auto& k : actors) ears += k.get() != &a && k.get() != &o && !k->e.dead && !k->hidden && k->will.nap <= 0 && length(foot(*k) - f) < 0.5f;
        if (ears || hand_.there || site == FACTORY) offer(D_CALL, f, 1, need * (a.e.hands() ? 0.8f : 1.1f) * (ears ? 1.f : 0.6f));
    }
}
// Out of the way, but not out of sight: a place farther off from it, on the same floor.
vec3 Stage::aside(const Actor& a, vec3 from) const {
    const vec3 f = foot(a);
    vec3 away = f - from;
    away.y = 0;
    away = normalize(away + vec3{1e-4f, 0, 0});
    vec3 best = f;
    float top = 0.02f;
    for (int i = -3; i <= 3; i++) {
        const float t = 0.45f * float(i), cs = std::cos(t), sn = std::sin(t);
        const vec3 dir{away.x * cs - away.z * sn, 0, away.x * sn + away.z * cs};
        for (float far : {0.10f, 0.17f}) {
            const vec3 p = within(a, f + dir * far);
            if (way(f, p) > 0.4f) continue;
            float s = std::min(flat(p - from), 0.30f) - 0.25f * far + 0.02f * a.e.mind.why.lean(uint32_t(i + 9) * 71u);
            for (auto& k : actors) if (k.get() != &a && !k->e.dead && flat(foot(*k) - p) < 0.06f) s -= 0.12f;
            if (s > top) top = s, best = p;
        }
    }
    return best;
}

// ------------------------------------------------------------------------------------------------- how that looks
bool Stage::regards(Actor& a, Actor& o, vec3 at, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a), his = restToWorld(o, {0, 55, 8});
    const bool line = rooted(a);
    const float haste = 0.25f + 0.5f * m.arousal();
    Glimpse& r = a.regardOf(o.e.id);
    auto end = [&](float v) { a.foe = -1, a.waitT = 0, a.span = 0, came[now.deed][v > 0]++, w.finish(m, v); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return line || travel(a, to, reach, dt, fx, h); };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    auto hands = [&](std::initializer_list<Act> l, vec3 p, float force, float secs) { if (e.hands() && a.order.left <= 0.05f && !a.lying) act(a, anyOf(a, l), p, force, secs); };
    auto knows = [&](float by) { Relation& k = m.relation(o.e.id); k.known = std::min(std::max(k.known, 0.34f), k.known + by); };
    const float need = r.plight();
    switch (now.deed) {
        case D_ASK: {                                                    // "is something wrong?": it goes there, bends towards it, asks, and waits for an answer
            look(his);
            if (w.step == 0) {
                if (o.e.dead) { end(-0.3f); break; }
                if (!go(at, now.reach, haste + 0.35f * need)) { if (w.t > 12) end(-0.1f); break; }
                r.asked = lived_, m.relation(o.e.id).known = std::max(m.relation(o.e.id).known, 0.05f);
                if (converse(a, o, 0, fx)) { next(-1); break; }        // AIM_STATE: how is it?
                // it cannot answer: spoken to all the same, and touched
                hands({Act::Reach, Act::Pat, Act::HandOnChest}, his, 1.1f, 2.0f), a.order.lean = {0.24f, 0, 0};
                speaks(a, {Move::AskState, sightOf(r)}, o.e.id, 0.5f, fx);
                next(m.why.pause(2.2f, 3.6f));
                break;
            }
            if (a.span < 0) { if (a.talking < 0) feel(o, S_COMFORTED, 0.25f, e.id, s), knows(0.05f), askedAfter_++, end(0.5f); break; }
            a.order.lean = {0.20f, 0, 0};
            if (w.t > a.span) feel(o, S_COMFORTED, 0.25f, e.id, s), askedAfter_++, m.add(DISTRESS, 0.12f * need * m.trait[EMPATHY]), end(0.3f);
            break;
        }
        case D_EYE: {                                                    // it stays where it is and has a good look; too near, it takes a step back first
            look(his, 0.4f);
            if (w.step == 0) {
                if (!line && flat(his - f) < 0.055f && w.t < 3 && !go(aside(a, boxOf(o).c), 0.03f, 0.2f)) break;
                hands({Act::ChinRub, Act::Peer, Act::Crossed, Act::HandsBehind, Act::RubArm, Act::TapHead, Act::TugCollar, Act::HugSelf}, his, 0.8f, m.why.pause(2, 4));
                next(m.why.pause(3.5f, 9) * (0.7f + 0.6f * m.trait[PATIENT]) * (1 - 0.4f * m.trait[IMPULSE]));
                break;
            }
            a.order.lean = {r.threat > 0.35f || m.trait[COWARD] > 0.65f ? -0.10f : 0.08f, 0.10f * std::sin(w.t * 0.9f + float(e.id)), 0};
            if (w.t > 0.55f * a.span && w.step == 1) w.step = 2, hands({Act::ChinRub, Act::Crossed, Act::RubArm, Act::HandsHips, Act::HandsBehind}, his, 0.7f, m.why.pause(1.5f, 3));
            if (o.e.dead || !r.fresh(lived_)) { r.eyed = lived_, end(-0.05f); break; }
            if (w.t < a.span) break;
            r.eyed = lived_, knows(0.07f), eyed_++, m.emo[INTEREST] *= 0.8f, end(0.35f);
            break;
        }
        case D_KEEPOFF: {                                                // rather not: it moves off, turns its shoulder to it, and glances back now and then
            const vec3 c = boxOf(o).c;
            if ((w.step & 1) == 0) {
                if (w.t < 0.6f && w.step == 0) look(his);
                if (!go(now.at, now.reach, 0.22f + 0.5f * r.threat) && w.t < 8) break;
                next(m.why.pause(5, 13));
                break;
            }
            const float beat = std::fmod(w.t + 0.7f * float(e.id), 4.2f);
            if (beat < 0.9f) look(his); else look(s + normalize(vec3{f.x - c.x, 0.2f, f.z - c.z} + vec3{1e-4f, 0, 0}) * 0.2f);
            hands({Act::RubArm, Act::Crossed, Act::HugSelf, Act::HandsBehind, Act::DrumFingers, Act::TugCollar}, a.regard, 0.7f, m.why.pause(2, 4));
            if (!line && flat(c - f) < 0.085f && w.step < 5 && w.t > 1) { now.at = aside(a, c), next(); break; }        // it has come after it: on again
            if (w.t > a.span) r.kept = lived_, keptOff_++, m.need[N_PRIVACY] *= 0.7f, end(0.3f);
            break;
        }
        case D_CALL: {                                                   // it cannot, or dares not, do it alone: "over here!"
            if (w.step == 0) {
                look(his);
                if (e.hands()) act(a, Act::Point, his, 1.1f, 1.2f);
                talk(a, Topic::BloodSee, 0.7f, fx), r.called = lived_, summoned_++;
                next(1.3f);
                break;
            }
            Actor* near = nullptr;
            for (auto& k : actors) if (k.get() != &a && k.get() != &o && !k->e.dead && !k->hidden && k->will.nap <= 0 && (!near || length(foot(*k) - f) < length(foot(*near) - f)) && length(foot(*k) - f) < 0.5f) near = k.get();
            look(near ? restToWorld(*near, {0, 55, 8}) : hand_.there ? hand_.p : eye);
            if (w.step == 1 && w.t > a.span) {
                hands({Act::Beckon, Act::WaveBoth, Act::Wave}, a.regard, 1.2f, 2);
                // now they know, too: from hearsay, until they have looked for themselves
                for (auto& k : actors) if (k.get() != &a && k.get() != &o && !k->e.dead && k->e.organs.hears() > 0.25f && length(foot(*k) - f) < 0.5f) {
                    Glimpse& q = k->regardOf(o.e.id);
                    q.hurt = std::max(q.hurt, 0.75f * r.sure * need), q.where = boxOf(o).c, q.at = std::max(q.at, lived_ - 1), q.sure = std::max(q.sure, 0.45f), q.called = std::max(q.called, lived_ - 30);        // one call is enough
                    if (k->regardT <= 0.3f) k->regard = his, k->regardT = 1.8f;
                }
                next(2.2f);
                break;
            }
            if (w.step == 2 && w.t > a.span) end(near ? 0.4f : 0.f);
            break;
        }
        default: return false;
    }
    return true;
}
// Which question goes with what can be seen of it.
int Stage::sightOf(const Glimpse& r) {
    namespace A = says::AskState;
    const std::pair<float, int> l[] = {{1.1f * r.wound, A::Wound}, {r.sad, A::Crying}, {0.5f * float(r.bare), A::Naked}, {0.9f * r.angry, A::Angry}, {0.95f * r.afraid, A::Shaking}, {0.8f * r.hurt, A::Sick}};
    float top = 0.3f;
    int k = A::General;
    for (auto& [x, w] : l) if (x > top) top = x, k = w;
    return k;
}
