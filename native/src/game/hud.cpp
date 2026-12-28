// Numbers, icons and the things on the bench that belong to nobody. Not a single word.
#include "game/game.h"

using namespace mind;
using namespace rules;

static const vec4 PAPER_{0.94f, 0.92f, 0.87f, 1}, DIM{0.80f, 0.79f, 0.75f, 0.85f}, AMBER{1.0f, 0.66f, 0.20f, 1}, RED{0.95f, 0.16f, 0.10f, 1}, GREEN{0.40f, 0.86f, 0.42f, 1}, BLACK{0, 0, 0, 1};
static vec4 fade(vec4 c, float a) { return {c.x, c.y, c.z, c.w * a}; }

// ------------------------------------------------------------------------------------------------- pieces
PropDraw& Game::prop(SceneView& v, int mesh, const mat4& m) {
    PropDraw d;
    d.mesh = mesh_[mesh], d.m = m, d.seed = float(mesh) * 0.37f;
    v.props.push_back(d);
    return v.props.back();
}
void Game::quad(SceneView& v, int mode, float x, float y, float w, float h, vec4 col, vec4 par, uint32_t tex, vec4 uv, float rot) {
    float k = ph / 1080;
    UiQuad q;
    q.rect = {x * k, y * k, w * k, h * k}, q.uv = uv, q.col = col, q.par = par, q.tex = tex, q.mode = uint32_t(mode), q.rot = rot;
    if (mode == 1) q.par.x *= k, q.par.y *= k;
    if (mode == 2) q.par.y *= k;
    if (mode == 3 || mode == 4) q.par.x *= k;
    v.ui.push_back(q);
}
static vec4 cell(int i) {
    float x = float(i % ICON_COLS), y = float(i / ICON_COLS);
    return {x / ICON_COLS, y / ICON_ROWS, (x + 1) / ICON_COLS, (y + 1) / ICON_ROWS};
}
void Game::icon(SceneView& v, Icon i, float cx, float cy, float size, vec4 col, float rot) {
    float s = size / (1 - 2 * ICON_MARGIN);
    quad(v, 0, cx - s / 2, cy - s / 2, s, s, col, {0.8f, 0, 0, 0}, uiTex_, cell(int(i)), rot);
}
// Returns the width; align 0 left, 1 centre, 2 right.
float Game::number(SceneView& v, long n, float x, float y, float h, vec4 col, int align, int sign) {
    int g[24], c = 0;
    bool neg = n < 0;
    unsigned long u = neg ? 0ul - static_cast<unsigned long>(n) : static_cast<unsigned long>(n);
    if (sign & 8) g[c++] = int(Icon::Percent);
    int k = 0;
    do {
        if (k && k % 3 == 0 && !(sign & 8)) g[c++] = int(Icon::Comma);
        g[c++] = int(u % 10), u /= 10, k++;
    } while (u && c < 20);
    if (sign & 1) g[c++] = int(Icon::Yen);
    if (sign & 16) g[c++] = int(Icon::Times);
    if (neg || (sign & 4)) g[c++] = int(Icon::Sub);
    else if (sign & 2) g[c++] = int(Icon::Add);
    float cellH = h / GLYPH_CAP, w = 0;
    for (int i = 0; i < c; i++) w += GLYPH_ADV[g[i]] * cellH;
    float at = align == 0 ? x : align == 1 ? x - w / 2 : x - w;
    for (int i = c - 1; i >= 0; i--) {
        float a = GLYPH_ADV[g[i]] * cellH;
        quad(v, 0, at + a / 2 - cellH / 2, y - cellH / 2, cellH, cellH, col, {0.9f, 0, 0, 0}, uiTex_, cell(g[i]));
        at += a;
    }
    return w;
}
void Game::tag(SceneView& v, long n, float x, float y, float h, vec4 col, int align, int sign) {
    size_t at = v.ui.size();
    v.ui.push_back({});
    float w = number(v, n, x, y, h, col, align, sign), k = ph / 1080, l = align == 0 ? x : align == 1 ? x - w / 2 : x - w, m = h * 0.36f;
    UiQuad& q = v.ui[at];
    q.rect = {(l - m) * k, (y - h * 0.80f) * k, (w + 2 * m) * k, h * 1.6f * k}, q.uv = {0, 0, 1, 1}, q.col = {0.02f, 0.02f, 0.02f, 0.50f * col.w}, q.par = {h * 0.45f * k, 0, 0, 0}, q.mode = 1;
}
void Game::ringed(SceneView& v, Icon i, float cx, float cy, float size, float value, vec4 col, float alpha) {
    quad(v, 4, cx - size * 0.75f, cy - size * 0.75f, size * 1.5f, size * 1.5f, {0, 0, 0, 0.45f * alpha}, {size * 0.45f, 0, 0, 0});
    quad(v, 2, cx - size / 2, cy - size / 2, size, size, fade(col, alpha), {sat(value), size * 0.10f, 0, 0});
    icon(v, i, cx, cy, size * 0.46f, fade(PAPER_, alpha));
}
void Game::button(SceneView& v, int id, Icon i, float cx, float cy, float size, bool on, float alpha) {
    bool down = false;
    for (const Touch& t : touches) down |= t.role == Touch::Button && t.button == id;
    float s = size * (down ? 0.92f : 1);
    quad(v, 1, cx - s / 2, cy - s / 2, s, s, on ? fade(AMBER, 0.92f * alpha) : vec4{0.02f, 0.02f, 0.02f, 0.42f * alpha}, {s / 2, 0, 0, 0});
    if (!on) quad(v, 1, cx - s / 2, cy - s / 2, s, s, fade(PAPER_, 0.20f * alpha), {s / 2, 1.6f, 0, 0});
    icon(v, i, cx, cy, s * 0.50f, on ? fade({0.10f, 0.07f, 0.02f, 1}, alpha) : fade(PAPER_, alpha));
    regions_.push_back({id, cx - size / 2, cy - size / 2, size, size});
}
void Game::picture(SceneView& v, int item, float x, float y, float size, float alpha) {
    int k = item == I_NOODLE ? 0 : item == I_DRINK ? 1 : item == I_ERASER ? 2 : item == I_SLEEVE ? 3 : item == I_FEEDER ? 7 : 4 + std::min(house, 2);
    float cx = float(k % 4) / 4, cy = float(k / 4) / 2;
    quad(v, 3, x, y, size, size, {1, 1, 1, alpha}, {0, 0, 0, 0}, shopTex_, {cx, cy, cx + 0.25f, cy + 0.5f});
}

