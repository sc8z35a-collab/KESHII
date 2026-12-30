// What becomes of the inspector: pay, promotion, rent, free days, what the customers want, and the shop where his own turn up again.
#include "game/game.h"
#include "game/poi.h"

using namespace mind;
using namespace rules;

namespace {
const vec4 INK{0.07f, 0.075f, 0.09f, 1};
const vec4 PAPER_{0.93f, 0.92f, 0.89f, 1}, DIM{0.62f, 0.62f, 0.60f, 1}, AMBER{0.98f, 0.66f, 0.16f, 1}, GREEN{0.36f, 0.80f, 0.42f, 1}, RED{0.90f, 0.16f, 0.12f, 1};
vec4 fade(vec4 c, float a) { c.w *= a; return c; }
}  // namespace

// ------------------------------------------------------------------------------------------------- money
void Game::charge(int yen) {
    if (yen <= 0) { money -= yen; return; }
    money = std::max(std::min(money, 0), money - yen);
}
int Game::boxPay() const {
    int pay = wage;
    if (tally.boxes > MIN_BOXES) pay += EXTRA_PER_BOX;
    if (career.extra) pay += HOLIDAY_EXTRA;
    if (career.boom > 0.35f) pay += BOOM_EXTRA;
    return pay;
}
void Game::payRent() {
    while (career.rents < day / MONTH) career.rents++, money -= RENT, tally.rent += RENT;       // the one thing that may leave him in debt
}

// ------------------------------------------------------------------------------------- what is good enough today
float Game::bar(int wish) const {
    switch (wish) {
        case W_SHAPE: case W_TOUGH: case W_PULL: return 0.55f;
        case W_WHOLE: return 0.66f;
        case W_CLEAN: return 0.72f;
        case W_COAT: return 0.70f;
        default: return 0;
    }
}
float Game::worth(const Eraser& e, int wish) const {
    switch (wish) {
        case W_SHAPE: return sat(e.shape - 0.8f * e.damage());
        case W_TOUGH: return e.tough;
        case W_PULL: return e.pull;
        case W_WHOLE: return sat(1 - e.damage() / DAMAGE_OK);
        case W_CLEAN: return sat(1 - std::max({e.dirt, 1.5f * e.mould, 0.8f * e.mouth, 0.8f * e.eyes, 1.2f * e.bleeding()}));
        case W_COAT: return e.naked() ? 0.f : sat(1 - std::max({e.sleeve.torn, 0.7f * e.sleeve.wear, 0.8f * e.sleeve.dirt}));
        default: return 1;
    }
}
bool Game::fits(const Eraser& e) const {
    if (e.breed) return false;                             // the rules of the firm: whatever is not like the others is scrap
    if (e.dead || e.naked() || e.damage() > DAMAGE_OK || e.mould > 0.4f) return false;
    if (e.pull < (PULL_PASS_N - PULL_BREAK_BASE) / PULL_BREAK_SPAN - 0.02f) return false;
    return career.wish == W_ANY || worth(e, career.wish) >= bar(career.wish) - 0.01f;
}

