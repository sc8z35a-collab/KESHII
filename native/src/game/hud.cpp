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
void Game::button(SceneView& v, int id, Icon i, float cx, float cy, float size, bool on, float alpha, float rot) {
    bool down = false;
    for (const Touch& t : touches) down |= t.role == Touch::Button && t.button == id;
    float s = size * (down ? 0.92f : 1);
    quad(v, 1, cx - s / 2, cy - s / 2, s, s, on ? fade(AMBER, 0.92f * alpha) : vec4{0.02f, 0.02f, 0.02f, 0.42f * alpha}, {s / 2, 0, 0, 0});
    if (!on) quad(v, 1, cx - s / 2, cy - s / 2, s, s, fade(PAPER_, 0.20f * alpha), {s / 2, 1.6f, 0, 0});
    icon(v, i, cx, cy, s * 0.50f, on ? fade({0.10f, 0.07f, 0.02f, 1}, alpha) : fade(PAPER_, alpha), rot);
    regions_.push_back({id, cx - size / 2, cy - size / 2, size, size});
}
void Game::picture(SceneView& v, int item, float x, float y, float size, float alpha) {
    if (item >= I_PUTTY) {                                 // drawn, not photographed
        const vec4 ink{0.10f, 0.11f, 0.14f, alpha};
        static const Icon WHAT[] = {Icon::Putty, Icon::Lead, Icon::Bale, Icon::Mikan, Icon::Pod, Icon::Heater, Icon::Broom, Icon::Soap, Icon::Gps};
        const vec4 col = item == I_BALE ? vec4{0.62f, 0.44f, 0.12f, alpha} : item == I_MIKAN ? vec4{0.88f, 0.40f, 0.02f, alpha} : item == I_HEATER ? vec4{0.70f, 0.10f, 0.04f, alpha} : item == I_SOAP || item == I_MOP ? vec4{0.10f, 0.42f, 0.72f, alpha} : ink;
        quad(v, 0, x, y, size, size, col, {0, 0, 0, 0}, uiTex_, cell(int(WHAT[item - I_PUTTY])));
        return;
    }
    // the order of tools/pack_shop.py
    const int CELL[I_PUTTY] = {0, 1, 2, 3, 4 + std::min(house, 2), 7, 8, 9, 10, 11, 12, 13};
    const float cx = float(CELL[item] % 4) / 4, cy = float(CELL[item] / 4) / 4;
    quad(v, 3, x, y, size, size, {1, 1, 1, alpha}, {0, 0, 0, 0}, shopTex_, {cx, cy, cx + 0.25f, cy + 0.25f});
}

// ------------------------------------------------------------------------------------------------- the screen
// What the tests have shown about the one that matters right now.
void Game::results(SceneView& v, const Actor& a, vec2 at, float alpha) {
    const Eraser& e = a.e;
    float x = at.x * 1080, y = at.y * 1080, s = 74;
    auto tone = [&](float q) { return q > 0.62f ? GREEN : q > 0.34f ? AMBER : RED; };
    int n = 0;
    // what today's customer insists on counts for more than all the rest: good enough, or not
    const int wish = factory.find(e.id) ? int(career.wish) : int(W_ANY);
    auto put = [&](Icon i, float val, bool known, float live, int asks) {
        if (!known && live <= 0) return;
        float cy = y + float(n++) * (s + 16);
        const bool matters = known && wish == asks, good = val >= bar(wish) - 0.01f;
        ringed(v, i, x, cy, s, known ? val : live, !known ? DIM : matters ? (good ? GREEN : RED) : tone(val), alpha);
        if (matters) icon(v, good ? Icon::Check : Icon::Cross, x - s * 0.62f, cy, 30, fade(good ? GREEN : RED, alpha));
        if (known) tag(v, lround(val * 100), x + s * 0.80f, cy, 25, fade(PAPER_, alpha), 0);
    };
    bool here = onTable_ == e.id;
    put(Icon::Shape, e.seenShape, e.seenShape >= 0, here && e.seenShape < 0 ? spun_ : 0, W_SHAPE);
    put(Icon::Tough, e.seenTough, e.seenTough >= 0, 0, W_TOUGH);
    bool pulling = held.id == e.id && (held.mode == Held::Pull || held.mode == Held::Arm) && held.force > 1;
    if (pulling && e.seenPull < 0) {
        float cy = y + float(n++) * (s + 16);
        ringed(v, Icon::Pull, x, cy, s, held.force / PULL_PASS_N, held.force >= PULL_PASS_N ? GREEN : AMBER, alpha);
    } else put(Icon::Pull, e.seenPull, e.seenPull >= 0, 0, W_PULL);
    if (e.breed) {                                         // not like the others: the firm wants it gone
        const float cy = y + float(n++) * (s + 16);
        icon(v, Icon::Pit, x, cy, s * 0.8f, fade(RED, alpha));
    }
    if (e.damage() > 0.01f) {
        float cy = y + float(n++) * (s + 16);
        ringed(v, Icon::Loss, x, cy, s, e.damage() / DAMAGE_OK, e.damage() > DAMAGE_OK ? RED : AMBER, alpha);
        tag(v, lround(e.damage() * 100), x + s * 0.80f, cy, 25, fade(e.damage() > DAMAGE_OK ? RED : PAPER_, alpha), 0, 8);
        if (wish == W_WHOLE) { const bool good = worth(e, wish) >= bar(wish); icon(v, good ? Icon::Check : Icon::Cross, x - s * 0.62f, cy, 30, fade(good ? GREEN : RED, alpha)); }
    }
    if (wish == W_CLEAN) put(Icon::Drop, worth(e, wish), true, 0, W_CLEAN);
    if (wish == W_COAT) put(Icon::Coat, worth(e, wish), true, 0, W_COAT);
}