// ------------------------------------------------------------------------------------------------- the screen
// What the tests have shown about the one that matters right now.
void Game::results(SceneView& v, const Actor& a, vec2 at, float alpha) {
    const Eraser& e = a.e;
    float x = at.x * 1080, y = at.y * 1080, s = 74;
    auto tone = [&](float q) { return q > 0.62f ? GREEN : q > 0.34f ? AMBER : RED; };
    int n = 0;
    auto put = [&](Icon i, float val, bool known, float live) {
        if (!known && live <= 0) return;
        float cy = y + float(n++) * (s + 16);
        ringed(v, i, x, cy, s, known ? val : live, known ? tone(val) : DIM, alpha);
        if (known) tag(v, lround(val * 100), x + s * 0.80f, cy, 25, fade(PAPER_, alpha), 0);
    };
    bool here = onTable_ == e.id;
    put(Icon::Shape, e.seenShape, e.seenShape >= 0, here && e.seenShape < 0 ? spun_ / (2 * PI) : 0);
    put(Icon::Tough, e.seenTough, e.seenTough >= 0, 0);
    bool pulling = held.id == e.id && (held.mode == Held::Pull || held.mode == Held::Arm) && held.force > 1;
    if (pulling && e.seenPull < 0) {
        float cy = y + float(n++) * (s + 16);
        ringed(v, Icon::Pull, x, cy, s, held.force / PULL_PASS_N, held.force >= PULL_PASS_N ? GREEN : AMBER, alpha);
    } else put(Icon::Pull, e.seenPull, e.seenPull >= 0, 0);
    if (e.damage() > 0.01f) {
        float cy = y + float(n++) * (s + 16);
        ringed(v, Icon::Loss, x, cy, s, e.damage() / DAMAGE_OK, e.damage() > DAMAGE_OK ? RED : AMBER, alpha);
        tag(v, lround(e.damage() * 100), x + s * 0.80f, cy, 25, fade(e.damage() > DAMAGE_OK ? RED : PAPER_, alpha), 0, 8);
    }
}