// ------------------------------------------------------------------------------------------------ promotion
// Not the days count but the work: how good what he sends out is, how much of it, how clean the bench, whom he gives another
// chance, and what he was caught at. The figure creeps up to 99 and stays there.
void Game::assess() {
    Career& c = career;
    const float n = float(tally.boxes);
    const float q = n > 0 ? tally.worth / (n * float(BOX_SIZE)) : 0;
    float blood = 0;
    for (const Patch& p : factory.fluids.patches) blood += p.bloody() + 0.5f * p.dirty();
    const float clean = sat(1 - 2.2f * blood);
    const float fines = float(tally.fineCruelty > 0) + 1.6f * float(tally.fineTheft > 0) + 0.6f * float(tally.fineFilth > 0);
    c.pace = lerp(c.pace, n, 0.12f);
    float mark = 1.6f * (q - 0.58f) + 0.5f * (1 - std::exp(-std::max(n - float(MIN_BOXES), 0.f) / 7)) + 0.15f * (clean - 0.5f) + 0.05f * float(std::min(tally.returned, 3));
    mark -= 0.35f * fines + 0.5f * suspicion + 0.7f * (n > 0 ? float(tally.bad) / n : 0.f);
    c.merit = clampf(c.merit + std::max(-4.f, 6 * mark), 0, MERIT_MAX);
    if (c.rank < 3 && c.merit >= RANK_AT[c.rank]) {
        c.rank++, tally.promoted = true;
        const int before = wage;
        wage = std::min(PAY_MAX, wage + RANK_RAISE), tally.raise += wage - before;
    }
    if (c.rank == 3) {
        c.deputy++;
        // so close; and then one morning somebody else sits there. Once, and always.
        if (c.chair == 0 && (c.merit >= CHAIR_MERIT || c.deputy >= CHAIR_DAYS)) c.chair = 1;
    }
    c.month += tally.boxes, c.boxes += tally.boxes, c.recycled += tally.recycled, c.days++;
}

// ------------------------------------------------------------------------------------------ out into the world
void Game::shipOut(std::unique_ptr<Actor> a) {
    if (!a) return;
    if (a->tile >= 0) tiles.drop(a->tile), a->tile = -1;
    a->body = -1, a->slot = -1, a->item = -1;
    career.shipped++;
    if (a->e.dead) return;
    const Mind& m = a->e.mind;
    Abroad w;
    w.joy = m.emo[JOY] + m.emo[HOPE] + 0.4f * (m.mood[JOY] + m.mood[HOPE]) + 0.3f * m.belief[B_SHIP];
    w.left = day, w.a = std::move(a);
    // the three who went most gladly this month are remembered whatever happens
    Abroad* least = nullptr;
    int best = 0;
    for (Abroad& o : abroad) if (o.best && !o.back) { best++; if (!least || o.joy < least->joy) least = &o; }
    w.best = best < UNSOLD || w.joy > least->joy;
    if (w.best && best >= UNSOLD) least->best = false;
    if (!w.best && !why.due(0.12f)) return;
    abroad.push_back(std::move(w));
    while (abroad.size() > size_t(ABROAD_MAX)) {
        size_t i = 0;
        while (i < abroad.size() && (abroad[i].best || abroad[i].back)) i++;
        if (i >= abroad.size()) i = 0;
        abroad.erase(abroad.begin() + long(i));
    }
}
void Game::monthEnd() {
    const bool many = career.month >= UNSOLD_FROM;
    for (Abroad& o : abroad)
        if (o.best && !o.back) o.best = false, o.back = many ? day + SALE_DAYS + why.turn(MONTH - SALE_DAYS) : 0;
    career.month = 0;
}

