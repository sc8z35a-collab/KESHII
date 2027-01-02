// The shop that never closes (REQUIREMENTS 668, 686): one walks in, takes things off the shelves and pays at the counter. What is bought is what the
// telephone sells, too, at the same price, but it is there at once. Whoever walks out without paying has put it back first.
#include "game/game.h"

using namespace rules;
static const vec4 PAPER_{0.94f, 0.92f, 0.87f, 1}, GREEN{0.40f, 0.86f, 0.42f, 1}, RED{0.95f, 0.16f, 0.10f, 1};
static vec4 fade(vec4 c, float a) { return {c.x, c.y, c.z, c.w * a}; }

namespace {
struct Shelf { vec3 p; int item; };
constexpr float F = -3.845f + 0.11f;                            // its floor
// tools/world/town.py, store(): the wall of cold drinks at the back, lunch and bread along the left, three aisles between them
constexpr Shelf RACK[] = {
    {{-47.6f, F + 1.25f, 3.75f}, I_DRINK}, {{-45.0f, F + 1.25f, 3.75f}, I_DRINK}, {{-42.4f, F + 1.25f, 3.75f}, I_DRINK}, {{-40.0f, F + 1.25f, 3.75f}, I_DRINK},
    {{-49.2f, F + 1.15f, -2.8f}, I_NOODLE}, {{-49.2f, F + 1.15f, -0.4f}, I_NOODLE}, {{-49.2f, F + 1.15f, 2.2f}, I_MIKAN},
    {{-46.0f, F + 1.05f, 2.55f}, I_NOODLE}, {{-42.5f, F + 1.05f, 2.55f}, I_MIKAN}, {{-46.0f, F + 1.05f, 1.95f}, I_SOAP}, {{-42.5f, F + 1.05f, 1.95f}, I_NOODLE},
    {{-46.0f, F + 1.05f, 0.65f}, I_BLADE}, {{-42.5f, F + 1.05f, 0.65f}, I_NEEDLES}, {{-46.0f, F + 1.05f, 0.05f}, I_LEADS}, {{-42.5f, F + 1.05f, 0.05f}, I_PUTTY},
    {{-46.0f, F + 1.05f, -1.25f}, I_PUTTY}, {{-42.5f, F + 1.05f, -1.25f}, I_MIKAN}, {{-46.0f, F + 1.05f, -1.85f}, I_LEADS}, {{-42.5f, F + 1.05f, -1.85f}, I_SOAP},
};
constexpr int RACKS = int(sizeof RACK / sizeof *RACK);
constexpr vec3 TILL{-37.95f, F + 1.10f, -1.6f};
}  // namespace

bool Game::inStore() const { const vec3& p = hero_.s.foot; return hero_.at == -1 && p.x > -49.9f && p.x < -36.1f && p.z > -6.3f && p.z < 4.6f && std::fabs(p.y - F) < 1; }
int Game::basketSum() const { int sum = 0; for (int i = 0; i < ITEMS; i++) sum += basket_[i] * priceOf(i, house); return sum; }