// How far they have come with each other: seven steps, and how much of the next one is done.
static vec4 warmth(float t) {                              // red: it hates him; white: a stranger; rose, then gold: they are close
    const vec4 A[5] = {{0.95f, 0.16f, 0.12f, 1}, {0.93f, 0.92f, 0.90f, 1}, {1.00f, 0.66f, 0.70f, 1}, {1.00f, 0.42f, 0.52f, 1}, {1.00f, 0.72f, 0.22f, 1}};
    const float x = t < 0 ? 1 + std::max(t, -1.f) : 1 + 3 * std::min(t, 1.f);
    const int k = std::min(int(x), 3);
    const float f = x - float(k);
    return {lerp(A[k].x, A[k + 1].x, f), lerp(A[k].y, A[k + 1].y, f), lerp(A[k].z, A[k + 1].z, f), 1};
}
// What has just moved it: his hand, food, the cloth, a blade ...
static Icon reason(uint8_t why) {
    using namespace mind;
    if (why >= 128) switch (Care(why - 128)) {
        case Care::Feed: return Icon::Food;
        case Care::Dress: return Icon::Coat;
        case Care::Wipe: return Icon::Cloth;
        case Care::Bandage: return Icon::Medic;
        case Care::Free: return Icon::Leave;
        default: return Icon::Finger;
    }
    switch (Stim(why)) {
        case S_CUT: case S_TEAR: return Icon::Scissors;
        case S_KNIFE_CUT: return Icon::Knife;
        case S_SHOT: return Icon::Gun;
        case S_PINNED: return Icon::Board;
        case S_SLEEVE_OFF: return Icon::Coat;
        case S_BURN: return Icon::Heater;
        case S_GIFT: case S_GIFT_TAKEN: return Icon::Mikan;
        case S_WIPED: return Icon::Cloth;
        case S_PRESS_NEAR: return Icon::Pit;
        case S_SWEEP: return Icon::Broom;
        case S_THROWN: return Icon::Drop;
        case S_PROMISE: return Icon::Carton;
        default: return Icon::Finger;
    }
}
// The meter over its head: a heart, how much of a hundred it trusts him, the seven steps from stranger to companion for life; and when
// something has just moved it, by how much, which way and what it was.
void Game::steps(SceneView& v, const Actor& a, vec2 at, float alpha) {
    const mind::Mind& m = a.e.mind;
    const int n = int(m.footing());
    const vec4 c = warmth(m.trust);
    const bool moved = m.handAgo < 3.5f && std::fabs(m.handBy) > 0.004f;
    const float d = 22, r = 13, w = 286, h = 62, x = at.x * 1080, y = at.y * 1080 - 14;
    quad(v, 1, x - w / 2, y - h / 2, w, h, {0.02f, 0.02f, 0.02f, 0.60f * alpha}, {h / 2, 0, 0, 0});
    quad(v, 1, x - 1.5f, y + h / 2, 3, 22, fade(c, 0.7f * alpha), {1.5f, 0, 0, 0});       // whose it is
    icon(v, Icon::Kin, x - w / 2 + 34, y, 44 * (moved ? 1 + 0.12f * std::sin(m.handAgo * 9) * std::exp(-m.handAgo) : 1), fade(c, alpha));
    const float px = x - w / 2 + 74;
    number(v, std::labs(lround(100 * m.trust)), px, y - 10, 32, fade(c, alpha), 0, m.trust < -0.005f ? 12 : 8);
    for (int i = 0; i < 7; i++) {
        const float cx = px + 6 + float(i) * d, s = i == n ? r + 3 : r;
        if (i <= n) quad(v, 1, cx - s / 2, y + 18 - s / 2, s, s, fade(c, alpha), {s / 2, 0, 0, 0});
        else quad(v, 1, cx - s / 2, y + 18 - s / 2, s, s, fade(PAPER_, 0.40f * alpha), {s / 2, 1.6f, 0, 0});
    }
    // how dirty it is about it (that has no upper end), what weighs on it, how hungry it is
    {
        const float yy = y - h / 2 - 27, cw = w / 3;
        quad(v, 1, x - w / 2, yy - 21, w, 42, {0.02f, 0.02f, 0.02f, 0.50f * alpha}, {21, 0, 0, 0});
        const float bads[3] = {sat(m.squalor / 60), sat(m.stress / 60), sat(m.starved())};
        const long num[3] = {lround(m.squalor), lround(m.stress), lround(100 * m.starved())};
        const Icon ic[3] = {Icon::Filth, Icon::Stress, Icon::Hunger};
        for (int i = 0; i < 3; i++) { const vec4 q = lerp(PAPER_, RED, bads[i]); icon(v, ic[i], x - w / 2 + cw * float(i) + 24, yy, 30, fade(q, alpha)), number(v, num[i], x - w / 2 + cw * float(i) + 44, yy, 24, fade(q, alpha), 0); }
    }
    if (moved) {
        const float k = alpha * sat((3.5f - m.handAgo) * 2), ax = x + w / 2 - 26;
        const vec4 q = m.handBy > 0 ? GREEN : RED;
        icon(v, reason(m.handWhy), ax - 40, y, 38, fade(q, k)), icon(v, Icon::Up, ax, y + (m.handBy > 0 ? -1 : 1) * 4 * sat(1 - m.handAgo), 30, fade(q, k), m.handBy > 0 ? 0.f : PI);
    }
}
void Game::hearts(SceneView& v, float alpha) {
    if (!atHome() || held.kind == 1) return;
    int n = 0;
    for (auto& a : home.actors) {
        if (a->e.dead || a->hidden || a->e.id == shown_ || n >= 14) continue;
        const float d = length(home.shoulder(*a) - cam.pos);
        vec2 q;
        if (d > 1.3f || !project(home.restToWorld(*a, {0, 84, 0}), q) || q.x < 0.02f || q.x > aspect() - 0.02f || q.y < 0.03f || q.y > 0.95f) continue;
        const mind::Mind& m = a->e.mind;
        const float x = q.x * 1080, y = q.y * 1080, s = clampf(15 / d, 20, 40), k = alpha * smooth(1.3f, 1.0f, d);
        if (m.handAgo < 3.5f && std::fabs(m.handBy) > 0.004f) { steps(v, *a, q, k); continue; }
        quad(v, 1, x - s * 0.72f, y - s * 0.72f, s * 1.44f, s * 1.44f, {0.02f, 0.02f, 0.02f, 0.42f * k}, {s * 0.72f, 0, 0, 0});
        quad(v, 2, x - s * 0.72f, y - s * 0.72f, s * 1.44f, s * 1.44f, fade(warmth(m.trust), 0.9f * k), {sat(std::fabs(m.trust)), s * 0.11f, 0, 0});
        icon(v, Icon::Kin, x, y + s * 0.03f, s * 0.72f, fade(warmth(m.trust), k)), n++;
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
        quad(v, 1, 0, 0, W, H, {0, 0, 0, gauge.run ? 1.f : 0.62f}, {0, 0, 0, 0});
        button(v, B_RESUME, Icon::Play, W / 2, H / 2, 190);
        button(v, B_SOUND, soundOn ? Icon::Sound : Icon::Mute, W / 2 - 250, H / 2, 124);
        button(v, B_BUZZ, Icon::Shake, W / 2 + 250, H / 2, 124, false, buzzOn ? 1 : 0.4f);
        // how far a finger's way turns his head
        button(v, B_LESS, Icon::Minus, W / 2 - 170, H / 2 + 200, 84, false, sense > 0.21f ? 1 : 0.35f), button(v, B_MORE, Icon::Plus, W / 2 + 170, H / 2 + 200, 84, false, sense < 3.99f ? 1 : 0.35f);
        icon(v, Icon::Finger, W / 2 - 52, H / 2 + 200, 56, PAPER_), number(v, lround(sense * 100), W / 2 - 8, H / 2 + 200, 44, PAPER_, 0, 8);
        // what a picture costs, part by part
        button(v, B_GAUGE, Icon::Trend, W - 130, H - 130, 92, gauge.run > 0);
        if (gauge.whole > 0) {
            static constexpr Icon WHAT[Gauge::N + 1] = {Icon::House, Icon::Rubber, Icon::Eye, Icon::Carton, Icon::Sun, Icon::Shape, Icon::Lantern, Icon::Drop, Icon::Phone};
            float big = 1;
            for (float q : gauge.share) big = std::max(big, q);
            for (int i = 0; i <= Gauge::N; i++) {
                const float y = 150 + 62 * float(i), x = W - 430;
                icon(v, WHAT[i], x, y, 40, PAPER_);
                quad(v, 1, x + 34, y - 9, 190 * gauge.share[i] / big, 18, i && gauge.share[i] < big ? AMBER : RED, {0, 0, 0, 0});
                number(v, lround(gauge.share[i]), x + 240, y, 30, PAPER_, 0, 8);
            }
            number(v, lround(gauge.whole * 10), W - 430, 150 + 62 * 9 + 6, 26, fade(DIM, 0.8f), 0, 0), number(v, lround(gauge.cpu * 10), W - 320, 150 + 62 * 9 + 6, 26, fade(DIM, 0.8f), 0, 0), number(v, lround(gauge.voice * 100), W - 210, 150 + 62 * 9 + 6, 26, fade(DIM, 0.8f), 0, 8);
        }
        // from the first morning again: only when held
        float hold = 0;
        for (const Touch& t : touches) if (t.role == Touch::Button && t.button == B_RESTART) hold = sat(t.t / RESTART_HOLD);
        button(v, B_RESTART, Icon::Turn, W / 2, H - 130, 92, false, 0.5f + 0.5f * hold);
        if (hold > 0) quad(v, 2, W / 2 - 62, H - 192, 124, 124, RED, {hold, 8, 0, 0});
        if (speed.fps > 0) {           // frames a second; the graphics chip, the thinking and the longest frame in tenths of a millisecond; sharpness, heat; memory
            const float n[7] = {speed.fps, speed.gpu * 10, speed.cpu * 10, speed.worst * 10, speed.scale * 100, speed.heat * 100, speed.mb};
            for (int i = 0; i < 7; i++) number(v, lround(n[i]), 60 + 100 * float(i), H - 50, 26, fade(DIM, 0.8f), 0, i == 4 || i == 5 ? 8 : 0);
            // the drawing programs that this phone took only in a simpler version (number, and how much simpler)
            for (int i = 0; i < 16 && speed.low[i]; i++) number(v, speed.low[i], 60 + 100 * float(i), H - 90, 26, fade(RED, 0.8f), 0, 0);
        }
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
            if (tally.extra) rows.push_back({Icon::Add, std::max(0, tally.boxes - MIN_BOXES), long(tally.extra), career.extra ? AMBER : PAPER_});
            if (tally.fineBox) rows.push_back({Icon::Loss, tally.bad, -long(tally.fineBox), RED});
            if (tally.fineCruelty) rows.push_back({Icon::Eye, 0, -long(tally.fineCruelty), RED});
            if (tally.fineTheft) rows.push_back({Icon::Pocket, 0, -long(tally.fineTheft), RED});
            if (tally.fineFilth) rows.push_back({Icon::Drop, 0, -long(tally.fineFilth), RED});
            if (tally.audit) rows.push_back({Icon::Audit, 0, long(tally.audit), tally.audit < 0 ? RED : GREEN});
            if (tally.rent) rows.push_back({Icon::Rent, 0, -long(tally.rent), RED});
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
            {
                // where he stands: a figure that never reaches a hundred, four steps, and a chair behind a lock
                const float cx = std::max(190.f, x0 - 260), cy = H * 0.44f, b = up * smooth(0.3f, 0.9f, t), beat = tally.promoted ? 0.5f + 0.5f * std::sin(phaseT_ * 6) : 0;
                const vec4 c = tally.promoted ? GREEN : AMBER;
                quad(v, 2, cx - 110, cy - 110, 220, 220, fade(PAPER_, 0.14f * b), {1, 12, 0, 0});
                quad(v, 2, cx - 110, cy - 110, 220, 220, fade(c, b), {career.merit / 100 * smooth(0.4f, 1.6f, t), 12, 0, 0});
                if (tally.promoted) quad(v, 2, cx - 128, cy - 128, 256, 256, fade(GREEN, 0.7f * beat * b), {1, 6, 0, 0}), icon(v, Icon::Up, cx + 122, cy - 96, 56, fade(GREEN, b));
                icon(v, Icon::Rank, cx, cy - 40, 62, fade(PAPER_, b)), number(v, long(career.merit), cx, cy + 36, 58, fade(PAPER_, b), 1);
                for (int i = 0; i < 4; i++) {
                    const bool got = i <= career.rank;
                    quad(v, 1, cx - 112 + float(i) * 44, cy + 152, 26, 26, got ? fade(c, b) : fade(PAPER_, 0.12f * b), {13, 0, 0, 0});
                }
                icon(v, Icon::Chair, cx + 92, cy + 165, 46, fade(PAPER_, (career.rank >= 3 ? 0.75f : 0.25f) * b));
                if (career.chair == 2) icon(v, Icon::Lock, cx + 122, cy + 184, 28, fade(RED, b));
            }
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
            int sum = shelfSum();
            auto price = [&](int i) { return i == I_ERASER ? marketPrice() : priceOf(i, house); };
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
            float hw = digits(roomFor(), sx + 1112 + 74, ty, 32, fade(ink, 0.55f), 0, 0);
            (void)hw;
            quad(v, 0, sx + 1112 + 34, ty - 24, 48, 48, fade(ink, 0.55f), {0, 0, 0, 0}, uiTex_, cell(int(Icon::Slash)));
            // how long until the rent is due, and which day it is
            plain(Icon::Rent, sx + sw - 330, ty, 42, ink), digits(MONTH - day % MONTH, sx + sw - 296, ty, 32, MONTH - day % MONTH <= 3 ? vec4{RED.x, RED.y, RED.z, up} : ink, 0, 0);
            plain(Icon::Sun, sx + sw - 190, ty, 42, ink), digits(day, sx + sw - 156, ty, 32, ink, 0, 0);
            if (shelfOpen_) drawShelf(v, sx, sy, sw, sh, up, sum);
            if (replay_) drawNotes(v, sx, sy, sw, sh, up);
            // goods: three shelves of eight
            const float gap = 12, cw = (sw - 60 - gap * 7) / 8, ch = 186, pic = std::min(104.f, cw * 0.52f), bs = 54;
            if (camera && !notes.empty() && !shelfOpen_ && !replay_) {
                // what the small camera saw last night
                const float x = sx + 30 + 7 * (cw + gap), gy = sy + 104 + 2 * (ch + gap);
                quad(v, 1, x, gy, cw, ch, {0.12f, 0.13f, 0.16f, up}, {26, 0, 0, 0});
                plain(Icon::Watch, x + cw / 2, gy + ch * 0.42f, 74, {0.95f, 0.95f, 0.95f, up}), plain(Icon::Moon, x + cw * 0.28f, gy + ch * 0.80f, 34, {0.98f, 0.75f, 0.30f, up}), digits(long(notes.size()), x + cw * 0.60f, gy + ch * 0.80f, 32, {0.95f, 0.95f, 0.95f, up}, 1, 0);
                regions_.push_back({B_REPLAY, x, gy, cw, ch});
            }
            for (int i = 0; i < ITEMS && !shelfOpen_ && !replay_; i++) {
                const float x = sx + 30 + float(i % 8) * (cw + gap), gy = sy + 104 + float(i / 8) * (ch + gap);
                const bool one = i == I_FEEDER || i == I_HOUSE || i == I_COVER || i == I_CAMERA || i == I_ANNEX || i == I_POD || i == I_HEATER || i == I_MOP;
                const bool gone = (i == I_FEEDER && feeder) || (i == I_HOUSE && house >= 3) || (i == I_COVER && drape) || (i == I_CAMERA && camera) || (i == I_ANNEX && annex) || (i == I_POD && pod) || (i == I_HEATER && heater) || (i == I_MOP && mop);
                quad(v, 1, x, gy, cw, ch, {1, 1, 1, up}, {26, 0, 0, 0});
                picture(v, i, x + 6, gy + 8, pic, up * (gone ? 0.25f : 1.f));
                const float rx = x + pic + (cw - pic) * 0.5f;
                if (gone) { plain(Icon::Check, rx, gy + ch * 0.45f, 60, {0.25f, 0.62f, 0.30f, up}); continue; }
                digits(price(i), rx, gy + 38, 30, i == I_ERASER && std::fabs(career.boom) > 0.2f ? (career.boom > 0 ? vec4{0.10f, 0.50f, 0.16f, up} : vec4{0.78f, 0.12f, 0.08f, up}) : ink, 1, 1);
                if (i == I_ERASER) {
                    // up and down with the fashion; the shelf itself is behind this tile
                    if (std::fabs(career.boom) > 0.2f) plain(career.boom > 0 ? Icon::Trend : Icon::Slump, rx, gy + 84, 42, career.boom > 0 ? vec4{0.10f, 0.50f, 0.16f, up} : vec4{0.78f, 0.12f, 0.08f, up});
                    int n = 0;
                    for (bool p : pick_) n += p;
                    const float by = gy + ch - 36;
                    quad(v, 1, x + 16, by - bs / 2, cw - 32, bs, {0.96f, 0.63f, 0.14f, up}, {bs / 2, 0, 0, 0});
                    plain(Icon::Rubber, x + cw / 2 - 34, by, 34, ink), plain(Icon::Right, x + cw / 2 + 34, by, 30, ink);
                    if (n) digits(n, x + cw - 24, gy + 30, 30, ink, 2, 16);
                    regions_.push_back({B_SHELF, x, gy, cw, ch});
                    continue;
                }
                const int pack = i == I_NEEDLES ? NEEDLE_PACK : i == I_PELLETS ? PELLET_PACK : i == I_PUTTY ? PUTTY_PACK : i == I_LEADS ? LEAD_PACK : i == I_MIKAN ? MIKAN_PACK : 0;
                if (pack) digits(pack, rx, gy + 84, 24, fade(ink, 0.6f), 1, 16);
                if (i == I_HOUSE) plain(Icon::Rubber, rx - 24, gy + 84, 26, fade(ink, 0.6f)), digits(HOUSE_CAP[std::min(house + 1, 3)], rx - 4, gy + 84, 24, fade(ink, 0.7f), 0, 0);
                // minus, count, plus
                const float by = gy + ch - 36;
                const bool can = sum + price(i) <= money && !(one && cart_[i]);
                quad(v, 1, x + 16, by - bs / 2, bs, bs, {0.90f, 0.91f, 0.93f, up * (cart_[i] ? 1.f : 0.45f)}, {bs / 2, 0, 0, 0}), plain(Icon::Minus, x + 16 + bs / 2, by, 28, fade(ink, cart_[i] ? 1 : 0.35f));
                quad(v, 1, x + cw - 16 - bs, by - bs / 2, bs, bs, {0.96f, 0.63f, 0.14f, up * (can ? 1.f : 0.3f)}, {bs / 2, 0, 0, 0}), plain(Icon::Plus, x + cw - 16 - bs / 2, by, 28, fade(ink, can ? 1 : 0.35f));
                digits(cart_[i], x + cw / 2, by, 36, fade(ink, cart_[i] ? 1 : 0.35f), 1, 0);
                if (can) regions_.push_back({B_PLUS + i, x + cw - 16 - bs, by - bs / 2, bs, bs});
                if (cart_[i]) regions_.push_back({B_MINUS + i, x + 16, by - bs / 2, bs, bs});
            }
            // the till
            float cy = sy + sh - 86;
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
            quad(v, 1, sx + sw - 200, cy - 62, 124, 124, {0.12f, 0.13f, 0.16f, up}, {62, 0, 0, 0}), plain(shelfOpen_ || replay_ ? Icon::Left : Icon::House, sx + sw - 138, cy, 60, {0.95f, 0.95f, 0.95f, up});
            regions_.push_back({B_NEXT, sx + sw - 200, cy - 62, 124, 124});
            // on foot, through the gate and along the street
            if (!atHome() && !shelfOpen_ && !replay_) quad(v, 1, sx + sw - 344, cy - 62, 124, 124, {0.12f, 0.13f, 0.16f, up}, {62, 0, 0, 0}), plain(Icon::Boot, sx + sw - 282, cy, 60, {0.95f, 0.95f, 0.95f, up}), regions_.push_back({B_WALK, sx + sw - 344, cy - 62, 124, 124});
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
        case Phase::Sum: drawSum(v, up); return;
        case Phase::Chair: drawChair(v, up); return;
        case Phase::Leave: drawLeave(v, up); return;
        default: break;
    }
    if (watch_) { drawWatch(v, up); return; }

    // ---- purse, top left
    float x = 58, y = 62;
    icon(v, Icon::Coin, x + 10, y, 40, fade(DIM, up));
    float w = number(v, shownMoney, x + 44, y, 36, fade(PAPER_, up), 0, 1);
    if (coinT_ > 0) number(v, coin_, x + 44 + w + 26, y + 0 - 10 * smooth(2.6f, 1.2f, coinT_), 32, fade(coin_ > 0 ? GREEN : RED, up * smooth(0, 0.7f, coinT_)), 0, coin_ > 0 ? 3 : 1);
    icon(v, Icon::Food, x + 2, y + 60, 26, fade(food < 41 ? RED : DIM, up)), quad(v, 1, x + 24, y + 56, 92, 7, {0, 0, 0, 0.45f * up}, {3.5f, 0, 0, 0}), quad(v, 1, x + 24, y + 56, 92 * food / 100, 7, fade(food < 41 ? RED : PAPER_, 0.9f * up), {3.5f, 0, 0, 0});
    icon(v, Icon::Drink, x + 146, y + 60, 26, fade(drink < 31 ? RED : DIM, up)), quad(v, 1, x + 168, y + 56, 92, 7, {0, 0, 0, 0.45f * up}, {3.5f, 0, 0, 0}), quad(v, 1, x + 168, y + 56, 92 * drink / 100, 7, fade(drink < 31 ? RED : PAPER_, 0.9f * up), {3.5f, 0, 0, 0});
    icon(v, Icon::Clock, x + 306, y + 60, 28, fade(DIM, up)), number(v, long(std::fmod(hour(), 24.f)), x + 328, y + 60, 26, fade(PAPER_, up), 0);
    button(v, B_PAUSE, Icon::Pause, W - 74, 66, 72, false, 0.7f * up);
    drawStore(v, up);
    // ---- the ring to walk with; beside it, up and down
    const bool works = phase == Phase::Work, below = site_ == PIT, bench = site_ == FACTORY, house = nearHouse(2.4f);
    const float X = M + 8, R = W - M - 8;
    auto row = [](int i) { return 252.f + 122.f * float(i); };
    {
        const vec2 c = STICK * 1080.f, s = stick();
        const float r = STICK_R * 1080, k = r * 0.44f;
        bool on = false;
        for (const Touch& t : touches) on |= t.role == Touch::Stick;
        quad(v, 1, c.x - r, c.y - r, 2 * r, 2 * r, {0.02f, 0.02f, 0.02f, (on ? 0.38f : 0.24f) * up}, {r, 0, 0, 0}), quad(v, 1, c.x - r, c.y - r, 2 * r, 2 * r, fade(PAPER_, (on ? 0.40f : 0.22f) * up), {r, 2.2f, 0, 0});
        quad(v, 1, c.x + s.x * (r - k) - k, c.y + s.y * (r - k) - k, 2 * k, 2 * k, fade(PAPER_, (on ? 0.62f : 0.30f) * up), {k, 0, 0, 0});
        // on his feet: a leap; beside a piece of work: down to it
        if (hero_.at < 0) {
            button(v, B_LEAP, Icon::Leap, 396, H - 118, 100, false, 0.85f * up);
            if (workNear(1.3f) >= 0 && hero_.k >= 1) {
                const float beat = 0.5f + 0.5f * std::sin(phaseT_ * 4);
                button(v, B_STOOP, Icon::Finger, W / 2, H - 236, 132, false, up), quad(v, 2, W / 2 - 78, H - 314, 156, 156, fade(AMBER, up * (0.35f + 0.35f * beat)), {1, 7, 0, 0});
            }
        }
    }
    // only to look on: while he bends over his work, never out in the world, and plainly to be seen as long as it lasts
    if (hero_.at >= 0) {
        button(v, B_SPECTATE, Icon::Ghost, W - 168, 66, 72, ghost_, 0.7f * up);
        if (ghost_) {
            const float k = ghostAsk_ > 0 ? 1.f : 0.7f, x = W / 2 + (ghostAsk_ > 0 ? 9 * std::sin(phaseT_ * 40) * sat(ghostAsk_ / 2) : 0.f);
            quad(v, 1, x - 74, H - 168, 148, 132, {0, 0, 0, 0.45f * up}, {30, 0, 0, 0}), icon(v, Icon::Finger, x, H - 102, 84, fade(PAPER_, k * up)), icon(v, Icon::Cross, x, H - 102, 104, fade(RED, k * up));
        }
    }

    if (snip.id) {
        // the handles: held down, they close
        bladeMarks(v, up);
        const float s = 190, cx = W - M - 250, cy = H - 170;
        bool on = false;
        for (const Touch& t : touches) on |= t.role == Touch::Button && t.button == B_SQUEEZE;
        button(v, B_SQUEEZE, tool == T_KNIFE ? Icon::Knife : Icon::Scissors, cx, cy, s, false, up);
        quad(v, 2, cx - s * 0.60f, cy - s * 0.60f, s * 1.2f, s * 1.2f, fade(PAPER_, 0.25f * up), {1, 12, 0, 0});
        if (snip.deep > 0.1f) quad(v, 2, cx - s * 0.60f, cy - s * 0.60f, s * 1.2f, s * 1.2f, fade(RED, up), {sat(snip.deep / snip.need), 12, 0, 0});
        if (snip.grip > 0.02f) quad(v, 2, cx - s * 0.50f, cy - s * 0.50f, s, s, fade(on ? AMBER : DIM, up), {sat(snip.grip), 7, 0, 0});
    }
    auto gunButton = [&](float cx, float cy) {
        button(v, B_GUN, Icon::Gun, cx, cy, B, tool == T_PISTOL, up);
        if (tool == T_PISTOL) tag(v, pellets, cx + 50, cy - 42, 22, fade(pellets < 20 ? RED : PAPER_, up), 0);
    };
    // his own hand: what sticks to it, and the tap
    if (glove > 0.06f || washT_ > 0) {
        const float gx = X + 122, gy = row(1);
        button(v, B_WASH, washT_ > 0 ? Icon::Wash : Icon::Glove, gx, gy, B, false, up);
        quad(v, 2, gx - 60, gy - 60, 120, 120, fade(RED, up), {sat(glove), 9, 0, 0});
    }
    // the key of the little room: a tap on it turns it
    if (const Stage& s = stage(); s.podThere && (podShown_ > 0 || (s.podOpen && !held.kind && length(s.podP - cam.pos) < 0.9f)))
        if (vec2 at; project(s.podPoint({POD_H.x * (s.podDoorA < 0.3f ? 0.9f : 0.f), POD_H.y + 0.016f, POD_H.z}), at) && at.x > 0.02f && at.x < aspect() - 0.02f && at.y > 0.03f && at.y < 0.97f)
            icon(v, s.podOpen ? Icon::Door : Icon::Lock, at.x * 1080, at.y * 1080, 54, fade(s.podOpen ? AMBER : PAPER_, up * sat(std::max(podShown_, s.podOpen ? 0.6f : 0.f) * 2)));
    // somebody is being carried: the mounting board can take it
    if (const Touch* f = held.kind == 1 ? finger(held.finger) : nullptr) {
        vec3 at;
        quat q;
        vec2 c;
        if (board(stage(), at, q) && !onBoard(stage()) && project(at + rotate(q, {0, 0.142f, 0}), c) && c.x > 0.03f && c.x < aspect() - 0.03f && c.y > 0.05f) icon(v, Icon::Board, c.x * 1080, c.y * 1080, held.zone == Z_BOARD ? 74.f : 48.f, fade(held.zone == Z_BOARD ? AMBER : PAPER_, 0.85f * up));
        (void)f;
    }
    if (shown_ && !ghost_) if (Actor* a = stage().find(shown_); a && !a->e.dead && !a->hidden && a->e.holds({0, a->e.look.faceY + 50, 0}))
        if (vec2 q; project(stage().restToWorld(*a, {0, 84, 0}), q) && q.x > 0.1f && q.x < aspect() - 0.1f) steps(v, *a, {q.x, clampf(q.y, 0.10f, 0.94f)}, up * sat(held.kind == 1 ? 1.f : shownT_ * 2));
    if (!ghost_) stainMarks(v, up), drawWar(v, up);
    if (!ghost_ && settled()) hearts(v, up);
    if (ghost_) return;                                     // only looking on
    const Touch* hand = held.kind ? finger(held.finger) : nullptr;
    const int over = hand ? buttonAt(hand->p) : 0;
    const Actor* carried = held.kind == 1 ? stage().find(held.id) : nullptr;
    // ---- tools on the left, places on the right: where the thumbs are
    if (atHome()) button(v, B_KNIFE, Icon::Knife, X, row(0), B, tool == T_KNIFE, up);
    else button(v, B_SCISSORS, Icon::Scissors, X, row(0), B, tool == T_SCISSORS, up);
    button(v, B_CLOTH, Icon::Cloth, X, row(1), B, tool == T_CLOTH, up);
    // the mop beside it once he owns one; round both how much is left in the bottle
    if (mop) button(v, B_MOP, Icon::Broom, X + 122, row(0), B, tool == T_MOP, up);
    button(v, B_SPRAY, Icon::Soap, X + 122, row(2), B, tool == T_SPRAY, up);
    if (soap > 0) for (int k = 0; k < 1 + int(mop); k++) {
        const float cx = k ? X + 122 : X, cy = k ? row(0) : row(1);
        quad(v, 2, cx - 60, cy - 60, 120, 120, fade({0.35f, 0.72f, 1.00f, 1}, up), {sat(std::fmod(soap - 0.01f, rules::SOAP_ML) / rules::SOAP_ML), 7, 0, 0});
        if (!k) icon(v, Icon::Soap, cx + 44, cy + 40, 34, fade({0.45f, 0.78f, 1.00f, 1}, up)), soap > rules::SOAP_ML ? tag(v, long(std::ceil(soap / rules::SOAP_ML)), cx + 58, cy + 22, 20, fade(PAPER_, up), 0) : void();
    }
    // the heater without current: where its plug lies, and where it goes
    if (heater && atHome() && !plugged && length(HEATER_AT - cam.pos) < 1.6f) {
        vec2 a, b;
        const float k = up * (plugAsk_ > 0 ? 1.f : 0.75f), beat = 0.5f + 0.5f * std::sin(phaseT_ * 5);
        const bool p = project(plugP_ + vec3{0, 0.012f, 0}, a), s = project(SOCKET, b);
        if (s) quad(v, 2, b.x * 1080 - 34 - 6 * beat, b.y * 1080 - 34 - 6 * beat, 68 + 12 * beat, 68 + 12 * beat, fade(AMBER, k), {1, 6, 0, 0}), icon(v, Icon::Socket, b.x * 1080, b.y * 1080 - 74, 46, fade(AMBER, k));
        if (p) icon(v, Icon::Plug, a.x * 1080, a.y * 1080 - 44, 46, fade(PAPER_, k), PI);
        if (p && s) for (int i = 1; i < 5; i++) {              // dots that run from one to the other
            const float t = std::fmod(float(i) / 4 + phaseT_ * 0.45f, 1.f);
            const vec2 q = lerp(a, b, t);
            quad(v, 1, q.x * 1080 - 5, q.y * 1080 - 5, 10, 10, fade(AMBER, k * std::sin(PI * t)), {5, 0, 0, 0});
        }
    }
    gunButton(X, row(2));
    // what can be thrown away finds the bin at the edge of the screen, wherever the bin itself may stand; everybody else a pocket
    const bool waste = atHome() && (held.kind == 2 || held.kind == 3 || held.kind == 10 || (carried && carried->e.dead));
    if (waste) {
        button(v, B_BIN, Icon::Bin, X, row(3), 118, over == B_BIN, up);
        if (vec2 q; project(HOME_BIN + vec3{0, 0.34f, 0}, q)) icon(v, Icon::Bin, q.x * 1080, q.y * 1080, held.zone == Z_SCRAP ? 74.f : 54.f, fade(held.zone == Z_SCRAP ? AMBER : PAPER_, up));
    } else if (!below && (bench || carried || !pocket.empty())) {
        button(v, B_POCKET, Icon::Pocket, X, row(3), carried ? 118 : B, over == B_POCKET, up);
        if (!atHome()) for (int i = 0; i < POCKET_MAX; i++) quad(v, 1, X + 64 + float(i) * 22, row(3) - 7, 14, 14, i < int(pocket.size()) ? fade(AMBER, up) : vec4{0.8f, 0.8f, 0.8f, 0.25f * up}, {7, 0, 0, 0});
        else if (!pocket.empty()) {
            // some of them in the pocket; and once all of them are, there is a way out of here
            tag(v, long(pocket.size()), X + 66, row(3) - 28, 26, fade(AMBER, up), 0), number(v, homeCount() + int(pocket.size()), X + 74, row(3) + 14, 22, fade(DIM, up), 0);
            if (homeCount() == 0 && !held.kind && !works) {
                float hold = 0;
                for (const Touch& t : touches) if (t.role == Touch::Button && t.button == B_LEAVE) hold = sat(t.t / LEAVE_HOLD);
                button(v, B_LEAVE, Icon::Leave, W / 2, H - 236, 128, false, up);
                quad(v, 2, W / 2 - 76, H - 312, 152, 152, fade(AMBER, up * (0.35f + 0.25f * std::sin(phaseT_ * 2))), {1, 7, 0, 0});
                if (hold > 0) quad(v, 2, W / 2 - 76, H - 312, 152, 152, fade(AMBER, up), {hold, 10, 0, 0});
            }
        }
    }
    // ---- where they are
    {
        bool any = false;
        for (Stage* s : {&factory, &pit, &home}) { for (auto& a : s->actors) any |= a->tour.gps && !a->e.dead; for (auto& a : s->rovers) any |= a->tour.gps && !a->e.dead; }
        if (any) { button(v, B_MAP, Icon::Gps, 78, 330, 88, map_, up); if (map_) radar(v, 78 + 70 + 180, 330 + 40, 170, up); }
    }
    // ---- what he carries about with him: one bag, laid out along the lower edge when he opens it
    {
        const struct { int id; Icon i; bool there; long n; vec4 c; } BAG[] = {
            {B_JAR_WHITE, Icon::Jar, jarWhite >= 0.5f, lround(jarWhite), PAPER_}, {B_JAR_BLACK, Icon::Jar, jarBlack >= 0.5f, lround(jarBlack), {0.62f, 0.62f, 0.64f, 1}},
            {B_EAT, Icon::Food, noodles > 0 || cupsN > 0, noodles * CUPS + cupsN, PAPER_}, {B_SIP, Icon::Drink, drinks > 0 || cupsD > 0, drinks * CUPS + cupsD, PAPER_},
            {B_COATS, Icon::Coat, !coats.empty(), long(coats.size()), PAPER_}, {B_MIKAN, Icon::Mikan, mikans > 0, mikans, AMBER}, {B_BALE, Icon::Bale, bales > 0, bales, PAPER_},
            {B_PUTTY, Icon::Putty, putties > 0, putties, PAPER_}, {B_LEAD, Icon::Lead, leads > 0, leads, PAPER_}, {B_NEEDLE, Icon::Needle, needles > 0, needles, PAPER_}, {B_GPS, Icon::Gps, chips > 0, chips, PAPER_}, {B_BLADE, Icon::Dagger, blades > 0, blades, PAPER_}};
        float sx = 520;
        if (std::any_of(std::begin(BAG), std::end(BAG), [](auto& b) { return b.there; })) button(v, B_BAGS, Icon::Cart, sx, H - 82, B, bags_, up);
        if (bags_) for (auto& b : BAG) if (b.there) sx += 124, button(v, b.id, b.i, sx, H - 82, 96, false, up), tag(v, b.n, sx + 40, H - 122, 21, fade(b.c, up), 0);
    }
    // ---- the day's work
    if (works) {
        // the day's boxes: three to do, all the others are a bonus
        const float big = 34, small = 19, bx = W / 2 - (MIN_BOXES * big + (MAX_BOXES - MIN_BOXES) * small) / 2;
        for (int i = 0; i < MAX_BOXES; i++) {
            bool done = i < tally.boxes, must = i < MIN_BOXES;
            float s = must ? 22 : 11, cx = bx + (must ? (float(i) + 0.5f) * big : MIN_BOXES * big + 8 + (float(i - MIN_BOXES) + 0.5f) * small);
            quad(v, 1, cx - s / 2, 40 - s / 2, s, s, done ? fade(AMBER, up) : vec4{0, 0, 0, 0.5f * up}, {must ? 4.f : 2.f, 0, 0, 0});
            if (!done) quad(v, 1, cx - s / 2, 40 - s / 2, s, s, fade(PAPER_, (must ? 0.7f : 0.30f) * up), {must ? 4.f : 2.f, must ? 2.f : 1.4f, 0, 0});
        }
        // the order of the day; a free day given up; a country gone mad about erasers
        static const Icon WISH[WISHES] = {Icon::Check, Icon::Shape, Icon::Tough, Icon::Pull, Icon::Loss, Icon::Drop, Icon::Coat};
        if (career.wish != W_ANY) {
            const float wx = bx - 62, k = 1 + 0.35f * smooth(3.2f, 2.6f, shiftT_);
            quad(v, 1, wx - 30 * k, 40 - 30 * k, 60 * k, 60 * k, fade(AMBER, 0.95f * up), {30 * k, 0, 0, 0}), icon(v, WISH[career.wish], wx, 40, 36 * k, fade({0.10f, 0.07f, 0.02f, 1}, up));
        }
        const float ex = bx + MIN_BOXES * big + (MAX_BOXES - MIN_BOXES) * small + 46;
        if (career.extra) icon(v, Icon::Rest, ex, 40, 40, fade(AMBER, up));
        if (std::fabs(career.boom) > 0.35f) icon(v, career.boom > 0 ? Icon::Trend : Icon::Slump, ex + (career.extra ? 54.f : 0.f), 40, 38, fade(career.boom > 0 ? GREEN : RED, up));
        if (lootT_ > 0 && !below) {
            // gone since yesterday
            float x = W / 2 - 60;
            const float a = up * sat(lootT_);
            for (int k = 0; k < 2; k++) if (loot_[k]) icon(v, k ? Icon::Needle : Icon::Gun, x, 118, 40, fade(RED, a)), number(v, -long(loot_[k]), x + 34, 118, 32, fade(RED, a), 0, 0), x += 150;
        }
        if (tally.boxes >= MIN_BOXES && bench) {
            float pulse = tally.boxes >= MAX_BOXES ? 0.75f + 0.25f * std::sin(phaseT_ * 5) : 1;
            button(v, B_FINISH, Icon::Exit, R, H - 82, B, tally.boxes >= MAX_BOXES, up * pulse);
        }
        if (locked_ > 0) icon(v, Icon::Carton, W / 2 - 36, H * 0.30f, 76, fade(RED, up * locked_)), number(v, MIN_BOXES - tally.boxes, W / 2 + 26, H * 0.30f, 64, fade(RED, up * locked_), 0);
        if (camera && bench) button(v, B_WATCH, Icon::Watch, R, H - 330, B, false, up);
        // somebody from head office
        if (bench && auditT_ > 0) {
            const float k = auditT_ > 4 ? 1.f : 0.6f + 0.4f * std::sin(phaseT_ * 7);
            quad(v, 1, W - 362, 30, 74, 74, {0.02f, 0.02f, 0.02f, 0.6f * up}, {37, 0, 0, 0});
            quad(v, 2, W - 365, 27, 80, 80, fade(blame_ > 0 ? RED : AMBER, up), {sat(auditT_ / AUDIT_SECONDS), 6, 0, 0});
            icon(v, Icon::Audit, W - 325, 67, 44, fade(blame_ > 0 ? RED : PAPER_, up * k));
        }
        // whose eyes are on the inspector
        if (bench && (suspicion > 0.35f || bossT_ > 0 || scoldT_ > 0)) {
            float a = up * std::max(sat((suspicion - 0.35f) * 2), bossT_ > 4 && bossT_ < 13 ? 1.f : 0.f);
            icon(v, bossT_ > 4 && bossT_ < 13 ? Icon::Eye : Icon::Camera, W - 254, 66, 46, fade(suspicion > 0.75f ? RED : AMBER, a));
        }
        if (scoldT_ > 0) {
            // the stamp comes down on the wage slip
            float k = smooth(3.2f, 2.95f, scoldT_), a = smooth(0, 0.6f, scoldT_), s = lerp(620, 300, k);
            quad(v, 1, 0, 0, W, H, {0.25f, 0, 0, 0.20f * a}, {0, 0, 0, 0});
            icon(v, scold_ == 3 ? Icon::Audit : scold_ == 2 ? Icon::Pocket : Icon::Eye, W / 2, H * 0.40f, s * 0.8f, fade(RED, a * k), -0.12f);
            icon(v, Icon::Cross, W / 2, H * 0.40f, s, fade(RED, a * k), -0.12f);
            number(v, -long(scold_ == 3 ? scoldYen_ : scold_ == 2 ? FINE_THEFT : FINE_CRUELTY), W / 2, H * 0.62f, 78, fade(RED, a * k), 1, 1);
        }
    }
    // ---- in the works
    if (!atHome()) {
        // down to the pit, or up again; whoever is carried there goes the same way
        button(v, B_BELOW, below ? Icon::Up : Icon::Pit, R, H - 206, B, over == B_BELOW, up);
        if (below) { if (!returning.empty()) tag(v, long(returning.size()), W - M - 84, H - 206, 28, fade(GREEN, up), 2); }
        else tag(v, long(pit.actors.size()), W - M - 84, H - 206, 28, fade(pitFull() ? RED : DIM, up), 2);
        if (!works) button(v, B_HOME, Icon::House, R, H - 82, B, false, up);
        int inside = packed();
        if (vec2 c; bench && inside && !carton.shut && project(STAND_AT + STAND * vec3{0, 0.055f, -0.085f}, c) && c.x > 0.05f && c.x < aspect() - 0.22f && c.y > 0.05f)
            tag(v, inside, c.x * 1080, c.y * 1080, 30, fade(inside >= BOX_SIZE ? AMBER : PAPER_, up), 1);
        if (vec2 c; below && (pit.den.state == 1 || pit.den.state == 2) && !held.kind && project(pit.den.at + vec3{0, 0.03f, 0}, c) && c.x > 0.15f && c.x < aspect() - 0.15f && c.y > 0.1f && c.y < 0.95f) {
            // seen from near enough, or pointed at by one of them: it can be stopped up, or not
            const float d = length(pit.den.at - cam.pos);
            if (d < 0.62f || pit.den.shown > 0) button(v, B_PLUG, Icon::Patch, c.x * 1080 + 104, c.y * 1080 - 84, 84, false, up * 0.9f);
        }
        if (below) {
            // two hundred yen, and a hose comes down and takes everybody away who is still here; held, not tapped
            float hold = 0;
            for (const Touch& t : touches) if (t.role == Touch::Button && t.button == B_SWEEP) hold = sat(t.t / SWEEP_HOLD);
            const bool can = money >= SWEEP_PRICE && !sweep_.on && !(pit.actors.empty() && pit.bits.empty() && pit.loose.empty());
            button(v, B_SWEEP, Icon::Broom, X, row(3), B, sweep_.on, up * (can || sweep_.on ? 1.f : 0.4f));
            if (!sweep_.on) tag(v, SWEEP_PRICE, X + 66, row(3), 26, fade(money >= SWEEP_PRICE ? PAPER_ : RED, up * (can ? 1.f : 0.5f)), 0, 1);
            if (hold > 0 && can) quad(v, 2, X - 62, row(3) - 62, 124, 124, fade(RED, up), {hold, 8, 0, 0});
        }
        // test results beside the one in question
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
        if (held.kind == 1 && held.zone == Z_CHUTE && factory.phys.statics[size_t(chuteLid_)].on) icon(v, Icon::Lock, hand ? hand->p.x * 1080 : W / 2, H * 0.55f, 70, fade(RED, up));
    }
    // ---- to work: when it is time, or on a free day all the same, which pays better
    if (atHome() ? works || due_ || hunt || career.off : !works && (due_ || career.off)) {
        button(v, B_WORK, Icon::Lens, R, H - 454, B, false, up);
        if (career.off && !works) tag(v, HOLIDAY_EXTRA, W - M - 74, H - 454, 24, fade(GREEN, up), 2, 3);
    }
    if (career.off && !works) icon(v, Icon::Rest, W - 254, 66, 46, fade(AMBER, up));
    if (!atHome()) return;
    // ---- at home
    if (hunt) {
        // morning, and somebody is missing: how many
        int n = 0;
        for (auto& a : home.actors) n += a->stray && !a->e.dead;
        icon(v, Icon::Lens, W / 2 - 34, 132, 54, fade(AMBER, up * (0.75f + 0.25f * std::sin(phaseT_ * 4)))), number(v, n, W / 2 + 6, 132, 46, fade(PAPER_, up), 0);
    }
    if (!works) {
        button(v, B_SHOP, Icon::Phone, R, H - 330, B, false, up);
        if (!due_ && (!hunt || career.off)) button(v, B_SLEEP, Icon::Moon, R, H - 82, B, false, up);
    }
    if (house) button(v, B_DESK, length(eye_.p - pose(View::Desk).p) < 0.12f ? Icon::Tank : Icon::Finger, R, H - 206, B, over == B_DESK, up);
    else button(v, B_HOME, Icon::House, R, H - 206, B, over == B_HOME, up);
    if (house) {
        // the house: hatch, door with its latch, cover
        const Cage& c = home.cages[here_];
        const float hx = R - 132, blink = doorHint_ > 0 ? 0.5f + 0.5f * std::sin(phaseT_ * 17) : 0.f;
        button(v, B_WINDOW, Icon::Hatch, hx, H - 330, B, c.window, up);
        button(v, B_DOOR, Icon::Door, hx, H - 206, B, c.door, up);
        if (blink > 0) quad(v, 2, hx - 64, H - 270, 128, 128, fade(AMBER, blink * up), {1, 9, 0, 0});
        else if (!c.door && !c.latched) quad(v, 2, hx - 62, H - 268, 124, 124, fade(RED, 0.35f * up), {1, 7, 0, 0}), quad(v, 2, hx - 62, H - 268, 124, 124, fade(AMBER, up), {sat(c.seat), 7, 0, 0});
        if (annex) button(v, B_HOUSE, Icon::Swap, hx, H - 454, B, over == B_HOUSE, up), number(v, living(1 - here_), hx + 44, H - 496, 22, fade(DIM, up), 0);
        if (drape) button(v, B_COVER, Icon::Drape, hx, H - 82, B, c.cloth, up);
        if (hand && held.zone == Z_GLASS) icon(v, Icon::Lock, hand->p.x * 1080, hand->p.y * 1080 - 150, 62, fade(RED, up));
        if (!works) {
            icon(v, Icon::Rubber, W / 2 - 46, 46, 34, fade(DIM, up)), number(v, homeCount(), W / 2 - 18, 46, 30, fade(homeCount() > roomFor() ? RED : PAPER_, up), 0);
            if (feeder) {
                icon(v, Icon::Feeder, W / 2 + 74, 46, 34, fade(DIM, up)), number(v, lround(feederWhite + feederBlack), W / 2 + 102, 46, 30, fade(feederWhite + feederBlack < 20 ? RED : PAPER_, up), 0);
                // how much white, how much black it hands out
                const float bx = W / 2 + 270, bw = 130;
                button(v, B_MIX_LESS, Icon::Minus, bx - 40, 46, 60, false, up), button(v, B_MIX_MORE, Icon::Plus, bx + bw + 40, 46, 60, false, up);
                quad(v, 1, bx, 39, bw, 14, {0.10f, 0.10f, 0.11f, 0.9f * up}, {7, 0, 0, 0}), quad(v, 1, bx, 39, bw, 14, fade(PAPER_, 0.3f * up), {7, 1.5f, 0, 0});
                if (blend > 0.02f) quad(v, 1, bx, 39, bw * blend, 14, fade(PAPER_, up), {7, 0, 0, 0});
            }
        }
    }
    // those who have become a family
    for (auto& a : home.actors)
        if (vec2 q; !a->e.dead && !a->hidden && (a->kinT > 0 || a->e.id == home.focus) && std::any_of(a->e.mind.relations.begin(), a->e.mind.relations.end(), [&](const Relation& r) { const Actor* o = r.kin ? home.find(r.id) : nullptr; return o && !o->e.dead; }) && project(home.restToWorld(*a, {0, 92, 0}), q)) icon(v, Icon::Kin, q.x * 1080, q.y * 1080, 38, fade(AMBER, 0.8f * up));
    // who is holding out its hand for pencil leads, and for how many
    for (auto& a : home.actors)
        if (vec2 q; a->wants > 0 && !a->e.dead && !a->hidden && project(home.restToWorld(*a, {0, 86, 0}), q) && q.x > 0.1f && q.x < aspect() - 0.1f) icon(v, Icon::Lead, q.x * 1080 - 14, q.y * 1080, 34, fade(AMBER, up)), number(v, a->wants, q.x * 1080 + 10, q.y * 1080, 24, fade(AMBER, up), 0, 16);
}