// ------------------------------------------------------------------------------------------------- the market
int Game::marketPrice() const {
    const float k = std::exp2(0.62f * career.boom);
    return int(lround(float(ERASER_PRICE) * k / 10)) * 10;
}
void Game::market() {
    Career& c = career;
    if (--c.boomDays <= 0) {
        const float r = why.range(0, 1);
        c.boomTo = r < 0.40f ? why.range(-0.15f, 0.15f) : r < 0.72f ? why.range(0.5f, 1.f) : why.range(-1.f, -0.5f);
        c.boomDays = 5 + why.turn(12);
    }
    c.boom = clampf(lerp(c.boom, c.boomTo, 0.38f) + 0.03f * why.normal(), -1, 1);
    // nobody buys them any more: the wholesaler sends back what he cannot get rid of
    if (c.boom < -0.35f)
        for (int n = 1 + why.turn(2); n > 0 && !pitFull() && roomToBeBorn(); n--) {
            auto a = make(why.range(0.45f, 0.75f), why.range(40, 260));
            a->e.mind.feel(S_UNSOLD, 1);
            intoPit(std::move(a), true);
        }
}
void Game::stock() {
    shelf.clear();
    for (bool& p : pick_) p = false;
    auto own = [&](const Abroad& o, bool sale) {
        Listing l;
        l.own = o.a->e.id, l.pattern = std::max(o.a->e.sleeve.pattern, 0), l.sale = sale;
        l.price = sale ? int(lround(float(marketPrice()) * 0.05f)) * 10 : marketPrice();
        shelf.push_back(l);
    };
    for (const Abroad& o : abroad)
        if (o.back && o.back > day && o.back - day <= SALE_DAYS && int(shelf.size()) < SHELF) own(o, true);
    std::vector<int> pool;
    for (size_t i = 0; i < abroad.size(); i++) if (!abroad[i].back && !abroad[i].best && day - abroad[i].left >= 2) pool.push_back(int(i));
    while (int(shelf.size()) < SHELF) {
        if (!pool.empty() && why.due(OWN_SHARE)) {
            const int k = why.turn(int(pool.size()));
            own(abroad[size_t(pool[size_t(k)])], false);
            pool.erase(pool.begin() + k);
            continue;
        }
        Listing l;
        l.seed = rng.u32(), l.pattern = why.turn(SLEEVE_KINDS), l.quality = why.range(0.6f, 0.86f), l.age = why.range(20, 365);
        l.price = int(lround(float(marketPrice()) * why.range(0.93f, 1.07f) / 10)) * 10;
        shelf.push_back(l);
    }
    for (size_t i = shelf.size(); i-- > 1;) std::swap(shelf[i], shelf[size_t(why.turn(int(i) + 1))]);
}
int Game::shelfSum() const {
    int sum = 0;
    for (size_t i = 0; i < shelf.size(); i++) if (pick_[i]) sum += shelf[i].price;
    return sum;
}
void Game::buyShelf() {
    for (size_t i = 0; i < shelf.size(); i++) {
        if (!pick_[i]) continue;
        pick_[i] = false;
        Listing& l = shelf[i];
        l.gone = true;
        if (l.own) {
            const auto it = std::find_if(abroad.begin(), abroad.end(), [&](const Abroad& o) { return o.a->e.id == l.own; });
            if (it == abroad.end()) continue;
            std::unique_ptr<Actor> a = std::move(it->a);
            for (int d = (day - it->left) * LIFE_SPEED; d > 0 && !a->e.dead; d--) a->e.night(AT_HOME, 0.05f, 0.5f, 0, 2);
            abroad.erase(it);
            a->e.restore(), a->reunion = 1.6f;             // only the memory is left of what happened on the bench
            moveIn(std::move(a));
        } else {
            auto a = make(l.quality, l.age);
            if (a->e.sleeve.pattern >= 0) a->e.sleeve.pattern = l.pattern;
            moveIn(std::move(a));
        }
    }
}
// They have met before.
void Game::meet(Actor& a, Fx& fx) {
    Mind& m = a.e.mind;
    const float cruel = m.belief[B_HAND_CRUEL] + 0.4f * m.expects(C_HAND, O_PAIN), kind = m.belief[B_HAND_KIND] + 0.4f * m.expects(C_HAND, O_CARE);
    a.regard = cam.pos, a.regardT = 4;
    if (cruel > kind + 0.05f) {
        m.add(FEAR, 0.75f), m.add(ANGER, 0.5f * m.trait[GRUDGE] + 0.2f), m.add(DISTRESS, 0.4f);
        home.say(a, Topic::KnowCruel, 0.9f, fx);
        a.order = {m.trait[COWARD] > 0.5f ? Act::Shield : Act::Point, cam.pos, 1.5f, 3};
    } else {
        m.add(JOY, 0.6f), m.add(HOPE, 0.5f), m.add(RELIEF, 0.4f);
        home.say(a, Topic::KnowKind, 0.8f, fx);
        a.order = {Act::Wave, cam.pos, 1.5f, 3};
    }
}