void Game::hud(SceneView& v, float dt) {
    regions_.clear();
    const float W = 1080 * aspect(), H = 1080, B = 104, M = 78;
    moneyShown_ = approach(moneyShown_, float(money), 7, dt);
    coinT_ = std::max(0.f, coinT_ - dt), pocketFlash_ = std::max(0.f, pocketFlash_ - dt);
    long shownMoney = lround(moneyShown_);
    float up = 1 - fade_;
    if (paused) {
        quad(v, 1, 0, 0, W, H, {0, 0, 0, 0.62f}, {0, 0, 0, 0});
        button(v, B_RESUME, Icon::Play, W / 2, H / 2, 190);
        button(v, B_SOUND, soundOn ? Icon::Sound : Icon::Mute, W / 2 - 250, H / 2, 124);
        button(v, B_BUZZ, Icon::Shake, W / 2 + 250, H / 2, 124, false, buzzOn ? 1 : 0.4f);
        // from the first morning again: only when held
        float hold = 0;
        for (const Touch& t : touches) if (t.role == Touch::Button && t.button == B_RESTART) hold = sat(t.t / RESTART_HOLD);
        button(v, B_RESTART, Icon::Turn, W / 2, H - 130, 92, false, 0.5f + 0.5f * hold);
        if (hold > 0) quad(v, 2, W / 2 - 62, H - 192, 124, 124, RED, {hold, 8, 0, 0});
        if (speed.fps > 0) number(v, lround(speed.fps), 60, H - 50, 22, fade(DIM, 0.6f)), number(v, lround(speed.gpu * 10), 150, H - 50, 22, fade(DIM, 0.6f)), number(v, lround(speed.scale * 100), 240, H - 50, 22, fade(DIM, 0.6f), 0, 8);
        return;
    }
    switch (phase) {
        case Phase::Result: {
            // the wage slip: rows of icon, count, amount
            float t = phaseT_ - 0.35f;
            quad(v, 1, 0, 0, W, H, {0.012f, 0.012f, 0.014f, 0.90f * up}, {0, 0, 0, 0});
            struct Row { Icon i; long n; long yen; vec4 c; };
            std::vector<Row> rows;
            rows.push_back({Icon::Carton, std::min(tally.boxes, MIN_BOXES), long(tally.pay), PAPER_});
            if (tally.extra) rows.push_back({Icon::Add, tally.boxes - MIN_BOXES, long(tally.extra), PAPER_});
            if (tally.fineBox) rows.push_back({Icon::Loss, tally.bad, -long(tally.fineBox), RED});
            if (tally.fineCruelty) rows.push_back({Icon::Eye, 0, -long(tally.fineCruelty), RED});
            if (tally.fineTheft) rows.push_back({Icon::Pocket, 0, -long(tally.fineTheft), RED});
            if (tally.fineFilth) rows.push_back({Icon::Drop, 0, -long(tally.fineFilth), RED});
            rows[0].n = tally.boxes;
            float y = H * 0.5f - float(rows.size()) * 50 - 90, x0 = W / 2 - 330, x1 = W / 2 + 330;
            icon(v, Icon::Sun, x0 + 22, y - 74, 44, fade(DIM, up)), number(v, day, x0 + 64, y - 74, 34, fade(DIM, up));
            for (size_t i = 0; i < rows.size(); i++) {
                float a = up * smooth(0, 0.35f, t - 0.32f * float(i));
                float ry = y + float(i) * 100;
                icon(v, rows[i].i, x0 + 26, ry, 58, fade(rows[i].c, a));
                if (rows[i].n) number(v, rows[i].n, x0 + 84, ry, 40, fade(rows[i].c, a), 0, 16);
                number(v, long(float(rows[i].yen) * smooth(0, 0.6f, t - 0.32f * float(i))), x1, ry, 46, fade(rows[i].c, a), 2, 1 | (rows[i].yen > 0 ? 2 : 0));
            }
            float ry = y + float(rows.size()) * 100 + 22, a = up * smooth(0, 0.4f, t - 0.32f * float(rows.size()));
            quad(v, 1, x0, ry - 62, x1 - x0, 2, fade(DIM, 0.4f * a), {0, 0, 0, 0});
            icon(v, Icon::Coin, x0 + 26, ry + 10, 66, fade(AMBER, a)), number(v, money, x1, ry + 10, 66, fade(AMBER, a), 2, 1);
            if (tally.raise) icon(v, Icon::Up, x1 + 70, y, 46, fade(GREEN, a)), number(v, wage, x1 + 104, y, 36, fade(GREEN, a), 0, 1);
            if (t > 1.6f) button(v, B_NEXT, Icon::Phone, W / 2, H - 96, 118, false, up * smooth(1.6f, 2, t));
            return;
        }
        case Phase::Phone: {
            quad(v, 1, 0, 0, W, H, {0.010f, 0.011f, 0.014f, 0.93f * up}, {0, 0, 0, 0});
            // the handset lies sideways in the hand
            float pw_ = std::min(W - 150, 1900.f), ph_ = 940, px = (W - pw_) / 2, py = (H - ph_) / 2;
            quad(v, 4, px - 60, py - 60, pw_ + 120, ph_ + 120, {0, 0, 0, 0.7f * up}, {60, 0, 0, 0});
            quad(v, 1, px, py, pw_, ph_, {0.030f, 0.031f, 0.034f, up}, {74, 0, 0, 0});
            quad(v, 1, px, py, pw_, ph_, {0.42f, 0.43f, 0.46f, 0.8f * up}, {74, 3, 0, 0});
            float sx = px + 22, sy = py + 22, sw = pw_ - 44, sh = ph_ - 44;
            quad(v, 1, sx, sy, sw, sh, {0.905f, 0.912f, 0.925f, up}, {56, 0, 0, 0});
            vec4 ink{0.07f, 0.075f, 0.09f, up};
            auto plain = [&](Icon i, float cx, float cy, float size, vec4 c) {
                float s = size / (1 - 2 * ICON_MARGIN);
                quad(v, 0, cx - s / 2, cy - s / 2, s, s, c, {0, 0, 0, 0}, uiTex_, cell(int(i)));
            };
            auto digits = [&](long n, float x, float y, float h, vec4 c, int al, int sg) {
                size_t from = v.ui.size();
                float w = number(v, n, x, y, h, c, al, sg);
                for (size_t i = from; i < v.ui.size(); i++) v.ui[i].par.x = 0;
                return w;
            };
            static const int PRICE[ITEMS] = {NOODLE_PRICE, DRINK_PRICE, ERASER_PRICE, SLEEVE_PRICE, 0, DISPENSER_PRICE};
            int sum = 0;
            auto price = [&](int i) { return i == I_HOUSE ? HOUSE_PRICE[std::min(house + 1, 3)] : PRICE[i]; };
            for (int i = 0; i < ITEMS; i++) sum += cart_[i] * price(i);
            // top bar: purse, stomach, thirst, day
            float ty = sy + 58;
            plain(Icon::Coin, sx + 74, ty, 46, ink), digits(shownMoney, sx + 112, ty, 40, ink, 0, 1);
            auto bar = [&](Icon i, float x, float val, vec4 c) {
                plain(i, x, ty, 42, ink);
                quad(v, 1, x + 34, ty - 9, 180, 18, {0.76f, 0.77f, 0.80f, up}, {9, 0, 0, 0});
                quad(v, 1, x + 34, ty - 9, std::max(18.f, 180 * val), 18, fade(c, up), {9, 0, 0, 0});
            };
            bar(Icon::Food, sx + 480, food / 100, food < 41 ? RED : vec4{0.86f, 0.45f, 0.10f, 1}), bar(Icon::Drink, sx + 780, drink / 100, drink < 31 ? RED : vec4{0.13f, 0.47f, 0.85f, 1});
            plain(Icon::Rubber, sx + 1080, ty, 42, ink), digits(homeCount(), sx + 1112, ty, 32, ink, 0, 0);
            float hw = digits(HOUSE_CAP[house], sx + 1112 + 74, ty, 32, fade(ink, 0.55f), 0, 0);
            (void)hw;
            quad(v, 0, sx + 1112 + 34, ty - 24, 48, 48, fade(ink, 0.55f), {0, 0, 0, 0}, uiTex_, cell(int(Icon::Slash)));
            // goods
            const float gap = 22, cw = (sw - 100 - gap * 5) / 6, ch = 470, gy = sy + 122;
            for (int i = 0; i < ITEMS; i++) {
                float x = sx + 50 + float(i) * (cw + gap);
                bool gone = (i == I_FEEDER && feeder) || (i == I_HOUSE && house >= 3);
                quad(v, 1, x, gy, cw, ch, {1, 1, 1, up}, {26, 0, 0, 0});
                picture(v, i, x + cw * 0.10f, gy + 14, cw * 0.80f, up * (gone ? 0.25f : 1.f));
                if (gone) { plain(Icon::Check, x + cw / 2, gy + ch - 120, 60, {0.25f, 0.62f, 0.30f, up}); continue; }
                digits(price(i), x + cw / 2, gy + cw * 0.80f + 46, 36, ink, 1, 1);
                if (i == I_HOUSE) plain(Icon::Rubber, x + cw - 58, gy + 40, 26, fade(ink, 0.6f)), digits(HOUSE_CAP[std::min(house + 1, 3)], x + cw - 40, gy + 40, 24, fade(ink, 0.7f), 0, 0);
                // minus, count, plus
                float by = gy + ch - 58, bs = 74;
                bool can = sum + price(i) <= money && !((i == I_HOUSE || i == I_FEEDER) && cart_[i]) && !(i == I_ERASER && homeCount() + cart_[i] >= HOUSE_CAP[std::min(3, house + cart_[I_HOUSE])]);
                quad(v, 1, x + 16, by - bs / 2, bs, bs, {0.90f, 0.91f, 0.93f, up * (cart_[i] ? 1.f : 0.45f)}, {bs / 2, 0, 0, 0}), plain(Icon::Minus, x + 16 + bs / 2, by, 30, fade(ink, cart_[i] ? 1 : 0.35f));
                quad(v, 1, x + cw - 16 - bs, by - bs / 2, bs, bs, {0.96f, 0.63f, 0.14f, up * (can ? 1.f : 0.3f)}, {bs / 2, 0, 0, 0}), plain(Icon::Plus, x + cw - 16 - bs / 2, by, 30, fade(ink, can ? 1 : 0.35f));
                digits(cart_[i], x + cw / 2, by, 38, fade(ink, cart_[i] ? 1 : 0.35f), 1, 0);
                if (can) regions_.push_back({B_PLUS + i, x + cw - 16 - bs, by - bs / 2, bs, bs});
                if (cart_[i]) regions_.push_back({B_MINUS + i, x + 16, by - bs / 2, bs, bs});
            }
            // the till
            float cy = sy + sh - 118;
            bool ok = sum > 0 && sum <= money;
            quad(v, 1, sx + sw / 2 - 290, cy - 62, 580, 124, {0.96f, 0.63f, 0.14f, up * (ok ? 1.f : 0.30f)}, {62, 0, 0, 0});
            plain(Icon::Cart, sx + sw / 2 - 190, cy, 62, fade(ink, ok ? 1 : 0.5f)), digits(sum, sx + sw / 2 + 60, cy, 58, fade(ink, ok ? 1 : 0.5f), 1, 1);
            if (ok) regions_.push_back({B_BUY, sx + sw / 2 - 290, cy - 62, 580, 124});
            // eat and drink what is in the bag
            auto bag = [&](int id, Icon i, int n, float x) {
                if (!n) return;
                quad(v, 1, x - 56, cy - 56, 112, 112, {1, 1, 1, up}, {56, 0, 0, 0}), plain(i, x, cy, 56, ink), digits(n, x + 60, cy - 42, 28, ink, 0, 16);
                regions_.push_back({id, x - 56, cy - 56, 112, 112});
            };
            bag(B_EAT, Icon::Food, noodles, sx + 130), bag(B_SIP, Icon::Drink, drinks, sx + 320);
            quad(v, 1, sx + sw - 200, cy - 62, 124, 124, {0.12f, 0.13f, 0.16f, up}, {62, 0, 0, 0}), plain(Icon::House, sx + sw - 138, cy, 60, {0.95f, 0.95f, 0.95f, up});
            regions_.push_back({B_NEXT, sx + sw - 200, cy - 62, 124, 124});
            return;
        }
        case Phase::Hospital: {
            quad(v, 1, 0, 0, W, H, {0.01f, 0.012f, 0.014f, 0.97f}, {0, 0, 0, 0});
            float a = up * smooth(0.2f, 1, phaseT_);
            icon(v, Icon::Medic, W / 2, H * 0.40f, 190, fade(PAPER_, a));
            number(v, -long(HOSPITAL), W / 2, H * 0.60f, 64, fade(RED, a), 1, 1);
            if (phaseT_ > 1.5f) button(v, B_NEXT, Icon::Sun, W / 2, H * 0.80f, 118, false, up);
            return;
        }
        default: break;
    }

    // ---- purse, top left
    float x = 58, y = 62;
    icon(v, Icon::Coin, x + 10, y, 40, fade(DIM, up));
    float w = number(v, shownMoney, x + 44, y, 36, fade(PAPER_, up), 0, 1);
    if (coinT_ > 0) number(v, coin_, x + 44 + w + 26, y + 0 - 10 * smooth(2.6f, 1.2f, coinT_), 32, fade(coin_ > 0 ? GREEN : RED, up * smooth(0, 0.7f, coinT_)), 0, coin_ > 0 ? 3 : 1);
    icon(v, Icon::Food, x + 2, y + 60, 26, fade(food < 41 ? RED : DIM, up)), quad(v, 1, x + 24, y + 56, 92, 7, {0, 0, 0, 0.45f * up}, {3.5f, 0, 0, 0}), quad(v, 1, x + 24, y + 56, 92 * food / 100, 7, fade(food < 41 ? RED : PAPER_, 0.9f * up), {3.5f, 0, 0, 0});
    icon(v, Icon::Drink, x + 146, y + 60, 26, fade(drink < 31 ? RED : DIM, up)), quad(v, 1, x + 168, y + 56, 92, 7, {0, 0, 0, 0.45f * up}, {3.5f, 0, 0, 0}), quad(v, 1, x + 168, y + 56, 92 * drink / 100, 7, fade(drink < 31 ? RED : PAPER_, 0.9f * up), {3.5f, 0, 0, 0});
    button(v, B_PAUSE, Icon::Pause, W - 74, 66, 72, false, 0.7f * up);

    if (phase == Phase::Work) {
        // ---- the day's boxes: five to do, ten more allowed
        float bx = W / 2 - 7 * 34;
        for (int i = 0; i < MAX_BOXES; i++) {
            bool done = i < tally.boxes, must = i < MIN_BOXES;
            float s = must ? 22 : 15;
            quad(v, 1, bx + float(i) * 34 - s / 2 + (must ? 0 : 12), 40 - s / 2, s, s, done ? fade(AMBER, up) : vec4{0, 0, 0, 0.5f * up}, {4, 0, 0, 0});
            if (!done) quad(v, 1, bx + float(i) * 34 - s / 2 + (must ? 0 : 12), 40 - s / 2, s, s, fade(PAPER_, (must ? 0.7f : 0.35f) * up), {4, 2, 0, 0});
        }
        bool pitView = view == View::Pit;
        // tools on the left, places on the right: where the thumbs are
        button(v, B_SCISSORS, Icon::Scissors, M + 8, H - 330, B, tool == T_SCISSORS, up);
        button(v, B_CLOTH, Icon::Cloth, M + 8, H - 206, B, tool == T_CLOTH, up);
        button(v, B_INSPECT, Icon::Lens, W - M - 8, H - 454, B, view == View::Inspect, up);
        button(v, B_PACK, Icon::Carton, W - M - 8, H - 330, B, view == View::Pack, up);
        button(v, B_BELOW, Icon::Pit, W - M - 8, H - 206, B, pitView, up);
        int inside = packed(), tray = trayCount();
        if (inside || tray) tag(v, inside, W - M - 84, H - 330, 28, fade(inside >= BOX_SIZE ? AMBER : PAPER_, up), 2);
        tag(v, long(pit.actors.size()), W - M - 84, H - 206, 28, fade(int(pit.actors.size()) >= PIT_CAP ? RED : DIM, up), 2);
        if (!pitView) {
            // the pocket: three bulges
            bool target = held.kind == 1 && finger(held.finger) && buttonAt(finger(held.finger)->p) == B_POCKET;
            button(v, B_POCKET, Icon::Pocket, M + 8, H - 82, B, target, up);
            for (int i = 0; i < POCKET_MAX; i++) quad(v, 1, M + 76 + float(i) * 24, H - 88, 14, 14, i < int(pocket.size()) ? fade(AMBER, up) : vec4{0.8f, 0.8f, 0.8f, 0.25f * up}, {7, 0, 0, 0});
        }
        if (tally.boxes >= MIN_BOXES && !pitView) {
            float pulse = tally.boxes >= MAX_BOXES ? 0.75f + 0.25f * std::sin(phaseT_ * 5) : 1;
            button(v, B_FINISH, Icon::Exit, W - M - 8, H - 82, B, tally.boxes >= MAX_BOXES, up * pulse);
        }
        // whose eyes are on the inspector
        if (!pitView && (suspicion > 0.35f || bossT_ > 0 || scoldT_ > 0)) {
            float a = up * std::max(sat((suspicion - 0.35f) * 2), bossT_ > 4 && bossT_ < 13 ? 1.f : 0.f);
            icon(v, bossT_ > 4 && bossT_ < 13 ? Icon::Eye : Icon::Camera, W - 160, 66, 46, fade(suspicion > 0.75f ? RED : AMBER, a));
        }
        if (scoldT_ > 0) {
            // the stamp comes down on the wage slip
            float k = smooth(3.2f, 2.95f, scoldT_), a = smooth(0, 0.6f, scoldT_), s = lerp(620, 300, k);
            quad(v, 1, 0, 0, W, H, {0.25f, 0, 0, 0.20f * a}, {0, 0, 0, 0});
            icon(v, scold_ == 2 ? Icon::Pocket : Icon::Eye, W / 2, H * 0.40f, s * 0.8f, fade(RED, a * k), -0.12f);
            icon(v, Icon::Cross, W / 2, H * 0.40f, s, fade(RED, a * k), -0.12f);
            number(v, -long(scold_ == 2 ? FINE_THEFT : FINE_CRUELTY), W / 2, H * 0.62f, 78, fade(RED, a * k), 1, 1);
        }
        // ---- test results beside the one in question
        if (shown_) {
            Actor* a = stage().find(shown_);
            vec2 at;
            if (a && project(stage().boxOf(*a).c, at)) {
                float z = dot(stage().boxOf(*a).c - cam.pos, cam.fwd), half = 0.018f / (z * 2 * cam.tanX / aspect());
                float side = at.x > aspect() * 0.66f ? -1.f : 1.f;
                vec2 c{at.x + side * (half + (side < 0 ? 0.125f : 0.065f)), clampf(at.y - 0.13f, 0.14f, 0.62f)};
                results(v, *a, c, up * sat(held.kind == 1 ? 1.f : shownT_ * 2));
            }
        }
        if (held.kind == 1 && held.zone == Z_CHUTE && factory.phys.statics[size_t(chuteLid_)].on) icon(v, Icon::Lock, held.kind ? finger(held.finger) ? finger(held.finger)->p.x * 1080 : W / 2 : W / 2, H * 0.55f, 70, fade(RED, up));
    } else {
        // ---- at home
        button(v, B_SHOP, Icon::Phone, W - M - 8, H - 330, B, false, up);
        button(v, B_SLEEP, Icon::Moon, W - M - 8, H - 82, B, false, up);
        button(v, B_DESK, view == View::Desk ? Icon::Tank : Icon::Jar, W - M - 8, H - 206, B, false, up);
        button(v, B_KNIFE, Icon::Knife, M + 8, H - 330, B, tool == T_KNIFE, up);
        button(v, B_CLOTH, Icon::Cloth, M + 8, H - 206, B, tool == T_CLOTH, up);
        // supplies along the lower edge: drag them to where they are wanted, or tap to consume
        float sx = M + 150, sy = H - 82;
        auto supply = [&](int id, Icon i, bool there, long n, vec4 c) {
            if (!there) return;
            button(v, id, i, sx, sy, B, false, up);
            tag(v, n, sx + 62, sy - 40, 24, fade(c, up), 0);
            sx += 176;
        };
        supply(B_JAR_WHITE, Icon::Jar, jarWhite >= 0.5f, lround(jarWhite), PAPER_);
        supply(B_JAR_BLACK, Icon::Jar, jarBlack >= 0.5f, lround(jarBlack), {0.62f, 0.62f, 0.64f, 1});
        supply(B_COATS, Icon::Coat, !coats.empty(), long(coats.size()), PAPER_);
        supply(B_EAT, Icon::Food, noodles > 0, noodles, PAPER_);
        supply(B_SIP, Icon::Drink, drinks > 0, drinks, PAPER_);
        icon(v, Icon::Rubber, W / 2 - 46, 46, 34, fade(DIM, up)), number(v, homeCount(), W / 2 - 18, 46, 30, fade(homeCount() > HOUSE_CAP[house] ? RED : PAPER_, up), 0);
        if (feeder) icon(v, Icon::Feeder, W / 2 + 74, 46, 34, fade(DIM, up)), number(v, lround(feederWhite + feederBlack), W / 2 + 102, 46, 30, fade(feederWhite + feederBlack < 20 ? RED : PAPER_, up), 0);
    }
    if (GESTURE_HINTS) hints(v, dt);
}

