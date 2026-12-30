#include "render/daylight.h"

using namespace world;
constexpr float DEG = PI / 180;

vec3 sunAt(float hour, float day) {
    const float la = 35.5f * DEG, de = 23.44f * DEG * std::sin(2 * PI * (284 + day) / 365), h = (hour - 12) * 15 * DEG;
    const float east = -std::cos(de) * std::sin(h), north = std::cos(la) * std::sin(de) - std::sin(la) * std::cos(de) * std::cos(h), up = std::sin(la) * std::sin(de) + std::cos(la) * std::cos(de) * std::cos(h);
    return {east, up, -north};
}
// Mean radiance of a clear sky for a sun this many degrees high; a wall of white paper in the sun is worth about four times that.
static float skyLevel(float el) {
    const float low = 7 * std::pow(std::sin(4 * DEG), 0.6f);
    return std::max(el > 0 ? 7 * std::pow(std::sin((el * 0.95f + 4) * DEG), 0.6f) : low * std::exp(el / 2.3f), 0.0065f);
}
float brightness(float hour, float day) { return sat(skyLevel(std::asin(clampf(sunAt(hour, day).y, -1, 1)) / DEG) / 6); }

void daylight(const Daylight& d, SceneView& v) {
    const vec3 s = sunAt(d.hour, d.day);
    const float el = std::asin(clampf(s.y, -1, 1)) / DEG, cl = sat(d.cloud), shut = smooth(0.45f, 1.f, cl);
    const float level = skyLevel(el) * lerp(1.f, 0.50f, shut), dusk = smooth(13, 1, el) * smooth(-9, -1, el), night = smooth(-3, -9, el);
    // ---- the disc: what the air leaves of it
    const float air = 1 / (std::sin(std::max(el, 0.f) * DEG) + 0.15f * std::pow(std::max(el, 0.f) + 3.885f, -1.253f));
    const vec3 left{std::exp(-0.085f * air), std::exp(-0.150f * air), std::exp(-0.300f * air)};
    v.sunDir = s, v.sunCol = left * (31 * smooth(-0.6f, 2.0f, el) * sq(1 - shut) * (1 - 0.35f * cl));
    if (el < -5) {                                         // the moon stands where the sun does not
        v.sunDir = normalize(s * -1.f + vec3{0, 0.35f, 0}), v.sunCol = vec3{0.70f, 0.82f, 1.f} * (0.030f * smooth(-5, -10, el) * (1 - 0.9f * shut));
    }
    // ---- the light of the open sky
    vec3 tint = lerp(vec3{0.82f, 0.96f, 1.20f}, vec3{0.95f, 0.98f, 1.04f}, shut);
    tint = lerp(tint, vec3{1.10f, 0.92f, 0.90f}, dusk * (1 - 0.5f * shut)), tint = lerp(tint, vec3{0.72f, 0.86f, 1.30f}, night);
    const vec3 sky = tint * level;
    // what the sun sends into the rooms and streets by way of floors and walls
    const float into = clampf(v.sunDir.z / 0.50f, 0.f, 1.5f), onto = clampf(v.sunDir.y / 0.69f, 0.15f, 1.3f);
    const float lamps = d.town >= 0 ? d.town : lerp(0.30f, 1.f, smooth(4, -3, el));
    v.lit[FLAT].g[0] = {v.sunCol * into, 0}, v.lit[FLAT].g[1] = {sky, 0}, v.lit[FLAT].g[2] = {vec3{1.06f, 0.90f, 0.72f} * d.home, d.home};
    v.lit[TOWN].g[0] = {vec3{1.05f, 0.94f, 0.80f} * lamps, lamps}, v.lit[TOWN].g[1] = {sky, 0}, v.lit[TOWN].g[2] = {v.sunCol * onto, 1};
    v.lit[PLANT].g[0] = {vec3{0.95f, 1.02f, 0.92f} * d.plant, d.plant}, v.lit[PLANT].g[1] = {sky + v.sunCol * (0.06f * into), 0}, v.lit[PLANT].g[2] = {vec3{1.08f, 0.88f, 0.64f} * d.plant, d.plant};
    // ---- its picture: day 0, dusk 1, night 2, closed 3; every one of them has a mean of one
    SceneView::Sky& k = v.sky;
    const int open = shut > 0.5f ? 3 : 0;
    if (el > 13) k.a = 0, k.b = 3, k.mix = shut;
    else if (el > -1) k.a = open, k.b = 1, k.mix = smooth(13, 1, el) * (open ? 0.6f : 1.f);
    else k.a = 1, k.b = 2, k.mix = smooth(-1, -9, el);
    auto shade = [&](int i) { return i == 2 ? vec3{1, 1, 1} * std::max(level, 0.010f) : vec3{1, 1, 1} * level; };
    k.ga = shade(k.a), k.gb = shade(k.b);
    k.sheet = d.sheet % 9, k.cover = cl < 0.03f ? 0.f : 0.9f * smooth(0.02f, 0.5f, cl) * (1 - 0.6f * night);
    k.clouds = lerp(vec3{1.9f, 1.95f, 2.05f}, lerp(vec3{2.2f, 1.35f, 0.95f}, vec3{0.9f, 0.95f, 1.1f}, shut), dusk) * (level * lerp(1.f, 0.55f, shut));
    k.drift = {0.0016f * d.gust, 0.0007f * d.gust};
    // ---- the air between here and there
    v.haze = {sky * 0.95f + v.sunCol * 0.02f, lerp(0.0009f, 0.0045f, shut)};
}