// ------------------------------------------------------------------------------------------------- a new day
// Some have lived out there for as long as they can remember, and there are always a few of them.
void Game::townsfolk(int most) {
    int n = 0;
    for (auto& a : home.rovers) n += !a->e.dead && !a->homeOwned;
    for (; n < most && souls() < SOULS - LINE_SHARE; n++) {
        auto a = make(why.range(0.3f, 0.8f), why.range(20, 90));
        a->e.sleeve.pattern = why.due(0.5f) ? -1 : a->e.sleeve.pattern;
        home.settle(std::move(a), why.turn(poi::OUTSIDE));
    }
}
void Game::dawn() {
    lorry();
    townsfolk(day % 3 ? 3 : 6);
    if (day > 1 && (day - 1) % MONTH == 0) monthEnd();
    for (size_t i = 0; i < abroad.size(); i++) {
        if (!abroad[i].back || abroad[i].back > day) continue;
        if (!roomToBeBorn() || pitFull()) { abroad[i].back = day + 1; continue; }      // no room: it stays with the wholesaler for another day
        std::unique_ptr<Actor> a = std::move(abroad[i].a);
        abroad.erase(abroad.begin() + long(i)), i--;
        for (int d = (day - a->e.joined) * LIFE_SPEED / 2; d > 0 && !a->e.dead; d--) a->e.night(AT_HOME, 0.1f, 0.3f, 0.2f, 2);
        a->e.restore();
        a->e.mind.feel(S_UNSOLD, 1), a->e.mind.add(DESPAIR, 0.5f), a->e.mind.add(GRIEF, 0.4f);
        intoPit(std::move(a), true);
    }
    market(), stock();
    const uint8_t was = career.wish;
    do career.wish = uint8_t(why.due(0.22f) ? int(W_ANY) : 1 + why.turn(int(WISHES) - 1)); while (career.wish == was && was != W_ANY);
    career.off = day % REST_EVERY == 0, career.extra = false;
    auditIn -= 1;
    outAt = why.due(BLACKOUT) ? why.range(45, 260) : -1;
    home.heat_ = why.due(HOT_DAY) ? why.range(0.55f, 1) : 0;
}

// ---------------------------------------------------------------------------------------------- shown on screen
void Game::drawShelf(SceneView& v, float sx, float sy, float sw, float sh, float up, int sum) {
    const vec4 ink = fade(INK, up);
    const float cw = (sw - 100 - 4 * 20) / 5, ch = 282, pic = 214;
    auto flat = [&](size_t from) { for (size_t i = from; i < v.ui.size(); i++) v.ui[i].par.x = 0; };       // dark on paper, without a shadow
    const int room = std::min(HOUSE_CAP[std::min(3, house + cart_[I_HOUSE])] + (annex || cart_[I_ANNEX] ? ANNEX_CAP : 0) - homeCount(), SOULS - souls());
    int chosen = 0;
    for (bool p : pick_) chosen += p;
    for (size_t i = 0; i < shelf.size(); i++) {
        const Listing& l = shelf[i];
        const float x = sx + 50 + float(i % 5) * (cw + 20), y = sy + 112 + float(i / 5) * (ch + 20);
        const bool on = pick_[i], can = !l.gone && (on || (sum + l.price <= money && chosen < room));
        quad(v, 1, x, y, cw, ch, {1, 1, 1, up}, {26, 0, 0, 0});
        const float cx = float(l.pattern % 5) / 5, cy = float(l.pattern / 5) / 4;
        quad(v, 3, x + (cw - pic) / 2, y + 4, pic, pic, {1, 1, 1, up * (l.gone ? 0.15f : 1.f)}, {0, 0, 0, 0}, goodsTex_, {cx, cy, cx + 0.2f, cy + 0.25f});
        size_t from = v.ui.size();
        if (l.gone) { icon(v, Icon::Check, x + cw / 2, y + ch / 2, 70, {0.25f, 0.62f, 0.30f, up}); flat(from); continue; }
        number(v, l.price, x + cw / 2, y + ch - 36, 34, l.sale ? fade(RED, up) : fade(ink, can ? 1.f : 0.4f), 1, 1);
        // only he can see it
        if (l.own) icon(v, Icon::Ji, x + 30, y + 30, 24, fade(ink, 0.75f)), icon(v, Icon::Bun, x + 55, y + 30, 24, fade(ink, 0.75f)), icon(v, Icon::No, x + 79, y + 30, 24, fade(ink, 0.75f));
        flat(from);
        if (on) {
            quad(v, 1, x, y, cw, ch, {0.96f, 0.63f, 0.14f, up}, {26, 7, 0, 0});
            quad(v, 1, x + cw - 62, y + 14, 48, 48, {0.96f, 0.63f, 0.14f, up}, {24, 0, 0, 0});
            from = v.ui.size(), icon(v, Icon::Check, x + cw - 38, y + 38, 28, ink), flat(from);
        }
        if (can || on) regions_.push_back({B_PICK + int(i), x, y, cw, ch});
    }
    (void)sh;
}