void Game::drawStore(SceneView& v, float up) {
    if (!inStore()) return;
    const float W = 1080 * aspect(), H = 1080;
    const auto label = [&](vec3 p, int id, int item, int price, float s, vec4 tone) {
        vec2 q;
        if (!project(p - ORIGIN[site_], q) || q.x < 0.16f || q.x > aspect() - 0.16f || q.y < 0.12f || q.y > 0.84f) return false;
        const float x = q.x * 1080, y = q.y * 1080;
        quad(v, 1, x - s * 0.62f, y - s * 0.62f, s * 1.24f, s * 1.62f, {0.93f, 0.92f, 0.89f, 0.94f * up}, {s * 0.16f, 0, 0, 0});
        if (item >= 0) picture(v, item, x - s * 0.46f, y - s * 0.52f, s * 0.92f, up); else icon(v, Icon::Yen, x, y - s * 0.06f, s * 0.62f, fade({0.10f, 0.11f, 0.14f, 1}, up));
        number(v, price, x, y + s * 0.70f, s * 0.30f, fade(tone, up), 1);
        regions_.push_back({id, x - s * 0.62f, y - s * 0.62f, s * 1.24f, s * 1.62f});
        return true;
    };
    // the two shelves he stands before
    int near_[2] = {-1, -1};
    float d2[2] = {1.9f, 1.9f};
    for (int i = 0; i < RACKS; i++) {
        const vec3 d = RACK[i].p - seen_.p;
        const float l = std::hypot(d.x, d.z) + (dot(normalize(d), cam.fwd) < 0.55f ? 9.f : 0.f);
        if (l < d2[0]) d2[1] = d2[0], near_[1] = near_[0], d2[0] = l, near_[0] = i; else if (l < d2[1]) d2[1] = l, near_[1] = i;
    }
    const vec4 ink{0.10f, 0.11f, 0.14f, 1};
    for (int i : near_) if (i >= 0) label(RACK[i].p, B_TAKE + i, RACK[i].item, priceOf(RACK[i].item, house), 118, money >= basketSum() + priceOf(RACK[i].item, house) ? ink : RED);
    const int sum = basketSum();
    if (!sum) return;
    if (std::hypot(seen_.p.x - TILL.x, seen_.p.z - TILL.z) < 2.0f) label(TILL, B_PAY, -1, sum, 130, sum <= money ? ink : RED);
    // what he has in his hands; a tap puts it back
    int kinds = 0, k = 0;
    for (int n : basket_) kinds += n > 0;
    for (int i = 0; i < ITEMS; i++) if (basket_[i]) {
        const float x = W / 2 + (float(k++) - float(kinds - 1) * 0.5f) * 104, y = H - 84;
        quad(v, 1, x - 46, y - 46, 92, 92, {0.93f, 0.92f, 0.89f, 0.92f * up}, {16, 0, 0, 0}), picture(v, i, x - 38, y - 38, 76, up), number(v, basket_[i], x + 34, y + 30, 28, fade(ink, up), 2);
        regions_.push_back({B_BACK + i, x - 46, y - 46, 92, 92});
    }
}
bool Game::pressStore(int b, Fx& fx) {
    if (b >= B_TAKE && b < B_TAKE + RACKS) {
        const Shelf& s = RACK[b - B_TAKE];
        if (basketSum() + priceOf(s.item, house) > money) { fx.play(Snd::Deny, ear, 0.35f, 1); return true; }
        basket_[s.item]++, fx.play(Snd::Grab, s.p - ORIGIN[site_], 0.8f, 1.1f, 2.5f), fx.play(Snd::Paper, s.p - ORIGIN[site_], 0.4f, 1.2f, 2), fx.haptic(0.2f);
        return true;
    }
    if (b >= B_BACK && b < B_BACK + ITEMS) { int& n = basket_[b - B_BACK]; if (n > 0) n--, fx.play(Snd::SetDown, ear, 0.5f, 1); return true; }
    if (b != B_PAY) return false;
    const int sum = basketSum();
    if (!sum || sum > money) { fx.play(Snd::Deny, ear, 0.4f, 1); return true; }
    money -= sum, coin_ = -sum, coinT_ = 2, home.sellT = 2.6f;
    noodles += basket_[I_NOODLE], drinks += basket_[I_DRINK], needles += basket_[I_NEEDLES] * NEEDLE_PACK, blades += basket_[I_BLADE];
    putties += basket_[I_PUTTY] * PUTTY_PACK, leads += basket_[I_LEADS] * LEAD_PACK, mikans += basket_[I_MIKAN] * MIKAN_PACK, soap += float(basket_[I_SOAP]) * SOAP_ML;
    for (int& n : basket_) n = 0;
    fx.play(Snd::Coin, TILL - ORIGIN[site_], 0.9f, 1, 3), fx.play(Snd::Bag, TILL - ORIGIN[site_], 0.6f, 1, 3), fx.haptic(0.5f, 1);
    save();
    return true;
}
// Out of the door with something in his hands that has not been paid for: it goes back on the shelf.
void Game::leaveStore(Fx& fx) {
    if (inStore() || !basketSum()) return;
    for (int& n : basket_) n = 0;
    fx.play(Snd::SetDown, ear, 0.5f, 0.9f), fx.play(Snd::Deny, ear, 0.25f, 1);
}