// A ghost of a finger shows a gesture once, until it has been made.
void Game::hints(SceneView& v, float dt) {
    enum { H_TABLE = 1, H_COAT = 2, H_THROW = 4, H_TRAY = 8, H_PACK = 16, H_CLOSE = 32, H_TAPE = 64, H_CHUTE = 128, H_LOOK = 256, H_RAM = 512 };
    auto know = [&](uint32_t b) { taught |= b; };
    if (onTable_) know(H_TABLE);
    if (held.mode == Held::Coat && held.gap > held.gap0 + 0.05f) know(H_COAT);
    for (auto& a : factory.actors) if (a->thrown > 0) know(H_THROW);
    if (trayCount()) know(H_TRAY);
    if (packed()) know(H_PACK | H_LOOK);
    if (carton.shut) know(H_CLOSE);
    if (carton.tape > 0.9f) know(H_TAPE);
    if (int(pit.actors.size()) > 9) know(H_CHUTE);
    if (ram_ < 0.5f) know(H_RAM);
    if (phase != Phase::Work || paused || !settled() || (view == View::Pit && (taught & H_RAM || !inPress_)) || idle_ < 2.2f) { hintT_ = 0; return; }
    hintT_ += dt;
    vec2 a{}, b{};
    bool two = false, ok = false;
    auto at = [&](vec3 w, vec2& p) { return project(w, p); };
    const Actor* first = nullptr;
    for (auto& k : factory.actors) if (k->place == AT_BELT && (!first || factory.foot(*k).x > factory.foot(*first).x)) first = k.get();
    if (view == View::Pit) ok = at(PRESS + vec3{0.03f, 0.22f, 0}, a), b = a;
    else if (view == View::Inspect) {
        if (!(taught & H_TABLE) && first) ok = at(factory.foot(*first) + vec3{0, 0.03f, 0}, a) && at({0, 0.055f, 0.01f}, b);
        else if (!(taught & H_THROW) && onTable_) ok = at({0, 0.06f, 0}, a), b = {a.x + 0.05f, a.y - 0.45f};
        else if (!(taught & H_COAT) && onTable_) two = ok = at({0, 0.07f, 0}, a), b = {a.x, a.y + 0.02f};
        else if (!(taught & H_TRAY) && onTable_) ok = at({0, 0.055f, 0}, a) && at(TRAY + vec3{0, 0.03f, 0}, b);
        else if (!(taught & H_PACK) && trayCount() >= BOX_SIZE) ok = true, a = {aspect() * 0.80f, 0.35f}, b = {aspect() * 0.55f, 0.35f};
    } else {
        if (!(taught & H_PACK) && trayCount()) ok = at(TRAY + vec3{0, 0.03f, 0}, a) && at(STAND_AT + STAND * vec3{-0.02f, 0.02f, 0.03f}, b);
        else if (!(taught & H_CLOSE) && packed() >= BOX_SIZE) ok = at(STAND_AT + STAND * vec3{0, 0.03f, -0.09f}, a) && at(STAND_AT + STAND * vec3{0, 0.03f, 0.05f}, b);
        else if (!(taught & H_TAPE) && carton.shut) ok = at(STAND_AT + STAND * vec3{-0.08f, 0.03f, 0}, a) && at(STAND_AT + STAND * vec3{0.08f, 0.03f, 0}, b);
    }
    if (!ok) { hintT_ = 0; return; }
    float t = std::fmod(hintT_, 2.4f), k = smooth(0.25f, 1.5f, t), al = 0.75f * smooth(0, 0.25f, t) * smooth(2.1f, 1.6f, t);
    const float S = 118;
    if (two) {
        for (int i = 0; i < 2; i++) {
            float x = (a.x + (i ? 1.f : -1.f) * (0.03f + 0.10f * k)) * 1080, y = a.y * 1080;
            quad(v, 1, x - 26, y - 26, 52, 52, fade(PAPER_, 0.35f * al), {26, 0, 0, 0}), icon(v, Icon::Finger, x + 8, y + 52, S, fade(PAPER_, al));
        }
        return;
    }
    vec2 p = lerp(a, b, k);
    quad(v, 1, p.x * 1080 - 26, p.y * 1080 - 26, 52, 52, fade(PAPER_, 0.35f * al), {26, 0, 0, 0});
    icon(v, Icon::Finger, p.x * 1080 + 8, p.y * 1080 + 52, S, fade(PAPER_, al));
}