// Day 209: how it went, in figures.
void Game::drawSum(SceneView& v, float up) {
    const float W = 1080 * aspect(), H = 1080, t = phaseT_ - 0.4f;
    quad(v, 1, 0, 0, W, H, {0.012f, 0.012f, 0.014f, 0.94f * up}, {0, 0, 0, 0});
    struct Row { Icon i; long n; vec4 c; };
    const Row rows[6] = {{Icon::Carton, career.boxes, PAPER_}, {Icon::Rubber, career.shipped, PAPER_}, {Icon::Pit, career.pitted, PAPER_}, {Icon::Swap, career.recycled, PAPER_},
                         {Icon::Skull, career.died, RED}, {Icon::House, homeCount(), AMBER}};
    icon(v, Icon::Sun, W / 2 - 70, 130, 70, fade(DIM, up)), number(v, day, W / 2 - 14, 130, 60, fade(DIM, up));
    int k = 0;
    for (const Row& r : rows) {
        const float a = up * smooth(0, 0.5f, t - 0.45f * float(k)), y = 270 + float(k) * 92;
        icon(v, r.i, W / 2 - 170, y, 62, fade(r.c, a));
        number(v, long(float(r.n) * smooth(0, 0.8f, t - 0.45f * float(k))), W / 2 + 190, y, 56, fade(r.c, a), 2);
        k++;
    }
    if (t > 3.8f) button(v, B_NEXT, Icon::Phone, W / 2, H - 80, 110, false, up * smooth(3.8f, 4.4f, t));
}

// One morning the chair is taken.
void Game::drawChair(SceneView& v, float up) {
    const float W = 1080 * aspect(), H = 1080, t = phaseT_, zoom = 1 + 0.045f * smooth(0, 9, t);
    quad(v, 1, 0, 0, W, H, {0, 0, 0, 1}, {0, 0, 0, 0});
    const float h = std::max(H, W * 0.5f) * zoom, w = h * 2;
    if (chairTex_) quad(v, 3, (W - w) / 2, (H - h) / 2, w, h, {1, 1, 1, up * smooth(0.2f, 1.6f, t)}, {0, 0, 0, 0}, chairTex_, {0, 0, 1, 1});
    const float a = up * smooth(5.0f, 6.0f, t);
    icon(v, Icon::Rank, 86, H - 84, 70, fade(PAPER_, a)), number(v, lround(career.merit), 140, H - 84, 54, fade(PAPER_, a));
    if (t > 6.4f) button(v, B_NEXT, Icon::Boot, W - 100, H - 90, 110, false, up * smooth(6.4f, 7, t));
}

