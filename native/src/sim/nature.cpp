#include "sim/nature.h"

#include <algorithm>
#include <cmath>

namespace nature {
constexpr float PI_ = 3.14159265f, AIR_THICK = 1.81e-5f;
//                              kg/m3    Pa      back  J/kgK  W/mK  em.   rough    pores  adv    rec
static const Matter MATTER[phys::M_COUNT] = {
    /* rubber: PVC, softened */ {1350, 4.0e6f, 0.36f, 1300, 0.16f, 0.93f, 1.2e-5f, 0, 1.60f, 1.15f},
    /* metal: sheet steel    */ {7850, 2.0e11f, 0.72f, 480, 45.f, 0.35f, 2.0e-6f, 0, 1.25f, 0.75f},
    /* concrete              */ {2350, 3.0e10f, 0.62f, 880, 1.40f, 0.94f, 1.0e-4f, 4.0e-7f, 0.75f, 0.10f},
    /* mat: cloth, foam      */ {180, 3.0e5f, 0.18f, 1300, 0.05f, 0.90f, 3.0e-4f, 2.5e-5f, 0.95f, 0.05f},
    /* plastic               */ {1050, 2.3e9f, 0.62f, 1400, 0.19f, 0.92f, 3.0e-6f, 0, 1.50f, 1.15f},
    /* card                  */ {690, 2.5e8f, 0.32f, 1400, 0.07f, 0.92f, 2.0e-5f, 3.0e-6f, 1.15f, 0.20f},
    /* wood                  */ {650, 1.0e10f, 0.52f, 1700, 0.16f, 0.90f, 3.0e-5f, 6.0e-6f, 1.10f, 0.35f},
    /* flesh                 */ {1060, 6.0e4f, 0.20f, 3500, 0.42f, 0.98f, 5.0e-5f, 0, 1.50f, 0.95f},
};
const Matter& of(phys::Material m) { return MATTER[m < phys::M_COUNT ? m : 0]; }

// Dry, at rest; measured pairs, the rest from the softer of the two.
float friction(phys::Material a, phys::Material b, const Wet& w) {
    using namespace phys;
    if (a > b) std::swap(a, b);
    static constexpr float SELF[M_COUNT] = {1.00f, 0.45f, 0.62f, 0.55f, 0.36f, 0.45f, 0.48f, 0.75f};
    float mu = std::sqrt(SELF[a] * SELF[b]);
    if (a == M_RUBBER) { static constexpr float ON[M_COUNT] = {0.95f, 0.78f, 0.88f, 0.92f, 0.70f, 0.72f, 0.80f, 0.90f}; mu = ON[b]; }
    // a film keeps smooth surfaces apart; rough ones reach through it
    const float r = std::max(of(a).rough, of(b).rough), through = r / (r + 4.0e-5f), soft = of(b).pores > 5e-6f ? 0.6f : 1.f;
    mu *= 1 - soft * sat(w.water) * lerp(0.58f, 0.24f, through);
    mu *= 1 - soft * sat(w.blood) * lerp(0.68f, 0.34f, through);
    mu *= 1 - sat(w.oil) * lerp(0.86f, 0.62f, through);
    return mu * (1 - 0.38f * sat(w.dust));
}
float rebound(phys::Material a, phys::Material b, float speed) {
    const Matter &x = of(a), &y = of(b);
    // the softer one takes the blow; viscous losses grow with speed to the power of a fifth, below a crawl it sticks
    const float k = x.young / (x.young + y.young), e = lerp(x.spring, y.spring, k);
    return e * std::pow(std::max(speed, 0.05f) / 0.5f, -0.2f) * smooth(0.02f, 0.10f, speed);
}
Blow blow(phys::Material a, phys::Material b, float mass, float speed, float round) {
    const Matter &x = of(a), &y = of(b);
    Blow o;
    o.energy = 0.5f * mass * speed * speed;
    if (speed < 1e-4f || mass <= 0) return o;
    const float e = 1 / (0.77f / x.young + 0.77f / y.young), k = 4.f / 3 * e * std::sqrt(round), deep = std::pow(1.25f * mass * speed * speed / k, 0.4f);
    o.force = k * std::pow(deep, 1.5f), o.time = 2.94f * deep / speed, o.area = PI_ * round * deep, o.stress = 1.5f * o.force / std::max(o.area, 1e-9f);
    return o;
}

float dragged(float re) {
    re = std::max(re, 1e-3f);
    return re < 1000 ? 24 / re * (1 + 0.15f * std::pow(re, 0.687f)) : 0.44f;
}
vec3 airDrag(vec3 rel, float r, float density) {
    const float v = length(rel);
    if (v < 1e-5f) return {};
    const float cd = dragged(phys::AIR * v * 2 * r / AIR_THICK);
    return rel * (-0.375f * cd * phys::AIR * v / (density * r));
}
float terminal(float r, float density) {
    float v = 1;
    for (int i = 0; i < 24; i++) v = 0.5f * (v + std::sqrt(8.f / 3 * r * density * G / (phys::AIR * dragged(phys::AIR * v * 2 * r / AIR_THICK))));
    return v;
}
float windForce(float speed, float area, float cd) { return 0.5f * phys::AIR * cd * area * speed * std::fabs(speed); }
float floats(float density, float liquid) { return 1 - liquid / density; }

// A cat pushes with about its own weight, a mouse with several times of it, an ant with dozens: force goes with length squared.
float Strength::push() const { return 1.9f * std::cbrt(sq(mass / 0.045f)) * 0.045f * G * power * (arms == 2 ? 1.f : arms == 1 ? 0.72f : 0.50f); }
float Strength::grip() const { return arms ? 1.5f * std::cbrt(sq(mass / 0.045f)) * 0.045f * G * power * (arms == 2 ? 1.f : 0.5f) : 0; }
float Strength::leap() const { return 1.25f * std::sqrt(std::max(power, 0.f)); }          // the same for small and large (Borelli), as far as their legs are
float Strength::carry() const { return std::max(0.f, lift() / G); }
vec3 spring(const Strength& s, vec3 want, float hold) {
    const float v = length(want), most = s.leap();
    if (v > most) want = want * (most / v);
    // the legs press down with the weight and with the leap itself; sideways the ground gives no more than its friction of that
    const float down = std::max(want.y, 0.f) + G * 0.05f, side = std::sqrt(want.x * want.x + want.z * want.z);
    if (side > hold * down) { const float k = hold * down / side; want.x *= k, want.z *= k; }
    return want;
}
float shifts(float force, float mass, float mu) { return force <= mu * mass * G ? 0 : force / mass - 0.82f * mu * G; }
float climbs(const Strength& s, float mu, float slope) {
    // what pulls it down along the face against what feet get out of their pressure, and hands
    const float down = s.weight() * std::sin(slope), feet = mu * (s.weight() * std::max(std::cos(slope), 0.f) + 0.35f * s.grip());
    return down <= 1e-6f ? 9 : (feet + 0.55f * s.grip()) / down;
}

static const Flow FLOW[LIQUIDS] = {
    {998, 0.0728f, 0.00100f, 0}, {1060, 0.0560f, 0.00350f, 0.0050f}, {1015, 0.0600f, 0.00092f, 0}, {1006, 0.0430f, 0.00130f, 0}, {1003, 0.0700f, 0.00098f, 0}, {1000, 0.0300f, 0.00110f, 0},
    {1045, 0.0560f, 0.00180f, 0}, {1010, 0.0430f, 0.00170f, 0}, {940, 0.0300f, 0.00240f, 0}, {920, 0.0330f, 0.06500f, 0}, {1030, 0.0550f, 0.08000f, 0.5f},
};
const Flow& of(Liquid l) { return FLOW[l < LIQUIDS ? l : 0]; }
float thickness(Liquid l, float rate, float age, float celsius) {
    const Flow& f = of(l);
    const float warm = std::exp(-0.024f * (celsius - 20)), k = sq(std::sqrt(f.yield / std::max(rate, 0.5f)) + std::sqrt(f.thick * warm));
    return l == BLOOD ? k * std::exp(std::min(age / 45.f, 5.f)) : k;
}
float weber(const Flow& f, float speed, float r) { return f.density * speed * speed * 2 * r / f.tension; }
float reynolds(const Flow& f, float thick, float speed, float r) { return f.density * speed * 2 * r / thick; }
float ohnesorge(const Flow& f, float thick, float r) { return thick / std::sqrt(f.density * f.tension * 2 * r); }
float spread(const Flow& f, float thick, float speed, float r, float angle) {
    const float we = weber(f, speed, r), re = std::max(reynolds(f, thick, speed, r), 1.f), b = std::sqrt((we + 12) / (3 * (1 - std::cos(angle)) + 4 * we / std::sqrt(re)));
    // a drop that is only set down is a cap of its contact angle
    const float c = std::cos(angle), s = std::sin(angle), rest = std::cbrt(4 * s * s * s / (2 - 3 * c + c * c * c));
    return std::max(b, rest);
}
Crown splash(const Flow& f, float thick, float speed, float into, float r, float rough) {
    Crown o;
    const float we = weber(f, into, r), re = reynolds(f, thick, into, r), k = std::sqrt(we) * std::pow(std::max(re, 0.f), 0.25f);
    const float least = lerp(57.7f, 34.f, sat(rough / 1.0e-4f));                    // the rougher the ground, the sooner it bursts
    if (k < least) return o;
    const float over = k / least - 1;
    o.share = std::min(0.45f, 0.10f + 0.30f * over), o.r = r * clampf(0.30f / (1 + 1.2f * over), 0.06f, 0.30f), o.speed = speed * clampf(0.55f / (1 + 0.4f * over), 0.15f, 0.55f);
    o.n = std::clamp(int(o.share * std::pow(r / o.r, 3.f) + 0.5f), 2, 40);
    return o;
}
float outflow(float pressure, const Flow& f) { return 0.97f * std::sqrt(2 * std::max(pressure, 0.f) / f.density); }
float pipe(float pressure, float r, float length, float thick) { return PI_ * r * r * r * r * std::max(pressure, 0.f) / (8 * thick * length); }
float breaksAfter(const Flow& f, float thick, float r) { return 2.91f * std::log(12.f) * std::sqrt(f.density * r * r * r / f.tension) * (1 + 3 * ohnesorge(f, thick, r)); }
float puddle(const Flow& f, float angle) { return 2 * capillary(f) * std::sin(angle / 2); }
float runs(const Flow& f, float thick, float film, float slope) { return f.density * G * film * film * std::sin(slope) / (3 * thick); }
float hangs(const Flow& f, float r) { return 2 * PI_ * r * f.tension * 0.62f / (f.density * G); }
float soaks(const Flow& f, float thick, float pores, float angle, float t) { return angle > 1.5f || pores <= 0 ? 0 : std::sqrt(f.tension * pores * std::cos(angle) * std::max(t, 0.f) / (2 * thick)); }
float sinks(float r, float density, const Flow& f, float thick) {
    const float d = density - f.density, sign = d < 0 ? -1.f : 1.f;
    float v = 2.f / 9 * std::fabs(d) * G * r * r / thick;
    for (int i = 0; i < 24; i++) v = 0.5f * (v + std::sqrt(8.f / 3 * r * std::fabs(d) * G / (f.density * dragged(f.density * v * 2 * r / thick))));
    return sign * v;
}

float vapour(float c) { return 610.94f * std::exp(17.625f * c / (c + 243.04f)); }
float dries(float c, float humid, float wind) {
    // the lack of vapour in the air, times how fast the air takes it away
    const float lack = std::max(0.f, vapour(c) - humid * vapour(20)) * 0.018015f / (GAS * (c + 273.15f));
    return lack * (0.0035f + 0.0042f * std::sqrt(std::max(wind, 0.f)));
}
float exchange(float c, float around, float size, float wind, float shines) {
    const float still = 1.42f * std::pow(std::fabs(c - around) / std::max(size, 1e-3f) + 1, 0.25f), blown = 3.9f * std::sqrt(std::max(wind, 0.f) / std::max(size, 1e-3f));
    const float a = c + 273.15f, b = around + 273.15f;
    return std::max(still, blown) + shines * STEFAN * (a * a + b * b) * (a + b);
}
float cools(float t, float around, float dt, float mass, float heat, float area, float h) { return around + (t - around) * std::exp(-h * area * dt / std::max(mass * heat, 1e-6f)); }
float touching(const Matter& a, float ta, const Matter& b, float tb) {
    const float x = std::sqrt(a.density * a.heat * a.conducts), y = std::sqrt(b.density * b.heat * b.conducts);
    return (x * ta + y * tb) / (x + y);
}
// d/dt = 3.1e98 exp(-6.28e5 / RT): forty-four degrees for hours, seventy for a second.
float burn(float c, float dt) { return c < 43 ? 0 : dt * std::exp(std::min(226.78f - 6.28e5f / (GAS * (std::min(c, 95.f) + 273.15f)), 40.f)); }
float stiffens(float c) { return std::exp(0.036f * std::max(23 - c, 0.f)); }
float softens(float c) { return lerp(1.f, 0.05f, smooth(35, 95, c)); }

float density(const Air& a) { return PRESSURE * a.molar * 1e-3f / (GAS * (a.celsius + 273.15f)); }
float lift(const Air& a, float share, float around) {
    const float out = PRESSURE * 28.96e-3f / (GAS * (around + 273.15f)), in = lerp(out, density(a), sat(share));
    return G * (out - in) / in;
}
// A thermal (Morton, Taylor and Turner): it grows by a quarter of the way it has gone through the air, and everything it takes in has to be
// carried along. The eddies of the room do the rest.
void drifts(Cloud& c, const Air& a, vec3 wind, float dt) {
    const vec3 rel = c.v - wind;
    const float s = length(rel), grow = 0.25f * s + 2.4e-4f / std::max(c.r, 1e-3f), r = c.r + grow * dt, k = c.r * c.r * c.r / (r * r * r);
    const vec3 v = rel * k + vec3{0, lift(a, c.share) * dt / 1.5f, 0};                  // it moves half its own mass of air aside
    c.p += (wind + (rel + v) * 0.5f) * dt, c.v = wind + v, c.r = r, c.share *= k;
}
float plume(float watts, float z) { return 1.03f * std::cbrt(std::max(watts, 0.f) * 1e-3f / std::max(z, 0.004f)) * 1.87f; }
float jet(float speed, float width, float way) { return way < 6.2f * width ? speed : speed * 6.2f * width / way; }
float ripple(const Flow& f, float length) { const float k = 2 * PI_ / std::max(length, 1e-4f); return std::sqrt(G / k + f.tension * k / f.density); }
float paper(float wet) { return lerp(1.f, 0.06f, 1 - std::exp(-3.2f * std::max(wet, 0.f))); }        // the water takes the place of the bonds between its fibres
float shaded(float over, float hertz) { return over <= 0 ? 1 : 1 / std::sqrt(3 + 20 * 2 * over * hertz / SOUND); }
float faint(float d) { return 0.1f / std::max(d, 0.1f) * std::exp(-0.0016f * d); }
}  // namespace nature