// ---------------------------------------------------------------------------------------- things on the bench
static mat4 place(vec3 p, const mat3& r, vec3 k = {1, 1, 1}) {
    mat4 m;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) m.at(i, c) = r.c[c][i] * k[c];
    m.at(0, 3) = p.x, m.at(1, 3) = p.y, m.at(2, 3) = p.z;
    return m;
}
void Game::drawFactory(SceneView& v) {
    auto box = [&](vec3 at, const mat3& r, float lid, float tape, float label, float bulge, vec2 bp, float dirt) {
        int self = int(v.extraBoxes.size());
        PropDraw& body_ = prop(v, M_CARTON, place(at, r));
        body_.par.y = dirt, body_.skipBox = self;
        float a = lerp(-0.42f, PI, smooth(0, 1, lid));
        mat3 lr = toMat(fromMat(r) * axisAngle({1, 0, 0}, a));
        PropDraw& l = prop(v, M_LID, place(at + r * vec3{0, 0.0247f, -0.078f}, lr));
        l.par.y = dirt, l.skipBox = self;
        if (bulge != 0) l.kind = 2, l.ext = {-bp.x, 0, -0.078f - bp.y, -0.0085f * bulge};
        if (tape > 0.001f) {
            PropDraw& t = prop(v, M_TAPE, place(at + r * vec3{-0.0905f, 0.0258f, 0.004f}, {{r.c[0] * (0.181f * tape), r.c[1], r.c[2] * 0.040f}}));
            t.par.z = tape * 0.181f, t.kind = 4;
        }
        if (label > 0.35f) {
            float k = smooth(0.35f, 0.55f, label);
            prop(v, M_LABEL, place(at + r * vec3{0.045f, 0.0262f + 0.05f * (1 - k), 0.045f}, toMat(fromMat(r) * axisAngle({0, 1, 0}, -0.06f))));
        }
        BoxGpu g;
        g.c = at + r.c[1] * 0.0125f, g.ax = r.c[0], g.ay = r.c[1], g.az = r.c[2], g.hx = 0.09f, g.hy = lid > 0.9f ? 0.0127f : 0.004f, g.hz = 0.078f;
        if (lid <= 0.9f) g.c = at + r.c[1] * 0.004f;
        v.extraBoxes.push_back(g);
    };
    float dirt = 0.05f + 0.3f * factory.age;
    float in = 1 - smooth(0, 1, carton.arrive);
    box(STAND_AT + STAND.c[1] * (0.10f * in) + vec3{0.30f, 0.05f, 0.05f} * in, STAND, carton.lid, carton.tape, carton.sealed ? carton.label + 0.35f : 0, 0, {}, dirt);
    for (const Parcel& p : parcels) {
        vec3 at;
        mat3 r;
        parcelPose(p, at, r);
        float s = p.shake;
        if (s > 0.02f) {
            float T = v.time * 38;
            at += vec3{noise1(T, 31), 0.6f * std::fabs(noise1(T, 32)), noise1(T, 33)} * (0.0032f * s);
            r = toMat(fromMat(r) * fromRotVec(vec3{noise1(T, 34), noise1(T, 35), noise1(T, 36)} * (0.035f * s)));
        }
        if (p.s > 1.85f) continue;
        box(at, r, 1, 1, 1, p.bulge * (1.2f - 0.4f * p.whole), p.at, dirt);
    }
    // the flap over a shaft that is full
    if (factory.phys.statics[size_t(chuteLid_)].on) {
        PropDraw& d = prop(v, M_SLAB, trs({CHUTE.x, 0.0135f, CHUTE.z}, {}, {0.122f, 0.003f, 0.114f}));
        d.tint = {0.20f, 0.20f, 0.21f, 0}, d.par.y = 0.4f;
    }
    // the eye under the ceiling
    const vec3 cp{-0.262f, 0.198f, -0.50f};
    quat q = axisAngle({0, 1, 0}, camYaw_) * axisAngle({1, 0, 0}, 0.26f);
    prop(v, M_CAMERA, trs(cp, q)), prop(v, M_CAMARM, trs(cp, axisAngle({0, 1, 0}, 0.1f)));
    prop(v, M_LED, trs(cp, q)).tint = {1, 0.04f, 0.02f, std::fmod(v.time, 1.6f) < 0.8f ? 1.6f : 0.25f};
}
void Game::drawPit(SceneView& v) {
    float soiled = pit.fluids.patches[0].bloody();
    PropDraw& r = prop(v, M_RAM, trs(PRESS + vec3{0, ram_ * 0.326f, 0}, {}));
    r.par = {sat(0.25f + soiled + 0.5f * float(tally.recycled > 0)), 0.55f + 0.3f * pit.age, 0, 0};
    PropDraw& c = prop(v, M_CAGE, trs(LIFT + vec3{0, lift_ * 0.40f, 0}, {}));
    c.par = {0.08f, 0.45f + 0.35f * pit.age, 0, 0};
    auto lamp = [&](vec3 at, vec4 col) {
        // the little glass eye of the camera, much enlarged
        prop(v, M_LED, trs(at - vec3{0.0108f, 0.0080f, 0.0290f} * 3.2f, {}, {3.2f, 3.2f, 3.2f})).tint = col;
    };
    lamp({LIFT.x - 0.092f, 0.205f, LIFT.z + 0.066f}, green_ > 0 ? vec4{0.10f, 1, 0.25f, 3.2f * sat(green_)} : red_ > 0 ? vec4{1, 0.05f, 0.02f, 3.0f * sat(red_ * 2)} : vec4{0.2f, 0.2f, 0.18f, 0.05f});
    BoxGpu g;
    g.c = PRESS + vec3{0, ram_ * 0.326f + 0.02f, 0}, g.hx = 0.07f, g.hy = 0.02f, g.hz = 0.06f, g.pad = ram_ * 0.326f;
    v.extraBoxes.push_back(g);
}
void Game::drawTools(SceneView& v) {
    if (!toolOn_ || paused) {
        // held items from the shop
    } else if (tool == T_SCISSORS) {
        // blades point the way they are going, handles toward the hand
        vec3 dir = normalize(cam.right * toolDir_.x - cam.up * toolDir_.y), n = normalize(toolN_);
        dir = normalize(dir - n * dot(dir, n) + n * -0.25f);
        vec3 x = normalize(cross(dir, n)), z = cross(x, dir);
        mat3 m{{x, dir, z}};
        vec3 at = toolAt_ - dir * 0.045f + n * 0.004f;
        quat q = fromMat(m);
        for (int k = 0; k < 2; k++) prop(v, k ? M_SCISSOR_B : M_SCISSOR_A, trs(at, q * axisAngle({0, 0, 1}, (k ? -1.f : 1.f) * jaw_ * 0.5f))).par = {clampf(0.2f + stage().fluids.patches[0].bloody() * 2, 0, 0.7f), 0, 0, 0};
    } else if (tool == T_CLOTH) {
        vec3 n = toolN_, side = std::fabs(n.y) > 0.7f ? vec3{1, 0, 0} : cam.right;
        vec3 z = normalize(cross(side, n));
        vec3 mv = hand_.v * -0.010f;
        clothLag_ = lerp(clothLag_, mv, 0.25f);
        PropDraw& p = prop(v, M_CLOTH, place(toolAt_ + n * 0.0015f, {{side, n, z}}));
        p.kind = 1, p.ext = {dot(clothLag_, side), dot(clothLag_, n), dot(clothLag_, z), 0};
        p.par = {sat(clothBlood_ * 0.12f), sat(0.15f + clothDirt_), 0.6f, 0};
    } else if (tool == T_KNIFE) {
        vec3 dir = normalize(cam.right * toolDir_.x - cam.up * toolDir_.y), n = normalize(toolN_);
        vec3 up = normalize(n * 0.55f - dir * 0.8f), x = normalize(cross(up, dir));
        prop(v, M_KNIFE_, place(toolAt_, {{x, up, cross(x, up)}})).par.x = cutId_ ? 0.4f : 0.05f;
    }
    // ---- what the fingers hold besides erasers
    if (held.kind == 5 || held.kind == 6) {
        prop(v, M_HEAP, trs(held.at - vec3{0, 0.004f, 0}, {}, {0.013f, 0.012f, 0.013f})).par.z = held.kind == 6 ? 0.92f : 0.f;
    } else if (held.kind == 7) prop(v, M_NOODLE, trs(held.at, axisAngle({0, 1, 0}, 0.4f), {0.8f, 0.8f, 0.8f}));
    else if (held.kind == 9) {
        EraserDraw d;
        for (auto& c : d.g.cut) c = {0, 1, 0, 1000};
        mat3 r = toMat(held.q);
        vec3 t = held.at - r.c[1] * 0.0215f;
        d.g.tint = {1, 1, 1, 0}, d.g.flags = 8, d.g.seed = 0.3f, d.g.sleeve = {0, 0.15f, 0, float(held.pattern)};
        d.g.r0 = r.c[0], d.g.r1 = r.c[1], d.g.r2 = r.c[2], d.g.tx = t.x, d.g.ty = t.y, d.g.tz = t.z;
        d.showBody = d.showFace = false, d.showSleeve = true;
        d.box.c = held.at, d.box.ax = r.c[0], d.box.ay = r.c[1], d.box.az = r.c[2], d.box.hx = 0.0155f, d.box.hy = 0.0205f, d.box.hz = 0.0085f;
        v.erasers.push_back(d);
    } else if (held.kind == 8) {
        for (int i = 0; i < 5; i++) v.strands.push_back({held.at + vec3{0, -0.004f * float(i), 0}, 0.0022f, held.at + vec3{0, -0.004f * float(i) - 0.005f, 0}, 0.0016f, 1, float(i) * 0.2f});
    }
}
// Flies and heaps.
void Game::drawSwarm(SceneView& v, Stage& s) {
    for (const Fly& f : s.flies) {
        vec3 k{f.size, f.size, f.size};
        mat4 m = trs(f.p, f.q, k);
        prop(v, M_FLY, m);
        for (int i = 0; i < 2; i++) {
            float side = i ? -1.f : 1.f;
            PropDraw& w = prop(v, M_WING, trs(f.p + rotate(f.q, vec3{side * 0.0011f, 0.0030f, 0.0004f} * f.size), f.q, k));
            if (i) for (int c = 0; c < 3; c++) w.m.at(c, 0) = -w.m.at(c, 0);
            w.clear = true, w.par.w = 1, w.kind = 3, w.ext = {f.wing > 0 ? 0.9f : 0.15f, f.wing, 0, 0}, w.seed = f.size * 7 + float(i);
        }
    }
    for (const Crumbs& c : s.crumbs) {
        if (c.food == 1) { prop(v, M_NOODLE, trs(c.p + vec3{0, 0.0004f, 0}, axisAngle({0, 1, 0}, c.p.x * 40), vec3{1, 1, 1} * clampf(0.5f + c.ml * 0.2f, 0.4f, 1.1f))); continue; }
        if (c.food == 2 || c.ml < 0.03f) continue;
        float r = 0.0085f * std::cbrt(std::min(c.ml, 14.f));
        PropDraw& p = prop(v, M_HEAP, trs(c.p + vec3{0, 0.0002f, 0}, axisAngle({0, 1, 0}, c.p.z * 90), {r, r * 0.8f, r}));
        p.par.z = c.black ? 0.92f : 0, p.seed = c.p.x * 13;
    }
}