// He walks out in the morning, and they all come with him.
void Game::drawLeave(SceneView& v, float up) {
    const float W = 1080 * aspect(), H = 1080, t = phaseT_, zoom = 1.06f - 0.05f * smooth(0, 26, t);
    quad(v, 1, 0, 0, W, H, {0, 0, 0, 1}, {0, 0, 0, 0});
    const float h = std::max(H, W * 0.5f) * zoom, w = h * 2;
    const float out = smooth(24, 28, t);
    if (roadTex_) quad(v, 3, (W - w) / 2, (H - h) / 2, w, h, {1, 1, 1, up * smooth(0.5f, 4, t) * (1 - out)}, {0, 0, 0, 0}, roadTex_, {0, 0, 1, 1});
    const float a = up * smooth(16, 18, t) * (1 - out);
    const float y = H - 90;
    icon(v, Icon::Sun, W / 2 - 520, y, 56, fade(PAPER_, a)), number(v, day, W / 2 - 474, y, 46, fade(PAPER_, a));
    icon(v, Icon::Carton, W / 2 - 180, y, 56, fade(PAPER_, a)), number(v, career.boxes, W / 2 - 134, y, 46, fade(PAPER_, a));
    icon(v, Icon::Rubber, W / 2 + 200, y, 56, fade(AMBER, a)), number(v, long(pocket.size()), W / 2 + 246, y, 46, fade(AMBER, a));
    if (t > 29) button(v, B_NEXT, Icon::Turn, W / 2, H / 2, 110, false, up * smooth(29, 30, t));
}

// The room at home, on a small dark screen. One can look, and that is all.
void Game::drawWatch(SceneView& v, float up) {
    const float W = 1080 * aspect(), H = 1080, m = 40;
    const vec4 c = fade(PAPER_, 0.55f * up);
    for (float x : {m, W - m - 90}) for (float y : {m, H - m - 5}) quad(v, 1, x, y, 90, 5, c, {0, 0, 0, 0});
    for (float x : {m, W - m - 5}) for (float y : {m, H - m - 90}) quad(v, 1, x, y, 5, 90, c, {0, 0, 0, 0});
    const bool lit = std::fmod(phaseT_, 1.6f) < 1.0f;
    if (lit) quad(v, 1, m + 34, m + 34, 22, 22, fade(RED, up), {11, 0, 0, 0});
    // when it is: hours and minutes of the shift
    const int mins = 9 * 60 + int(clock * 0.9f);
    number(v, mins / 60 % 24, W - m - 128, m + 48, 40, fade(PAPER_, 0.8f * up), 2);
    quad(v, 1, W - m - 116, m + 36, 6, 6, fade(PAPER_, 0.8f * up), {3, 0, 0, 0}), quad(v, 1, W - m - 116, m + 54, 6, 6, fade(PAPER_, 0.8f * up), {3, 0, 0, 0});
    number(v, mins % 60 / 10, W - m - 98, m + 48, 40, fade(PAPER_, 0.8f * up), 0), number(v, mins % 10, W - m - 74, m + 48, 40, fade(PAPER_, 0.8f * up), 0);
    button(v, B_WATCH, Icon::Exit, W - 110, H - 110, 104, false, up);
}

// His steps on the road, and small voices out of his pocket.
void Game::leaving(float dt, Fx& fx) {
    const float t = phaseT_;
    if ((stepT_ -= dt) <= 0 && t > 1.5f && t < 25) stepT_ = 0.60f, fx.play(Snd::Step, ear + vec3{rng.chance(0.5f) ? 0.1f : -0.1f, -0.8f, -0.1f}, 0.34f * (1 - smooth(19, 25, t)), rng.range(1.0f, 1.12f));
    if ((stirT_ -= dt) > 0 || t < 4 || t > 24 || pocket.empty()) return;
    stirT_ = why.range(1.1f, 3.2f);
    Actor& a = *pocket[size_t(why.turn(int(pocket.size())))];
    const Topic T[] = {Topic::Leaving, Topic::Leaving, Topic::KnowKind, Topic::Calm, Topic::Hum, Topic::Chat, Topic::Greet};
    const size_t n = fx.sounds.size();
    home.say(a, T[a.e.mind.why.turn(7)], 0.35f, fx);
    for (size_t i = n; i < fx.sounds.size(); i++) fx.sounds[i].at = ear + vec3{-0.16f, -0.22f, -0.05f}, fx.sounds[i].wall = 0.8f;
}