// ---------------------------------------------------------------------------------------- things on the bench
static mat4 place(vec3 p, const mat3& r, vec3 k = {1, 1, 1}) {
    mat4 m;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) m.at(i, c) = r.c[c][i] * k[c];
    m.at(0, 3) = p.x, m.at(1, 3) = p.y, m.at(2, 3) = p.z;
    return m;
}
// The animals of a place, in its own coordinates.
void Game::drawBeasts(SceneView& v, const Stage& s) {
    s.drawWild(seen_.p, s.time, [&](int what, const mat4& m, vec4 col, float seed) { PropDraw& p = prop(v, what < 1000 ? M_CARVAN + what : M_BLOB, m); p.tint = col, p.seed = seed; if (what >= 1000) p.mesh = what - 1000; });
}
void Game::drawFactory(SceneView& v) {
    drawBeasts(v, factory);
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
    drawGap(v);
    if (const Server& k = factory.server; k.there) {                  // the crumb server; its knob goes in at every blow
        const vec3 one{0.62f, 0.62f, 0.62f};
        prop(v, M_FEEDER, trs(k.at, {}, one));
        PropDraw& g = prop(v, M_HOPPER, trs(k.at, {}, one));
        g.clear = true, g.par.w = 2;
        prop(v, M_HEAP, trs(k.at + vec3{0, 0.013f, -0.0037f}, {}, vec3{0.0088f, 0.036f, 0.0088f}));
        prop(v, M_KNOB, trs(k.at + vec3{0, 0.044f, 0.0125f - 0.003f * k.push}, axisAngle({1, 0, 0}, PI / 2)));
        for (const Server::Drop& d : k.falling) prop(v, M_HEAP, trs(d.p, axisAngle(normalize(vec3{1, 0.3f, d.t}), d.t * 20), {0.0032f, 0.0026f, 0.0032f})).seed = d.v.x;
    }
    // the eye under the ceiling
    const vec3 cp{-0.262f, 0.198f, -0.50f};
    quat q = axisAngle({0, 1, 0}, camYaw_) * axisAngle({1, 0, 0}, 0.26f);
    prop(v, M_CAMERA, trs(cp, q)), prop(v, M_CAMARM, trs(cp, axisAngle({0, 1, 0}, 0.1f)));
    prop(v, M_LED, trs(cp, q)).tint = {1, 0.04f, 0.02f, dark_.left > 0 ? 0.f : std::fmod(v.time, 1.6f) < 0.8f ? 1.6f : 0.25f};
}
void Game::drawPit(SceneView& v) {
    drawBeasts(v, pit);
    float soiled = pit.fluids.patches[0].bloody();
    PropDraw& r = prop(v, M_RAM, trs(PRESS + vec3{0, ram_ * 0.326f, 0}, {}));
    r.par = {sat(0.25f + soiled + 0.5f * float(tally.recycled > 0)), 0.55f + 0.3f * pit.age, 0, 0};
    PropDraw& c = prop(v, M_CAGE, trs(LIFT + vec3{0, lift_ * 0.40f, 0}, {}));
    c.par = {0.08f, 0.45f + 0.35f * pit.age, 0, 0};
    auto lamp = [&](vec3 at, vec4 col) {
        // the little glass eye of the camera, much enlarged
        prop(v, M_LED, trs(at - vec3{0.0108f, 0.0080f, 0.0290f} * 5.0f, {}, {5.0f, 5.0f, 5.0f})).tint = col;
    };
    // Green as it is painted: free. While somebody is carried it already tells what the scales make of him.
    bool poor = amber_ > 0, blink = liftState_ && std::fmod(phaseT_, 0.5f) < 0.22f;
    if (const Actor* a = held.kind == 1 ? pit.find(held.id) : nullptr) poor |= a->e.dead || a->e.score() < GATE_SCORE;
    if (dark_.left > 0) lamp({LIFT.x - 0.092f, 0.200f, LIFT.z + 0.066f}, {0.02f, 0.05f, 0.02f, 0.02f});
    else if (poor || blink || red_ > 0)
        lamp({LIFT.x - 0.092f, 0.200f, LIFT.z + 0.066f}, red_ > 0 ? vec4{1, 0.05f, 0.02f, 3.0f * sat(red_ * 2)} : blink ? vec4{0.02f, 0.05f, 0.02f, 0.05f} : vec4{1, 0.42f, 0.03f, 3.2f});
    drawDen(v);
    BoxGpu g;
    g.c = PRESS + vec3{0, ram_ * 0.326f + 0.02f, 0}, g.hx = 0.07f, g.hy = 0.02f, g.hz = 0.06f, g.pad = ram_ * 0.326f;
    v.extraBoxes.push_back(g);
}
void Game::drawTools(SceneView& v) {
    drawBlade(v);
    if (!toolOn_ || paused) {
        // held items from the shop
    } else if (tool == T_MOP) {
        // a flat head with a cloth on it, on a joint, and the pole that leads to his hands
        const vec3 n = toolN_, side = std::fabs(n.y) > 0.7f ? normalize(vec3{cam.right.x, 0, cam.right.z}) : normalize(cam.right - n * dot(cam.right, n)), z = normalize(cross(side, n)), c = toolAt_ + n * 0.004f;
        PropDraw& cl = prop(v, M_CLOTH, place(c - n * 0.0025f, {{side * 2.35f, n * 1.6f, z * 1.25f}}));
        cl.kind = 1, cl.par = {sat(clothBlood_ * 0.12f), sat(0.10f + clothDirt_), 0.6f, 0};
        prop(v, M_SLAB, place(c + n * 0.009f, {{side * 0.150f, n * 0.008f, z * 0.046f}})).tint = {0.10f, 0.28f, 0.52f, 0};
        const vec3 joint = c + n * 0.018f, grip = cam.pos + cam.right * 0.16f - cam.up * 0.24f + cam.fwd * 0.10f, pole = normalize(grip - joint);
        prop(v, M_ROD, trs(joint - n * 0.006f, fromTo({0, 1, 0}, pole), {0.0085f, 0.020f, 0.0085f})).tint = {0.10f, 0.28f, 0.52f, 0};
        prop(v, M_ROD, trs(joint, fromTo({0, 1, 0}, pole), {0.0062f, std::max(0.1f, length(grip - joint)), 0.0062f})).tint = {0.66f, 0.67f, 0.68f, 0};
    } else if (tool == T_CLOTH) {
        vec3 n = toolN_, side = std::fabs(n.y) > 0.7f ? vec3{1, 0, 0} : cam.right;
        vec3 z = normalize(cross(side, n));
        vec3 mv = hand_.v * -0.010f;
        clothLag_ = lerp(clothLag_, mv, 0.25f);
        PropDraw& p = prop(v, M_CLOTH, place(toolAt_ + n * 0.0015f, {{side, n, z}}));
        p.kind = 1, p.ext = {dot(clothLag_, side), dot(clothLag_, n), dot(clothLag_, z), 0};
        p.par = {sat(clothBlood_ * 0.12f), sat(0.15f + clothDirt_), 0.6f, 0};
    }
    drawRange(v), drawSweep(v), drawSpray(v);
    // ---- what the fingers hold besides erasers
    if (held.kind == 5 || held.kind == 6) {
        prop(v, M_HEAP, trs(held.at - vec3{0, 0.004f, 0}, {}, {0.013f, 0.012f, 0.013f})).par.z = held.kind == 6 ? 0.92f : 0.f;
    } else if (held.kind == 7 || held.kind == 8) cup(v, held.at - vec3{0, 0.008f, 0}, held.kind == 7 ? 1 : 2, 1);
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
    }
}
// A thimble of a cup, with soup and noodles in it, or something to drink.
void Game::cup(SceneView& v, vec3 at, int food, float full) {
    const quat q = axisAngle({0, 1, 0}, at.x * 40);
    prop(v, M_CUP, trs(at, q));
    if (full < 0.04f) return;
    if (food == 1) prop(v, M_NOODLE, trs(at + vec3{0, 0.0015f + 0.0058f * full, 0}, q, {0.30f, 0.42f, 0.30f}));
    const float r = 0.0046f + 0.0012f * full;
    PropDraw& p = prop(v, M_ROD, trs(at + vec3{0, 0.0012f, 0}, {}, {r, 0.0008f + 0.0076f * full, r}));
    p.tint = food == 1 ? vec4{0.62f, 0.34f, 0.12f, 0} : vec4{0.75f, 0.42f, 0.10f, 0};
}
// Flies and heaps.
void Game::drawSwarm(SceneView& v, Stage& s) {
    for (const Fly& f : s.flies) {
        const vec3 k{f.size, f.size, f.size}, at = f.p;
        mat4 m = trs(at, f.q, k);
        prop(v, M_FLY, m);
        for (int i = 0; i < 2; i++) {
            float side = i ? -1.f : 1.f;
            PropDraw& w = prop(v, M_WING, trs(at + rotate(f.q, vec3{side * 0.0011f, 0.0030f, 0.0004f} * f.size), f.q, k));
            if (i) for (int c = 0; c < 3; c++) w.m.at(c, 0) = -w.m.at(c, 0);
            w.clear = true, w.par.w = 1, w.kind = 3, w.ext = {f.wing > 0 ? 0.9f : 0.15f, f.wing, 0, 0}, w.seed = f.size * 7 + float(i);
        }
    }
    for (const Thing& t : s.things) {
        if (t.body < 0) continue;
        const phys::Body& b = s.phys.bodies[size_t(t.body)];
        const int MESH[] = {M_BALL, M_TOYBLOCK, M_EYEBALL, M_PUTTY, M_LEADGUN, M_NEEDLE, M_BLADE_, M_LEAD, M_BALE, M_MIKAN, M_BLOCK};
        PropDraw& p = prop(v, MESH[int(t.kind)], t.kind == Thing::Chip ? trs(b.p, b.q, b.h * 2.f) : trs(b.p, b.q));
        if (t.kind == Thing::Chip) p.tint = {0.10f, 0.34f, 0.20f, 1};
        p.par.x = t.blood, p.seed = t.seed;
    }
    for (const Crumbs& c : s.crumbs) {
        if (c.food) { cup(v, c.p, c.food, sat(c.ml / rules::CUP_ML)); continue; }
        if (c.ml < 0.03f) continue;
        float r = 0.0085f * std::cbrt(std::min(c.ml, 14.f));
        PropDraw& p = prop(v, M_HEAP, trs(c.p + vec3{0, 0.0002f, 0}, axisAngle({0, 1, 0}, c.p.z * 90), {r, r * 0.8f, r}));
        p.par.z = c.black ? 0.92f : 0, p.seed = c.p.x * 13;
    }
}
