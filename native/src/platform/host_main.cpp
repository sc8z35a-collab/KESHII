// Headless build for development: same engine, frames written as PNG, validation layer on.
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/stat.h>

#include <cstdlib>
#include <cstring>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

#include "game/game.h"
#include "game/poi.h"
#include "render/renderer.h"

static std::string assetDir = "../assets";

static EraserDraw makeEraser(vec3 pos, float yaw, uint32_t seed, int pattern) {
    Rng r(seed);
    EraserDraw d;
    EraserGpu& g = d.g;
    mat3 m = toMat(axisAngle({0, 1, 0}, yaw));
    g.r0 = m.c[0], g.r1 = m.c[1], g.r2 = m.c[2];
    g.tx = pos.x, g.ty = pos.y, g.tz = pos.z;
    for (auto& c : g.cut) c = {0, 1, 0, 1000};
    g.tint = {1, 1, 1, 0};
    g.def0 = {0.25f, 0.01f, 0, 0};
    g.seed = r.f();
    g.flags = 1;
    g.sleeve = {0, 0.2f, 0, float(pattern)};
    d.showSleeve = pattern >= 0;
    FaceGpu& f = d.face;
    for (int s = 0; s < 2; s++) {
        f.lid[s] = {0.75f, 0.1f, 0, 0};
        f.brow[s] = {0, 0, 0, 0.4f};
        f.eye[s] = {0.4f, 0.1f, 0, 0};
    }
    f.mouth0 = {0, 0.6f, 0, 0};
    f.iris = {0.13f, 0.065f, 0.03f, r.f()};
    f.geo = {6.2f, 1, -6.5f, 0};
    f.geo2 = {0.8f, 0.5f, 0.3f, 0.7f};
    f.tint = {1, 1, 1};
    f.seed = g.seed;
    d.showFace = true;
    d.box.c = pos + vec3{0, 0.035f, 0};
    d.box.ax = g.r0, d.box.ay = g.r1, d.box.az = g.r2;
    d.box.hx = 0.0155f, d.box.hy = 0.035f, d.box.hz = 0.0085f;
    return d;
}

// Eight erasers, eight situations; everything visible comes out of the mind simulation.
static void emotes(SceneView& s) {
    using namespace mind;
    struct Case { std::vector<Stim> st; bool held, naked; float near; int days; };
    Case cs[8] = {{{S_NOTHING}, false, false, 0, 0}, {{S_SCISSORS_NEAR, S_SEE_CUT}, true, false, 1, 0}, {{S_BOXED, S_SHIP_HINT}, false, false, 0, 0}, {{S_SLEEVE_OFF, S_NAKED}, false, true, 0.5f, 0},
                  {{S_PUNCHED, S_ROBBED, S_MOCKED}, false, false, 0, 0}, {{S_PART_LOST, S_NOT_CHOSEN}, false, false, 0, 0}, {{S_PIT_ARRIVE}, false, false, 0, 60}, {{S_CRUMB_SEEN, S_SEE_FED}, false, false, 0, 0}};
    static Eraser er[8];
    static Anim an[8];
    for (int i = 0; i < 8; i++) {
        Eraser& e = er[i];
        e.birth(i + 1, 4000 + uint64_t(i) * 17, i * 2 + 1, 0.8f);
        e.nick = {}, e.mind.quiet = false;
        if (cs[i].naked) e.sleeve.pattern = -1;
        Anim& a = an[i];
        a.start(e);
        for (int d = 0; d < cs[i].days; d++) e.mind.feel(S_PIT_ARRIVE, 0.7f), e.mind.tick(e.context(AT_PIT)), e.mind.night(e.context(AT_PIT));
        float x = (float(i % 4) - 1.5f) * 0.039f, y = i < 4 ? 0.130f : 0.086f;
        EraserDraw d = makeEraser({x, y, 0.255f + (i < 4 ? 0.f : 0.03f)}, x * 2, 1, 0);
        e.toGpu(d.g);
        Anim::In in;
        in.eye = s.cam.pos, in.look = s.cam.pos, in.lookPull = 0.8f, in.hand = s.cam.pos - vec3{0, 0.05f, 0.1f}, in.handNear = cs[i].near, in.held = cs[i].held;
        for (int f = 0; f < 150; f++) {
            if (f % 40 == 0) for (Stim st : cs[i].st) { Event ev; ev.type = st; e.mind.feel(ev); a.jolt(e, ev); }
            Context c = e.context(cs[i].days ? AT_PIT : AT_TABLE);
            c.held = in.held, c.watched = true;
            e.mind.tick(c);
            a.voiceLevel = approach(a.voiceLevel, a.sayForce > 0 ? 1.f : 0.f, 6, 1.f / 60), a.sayForce = 0;
            a.update(e, d.g, in);
        }
        ArmGpu ar[2];
        a.finish(e, d.g, ar);
        d.face = a.face;
        d.showSleeve = !e.naked();
        s.erasers.push_back(d);
        for (auto& g : ar) s.arms.push_back({g, i});
        logf("%d: %d/%d fear %.2f panic %.2f anger %.2f shame %.2f joy %.2f sad %.2f despair %.2f tears %.2f res %.2f", i, int(a.act[0]), int(a.act[1]), e.mind.emo[FEAR], e.mind.emo[PANIC], e.mind.emo[ANGER], e.mind.emo[SHAME], e.mind.emo[JOY], e.mind.emo[SADNESS], e.mind.emo[DESPAIR], e.mind.phys[TEARS], e.mind.resistance());
    }
}

// Forty expressions side by side with the gestures that belong to them: KESHII_FROM the first, KESHII_YAW how far they are turned.
static void miens(SceneView& s) {
    static Eraser er[40];
    static Anim an[40];
    const int from = getenv("KESHII_FROM") ? atoi(getenv("KESHII_FROM")) : 0;
    const float yaw = getenv("KESHII_YAW") ? float(atof(getenv("KESHII_YAW"))) : 0;
    s.cam.pos = {0, 0.2f, 0.47f}, s.cam.look(0, 0, 0);
    for (int i = 0; i < 40 && from + i < int(Mien::Count); i++) {
        Eraser& e = er[i];
        e.birth(i + 1, 9000 + uint64_t(i) * 13, (i * 3 + 1) % 20, 0.8f);
        e.nick = {};
        Anim& a = an[i];
        a.start(e);
        const int row = i / 10;
        const float x = (float(i % 10) - 4.5f) * (0.0420f - 0.0022f * float(row)), y = 0.224f - float(row) * 0.043f, z = 0.070f + 0.019f * float(row);
        EraserDraw d = makeEraser({x, y, z}, x * 0.9f + yaw, 1, 0);
        e.toGpu(d.g);
        Anim::In in;
        in.eye = s.cam.pos, in.look = s.cam.pos, in.lookPull = 0.8f, in.hand = s.cam.pos - vec3{0, 0.05f, 0.1f};
        const Mood md = mienDef(Mien(from + i)).mood;
        if (md == Mood::Pain && (i & 1)) e.mouth = 0.8f, e.eyes = i % 4 == 3 ? 0.8f : 0;
        for (int f = 0; f < 110; f++) {
            mind::Context c = e.context(mind::AT_TABLE);
            c.watched = true;
            e.mind.tick(c);
            a.mien = Mien(from + i), a.mienHold = 1e6f, a.mienScore = 1.3f, a.lead = 1;
            a.update(e, d.g, in);
        }
        ArmGpu ar[2];
        a.finish(e, d.g, ar);
        d.face = a.face, d.showSleeve = true;
        s.erasers.push_back(d);
        for (auto& g : ar) s.arms.push_back({g, i});
        logf("%2d %-12s %d/%d", from + i, mienDef(Mien(from + i)).name, int(a.act[0]), int(a.act[1]));
    }
}

static mat4 place(vec3 p, mat3 r, vec3 sc = {1, 1, 1}) {
    mat4 m;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) m.at(i, c) = r.c[c][i] * sc[c];
    m.at(0, 3) = p.x, m.at(1, 3) = p.y, m.at(2, 3) = p.z;
    return m;
}
static void showProps(SceneView& s, Renderer& R, bool pit) {
    auto put = [&](const char* n, vec3 p, float yaw = 0, float pitch = 0, float k = 1) -> PropDraw& {
        PropDraw d;
        d.mesh = R.mesh(n);
        d.m = trs(p, axisAngle({0, 1, 0}, yaw) * axisAngle({1, 0, 0}, pitch), {k, k, k});
        d.seed = p.x * 7;
        s.props.push_back(d);
        return s.props.back();
    };
    if (!pit) {
        const mat3 st{{{0.6947f, 0, 0.7193f}, {-0.4228f, 0.8090f, 0.4083f}, {-0.5819f, -0.5878f, 0.5620f}}};
        vec3 o = vec3{0.4922f, 0.055f, -0.0019f} + st.c[1] * 0.0032f;
        PropDraw d;
        d.mesh = R.mesh("carton"), d.m = place(o, st);
        s.props.push_back(d);
        float a = -0.35f;
        mat3 lr = toMat(fromMat(st) * axisAngle({1, 0, 0}, a));
        d.mesh = R.mesh("lid"), d.m = place(o + st * vec3{0, 0.0247f, -0.078f}, lr);
        s.props.push_back(d);
        put("scissor_a", {-0.12f, 0.10f, 0.12f}, 0.3f, -0.2f);
        put("scissor_b", {-0.12f, 0.10f, 0.12f}, 0.3f, -0.2f);
        put("cloth", {-0.05f, 0, 0.16f}, 0.2f).par = {0.3f, 0.4f, 0, 0};
        put("knife", {0.06f, 0.05f, 0.16f}, 0.4f, -0.7f);
        put("heap", {0.10f, 0, 0.18f}, 0, 0, 0.014f), put("heap", {0.14f, 0, 0.18f}, 0, 0, 0.012f).par.z = 0.9f;
        put("noodle", {0.17f, 0, 0.17f});
        put("fly", {0.03f, 0.036f, 0.05f}, 0.6f, 0, 2.5f);
        for (int k = 0; k < 2; k++) {
            PropDraw& w = put("wing", {0.03f + (k ? 0.002f : -0.002f), 0.045f, 0.05f}, 0.6f, 0, 2.5f);
            if (k) for (int i = 0; i < 3; i++) w.m.at(i, 0) = -w.m.at(i, 0);
            w.clear = true, w.par.w = 1, w.kind = 3, w.ext = {0.1f, 0, 0, 0};
        }
        put("feeder", {-0.10f, 0.0f, 0.03f}, 0.4f);
        PropDraw& h = put("hopper", {-0.10f, 0, 0.03f}, 0.4f);
        h.clear = true, h.par.w = 2;
        put("jar", {0.20f, 0, 0.10f}).clear = true, s.props.back().par.w = 2;
        put("camera", {-0.22f, 0.33f, -0.40f}, -0.5f, 0.4f), put("camera_led", {-0.22f, 0.33f, -0.40f}, -0.5f, 0.4f).tint.w = 1, put("camera_arm", {-0.22f, 0.33f, -0.40f}, 0);
        put("label", {0.0f, 0.0f, 0.10f}, 0.2f);
        put("bin", {-0.18f, 0, 0.12f});
        // a small acrylic box
        for (int k = 0; k < 4; k++) {
            PropDraw g;
            g.mesh = R.mesh("slab"), g.clear = true;
            g.m = trs({0.09f + (k == 0 ? -0.045f : k == 1 ? 0.045f : 0), 0.03f, 0.06f + (k == 2 ? -0.045f : k == 3 ? 0.045f : 0)}, {}, {k < 2 ? 0.003f : 0.087f, 0.06f, k < 2 ? 0.093f : 0.003f});
            s.props.push_back(g);
        }
    } else {
        put("ram", {-0.455f, 0.15f, -0.235f}).par = {0.5f, 0.5f, 0, 0};
        put("cage", {0.470f, 0.009f, -0.300f}).par = {0.1f, 0.5f, 0, 0};
    }
}

static void lookdev(gfx::Device& dev, Renderer& R, const char* mode, const char* out, uint32_t w, uint32_t h) {
    SceneView s;
    const bool pit = strstr(mode, "pit");
    s.origin = ORIGIN[pit ? PIT : (!strncmp(mode, "inside", 6) || !strcmp(mode, "cuts")) ? HOME : FACTORY];
    s.cam.pos = {0, 0.2f, 0.47f};
    s.cam.look(0, -12 * PI / 180, 0);
    s.cam.tanX = std::tan(27.f * PI / 180);
    s.time = 1.3f;
    float y = 0.036f;
    if (!strcmp(mode, "blood")) s.cam.pos = {0.02f, 0.19f, 0.36f}, s.cam.look(0, -17 * PI / 180, 0);
    if (pit) {
        s.cam.pos = {0, 0.34f, 0.46f};
        s.cam.look(0, -23 * PI / 180, 0);
        s.cam.tanX = std::tan(30.f * PI / 180);
        y = 0;
    }
    bool props = !strncmp(mode, "props", 5);
    if (props) showProps(s, R, pit);
    if (!strcmp(mode, "props")) s.cam.pos = {0.02f, 0.17f, 0.36f}, s.cam.look(0, -24 * PI / 180, 0), s.cam.tanX = 0.55f;
    if (!strcmp(mode, "props2")) s.cam.pos = {0.13f, 0.23f, 0.42f}, s.cam.look(42 * PI / 180, -17 * PI / 180, 0), s.cam.tanX = 0.45f;
    bool one = !strcmp(mode, "icon"), close = one || !strcmp(mode, "face");      // icon: the launcher picture
    if (!strncmp(mode, "inside", 6)) {                         // cut through in every direction: what lies there?
        const bool top = mode[6] == '2';
        for (int i = 0; i < 6; i++) {
            const float zs[6] = {5.2f, 3.2f, 1.2f, -0.8f, -3.4f, -5.2f}, ys[6] = {61, 55.4f, 37, 27, 17, 6};
            auto e = makeEraser({(float(i) - 2.5f) * (top ? 0.036f : 0.034f), top ? 0.13f - ys[i] * 0.001f : 0.09f, 0.2f}, 0, 3 + uint32_t(i), -1);
            e.showFace = false, e.g.flags = 16;
            e.g.cut[0] = top ? vec4{0, 1, 0, ys[i]} : vec4{0, 0, 1, zs[i]};
            e.g.cutI[0] = {0.15f, 0, 0, 1};
            s.erasers.push_back(e);
        }
        s.cam.pos = top ? vec3{0, 0.42f, 0.24f} : vec3{0, 0.125f, 0.46f}, s.cam.look(0, top ? -75 * PI / 180 : 0, 0), s.cam.tanX = top ? 0.37f : 0.42f, s.lamp = {-0.08f, 0.30f, 0.44f, 0.17f};
    } else if (!strcmp(mode, "cuts")) {                        // aslant, twice, thin, right through the sleeve: always one closed face
        struct Case { vec4 a, b; float healed; };
        static const Case C[10] = {{{-0.72f, 0.69f, 0, 24.f}, {0, 0, 0, 1000}, 0}, {{-0.60f, 0.72f, 0.35f, 26.f}, {0, 0, 0, 1000}, 0}, {{0.62f, 0.60f, 0.50f, 30.f}, {0, 0, 0, 1000}, 0}, {{-0.95f, 0.30f, 0, 8.f}, {0, 0, 0, 1000}, 0}, {{0, 0.60f, 0.80f, 26.f}, {0, 0, 0, 1000}, 0},
                                       {{-0.70f, 0.71f, 0, 30.f}, {0.72f, 0.69f, 0.1f, 33.f}, 0}, {{-0.72f, 0.69f, 0, 24.f}, {-0.45f, 0.88f, 0.1f, 38.f}, 1}, {{0.70f, 0.71f, 0, 21.f}, {0.72f, 0.69f, 0.1f, 40.f}, 0}, {{0, 0.10f, 0.99f, 5.f}, {0.1f, 0.10f, -0.99f, 2.f}, 0}, {{-0.9f, 0.43f, 0.1f, -2.f}, {0, 0, 0, 1000}, 0}};
        for (int i = 0; i < 10; i++) {
            auto e = makeEraser({(float(i % 5) - 2) * 0.050f, i < 5 ? 0.13f : 0.045f, 0.2f}, i % 5 == 4 ? 0.5f : 0.12f * (float(i % 5) - 2), 3 + uint32_t(i), i % 5);
            e.showFace = false, e.g.flags = 16;
            for (int k = 0; k < 2; k++) if (const vec4 c = k ? C[i].b : C[i].a; c.w < 900) { const float l = length(vec3{c.x, c.y, c.z}); e.g.cut[k] = {c.x / l, c.y / l, c.z / l, c.w / l}, e.g.cutI[k] = {k ? 0.8f : 1.2f, k ? C[i].healed : 0.f, 0, 1}; }
            s.erasers.push_back(e);
        }
        s.cam.pos = {0, 0.17f, 0.52f}, s.cam.look(0, -10 * PI / 180, 0), s.cam.tanX = 0.44f, s.lamp = {-0.08f, 0.30f, 0.44f, 0.17f};
    } else if (!strcmp(mode, "emote")) emotes(s);
    else if (!strcmp(mode, "mien")) miens(s);
    else if (close) {
        // six expressions side by side, held close to the eye
        for (int i = one ? 1 : 0; i < (one ? 2 : 6); i++) {
            float x = (float(i % 3) - 1) * 0.040f, yy = i < 3 ? 0.128f : 0.088f;
            auto e = makeEraser({x, yy, 0.255f + (i < 3 ? 0.f : 0.03f)}, one ? 0.16f : x * 2.f, 11 + uint32_t(i) * 7, one ? 0 : i);
            FaceGpu& f = e.face;
            auto lids = [&](float o, float lo, float t, float q) { for (auto& l : f.lid) l = {o, lo, t, q}; };
            auto brows = [&](float a, float b, float c, float d) { for (auto& l : f.brow) l = {a, b, c, d}; };
            if (i == 1) lids(1.05f, 0.1f, 0, 0), brows(0.8f, 0.9f, 0.2f, 0.2f), f.mouth0 = {0.65f, 0.75f, -0.6f, 0}, f.eye[0].x = f.eye[1].x = 0.2f, f.eye[0].z = f.eye[1].z = 0.8f, f.eye[0].y = f.eye[1].y = 0.5f, f.skin0 = {0, 0.5f, 0.7f, 0.5f};
            if (i == 2) lids(0.62f, 0.45f, 0.6f, 0.2f), brows(-0.6f, -0.9f, 1, 0.2f), f.mouth0 = {0.3f, 0.9f, -0.3f, 0}, f.mouth1 = {0.8f, 0.7f, 1, 0}, f.skin0 = {0.4f, 0, 0, 0.3f}, f.eye[0].y = f.eye[1].y = 0.4f;
            if (i == 3) lids(0.55f, 0.65f, 0, 0.35f), brows(0.4f, 0, 0, 0.6f), f.mouth0 = {0.35f, 1, 0.9f, 0};
            if (i == 4) lids(0.5f, 0.4f, -0.4f, 0.3f), brows(0.1f, 0.8f, 0.4f, 0), f.mouth0 = {0.05f, 0.5f, -0.4f, 0.5f}, f.skin0 = {1, 0, 0.2f, 0.4f}, f.gaze[0] = f.gaze[1] = {0.6f, -0.5f}, f.eye[0].z = f.eye[1].z = 0.5f;
            if (i == 5) lids(0.25f, 0.2f, -0.3f, 0), brows(-0.1f, 0.3f, 0, 0), f.mouth0 = {0.02f, 0.3f, -0.3f, 0}, f.skin1 = {1, 0.6f, 0.4f, 0.8f}, f.iris = {0.09f, 0.12f, 0.13f, 0.3f}, f.eye[0].y = f.eye[1].y = 0.7f;
            s.erasers.push_back(e);
            // gestures: hanging, covering, fists, rubbing, hiding, limp
            body::HandPose h[2];
            using HP = body::HandPose;
            if (i == 1) h[0] = HP{{8, 47, 18}, {-0.35f, 0.9f, 0.15f}, {0.2f, -0.1f, 1}, {0.2f, 0.15f, 0.15f, 0.2f, 0.1f}, 0.5f, {1, -0.6f, 0.3f}};
            if (i == 2) h[0] = HP{{19, 55, 14}, {-0.1f, 0.9f, 0.2f}, {0.6f, 0.1f, -0.6f}, {1, 1, 1, 1, 0.9f}, 0, {1, -0.5f, 0}};
            if (i == 3) h[0] = HP{{4.5f, 45, 17}, {-0.75f, 0.5f, 0.1f}, {0.2f, 0.4f, 1}, {0.35f, 0.4f, 0.45f, 0.5f, 0.2f}, 0.1f, {1, -0.5f, 0.2f}};
            if (i == 4) h[0] = HP{{8, 30, 13}, {-0.95f, 0.1f, 0.05f}, {0, 0.1f, 1}, {0.25f, 0.2f, 0.2f, 0.25f, 0.1f}, 0.25f, {1, -0.6f, 0}};
            if (i == 0) h[0] = HP{{16, 56, 21}, {0.1f, 0.95f, 0.25f}, {0.1f, 0.2f, -1}, {0.12f, 0.08f, 0.1f, 0.15f, 0.1f}, 0.8f, {1, -0.6f, 0}};
            h[1] = h[0].mirrored();
            if (i == 4) h[1].wrist.y -= 9;
            if (i == 3) h[1].wrist.y -= 2, h[1].wrist.z += 3;
            for (int k = 0; k < 2; k++) {
                ArmDraw a;
                a.owner = one ? 0 : i;
                a.g.seed = float(i) * 0.13f + float(k) * 0.07f;
                body::solveArm(e.g, k ? -1.f : 1.f, h[k], a.g);
                if (i == 5 && k == 0) a.g.cut = 0.62f;
                if (i == 2) a.g.mark = {0, 0.8f, 0, 0.6f};
                s.arms.push_back(a);
            }
        }
        if (one) s.cam.pos = {0, 0.196f, 0.47f}, s.cam.look(0, -5.2f * PI / 180, 0), s.cam.tanX = 0.160f, s.lamp = {-0.08f, 0.30f, 0.44f, 0.05f}, s.vignette = 0.2f;
    } else {
        for (int i = 0; i < (!strcmp(mode, "props") ? 0 : 5); i++) {
            auto e = makeEraser({(float(i) - 2) * 0.047f, y, 0.015f * float(i % 2)}, (float(i) - 2) * -0.12f, 3 + uint32_t(i), i * 4 + 1);
            if (i == 3) {
                e.showSleeve = false;
                e.g.cut[0] = {0.10f, 0.98f, 0.12f, 52};
                e.g.cutI[0] = {1.6f, 0, 0, 1};
            }
            if (i == 4) {
                e.g.bite[0] = {15, 60, 8, 9};
                e.g.biteI[0] = {1, 0, 0, 1};
            }
            s.erasers.push_back(e);
        }
    }
    s.focusPoint = {0, 0.1f, 0};

    gfx::Image img = dev.image({w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT});
    R.resize(w, h);
    const float rot[4] = {1, 0, 0, 1};
    double t0 = nowSeconds();
    bool blood = !strcmp(mode, "blood") || pit;
    int frames = blood ? 110 : 2;
    Rng rng(5);
    if (blood) {
        for (size_t i = 0; i < s.erasers.size(); i++) {
            s.erasers[i].filmTile = int(i) + 3;
            s.clearTiles.push_back(int(i) + 3);
            s.tileFlow.push_back({int(i) + 3, {0, -1, 0}, float(i)});
        }
        s.filmDt = 1.f / 60;
        // airborne: a jet breaking into drops
        for (int i = 0; i < 60; i++) {
            float t = float(i) * 0.0035f;
            vec3 v{0.55f + 0.10f * rng.normal(), 0.75f + 0.12f * rng.normal(), 0.25f + 0.1f * rng.normal()};
            vec3 p = vec3{0.047f, 0.092f, 0.01f} + v * t + vec3{0, -4.9f * t * t, 0};
            vec3 q = p + (v + vec3{0, -9.8f * t, 0}) * (0.0016f + 0.004f * rng.f());
            float r = 0.0004f + 0.0011f * rng.f() * rng.f();
            s.strands.push_back({p, r, q, r * 0.6f, rng.chance(0.2f) ? 1.f : 0.f, rng.f()});
        }
    }
    for (int f = 0; f < frames; f++) {
        s.splats.clear();
        if (blood && f > 0) s.clearTiles.clear();
        if (blood && f < 60) {
            for (int k = 0; k < 5; k++) {
                Splat w;
                w.tile = k + 3;
                w.uv = {(17.f + 5 * rng.normal()) / 96, (k == 3 ? 20.f : k == 4 ? 14.f : 24.f) / 88};
                if (k == 4) w.uv.x = 27.f / 96;
                w.size = {2.2f / 96, 1.6f / 96};
                w.kind = 5;
                w.amount = {k == 0 ? 0 : 0.035f, k == 0 ? 0.03f : 0, 0, 0};
                w.seed = rng.f();
                if (k != 1) s.splats.push_back(w);
            }
        }
        if (blood && f == 1) {
            auto one = [&](vec3 p, vec3 n, float r, int kind, vec4 am, float asp = 1) {
                Lay w;
                w.p = p, w.n = n, w.along = std::fabs(n.y) > 0.5f ? normalize(vec3{rng.normal(), 0, rng.normal()}) : vec3{0, 1, 0}, w.r = r, w.asp = asp, w.kind = kind, w.amount = am, w.seed = rng.f();
                s.lays.push_back(w);
            };
            for (int k = 0; k < 26; k++) one({0.10f * rng.normal(), 0, 0.06f + 0.05f * rng.normal()}, {0, 1, 0}, 0.002f + 0.007f * rng.f() * rng.f(), 0, {0.12f + 0.2f * rng.f(), 0, 0, 0});
            one({0.10f, 0, 0.09f}, {0, 1, 0}, 0.04f, 1, {0.05f, 0, 0.6f, 0}, 0.25f);
            one({-0.10f, 0, 0.10f}, {0, 1, 0}, 0.02f, 5, {0.9f, 0, 0, 0});
        } else s.lays.clear();
        s.filmOnly = f + 1 < frames;
        dev.begin();
        R.draw(s, img.view, img.h, {w, h}, rot, img.fmt);
        dev.end();
    }
    dev.waitIdle();
    img.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    Bytes px = dev.readImage(img, 4);
    writePng(out, int(w), int(h), px.data());
    logf("wrote %s in %.1f s, validation errors: %d", out, nowSeconds() - t0, dev.validationErrors);
    dev.destroyImage(img);
}

// ------------------------------------------------------------------------------- the real game, played by a script
struct Player {
    gfx::Device& dev;
    Renderer& R;
    uint32_t w, h;
    gfx::Image img;
    Game G;
    SceneView v;
    audio::Mixer mixer;
    std::vector<float> heardL;                   // everything that came out of the loudspeakers, for a look at the levels
    float loud = 0, peak = 0;
    double energy = 0;
    std::map<int, vec2> fingers;
    double cpu = 0, worst = 0, simulated = 0;
    int frames = 0, said = 0, noises = 0;
    std::map<int, int> heard;
    bool ok = true;

    Player(gfx::Device& d, Renderer& r, uint32_t W, uint32_t H, uint64_t seed) : dev(d), R(r), w(W), h(H) {
        img = dev.image({w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT});
        R.resize(w, h);
        G.init(&R, seed);
        G.resize(float(w), float(h));
        G.begin();
        if (G.bank.ready()) mixer.open(&G.bank, false, getenv("KESHII_MUTE") ? nullptr : &G.takes, &G.words);
    }
    void listen(const Fx& fx) {
        if (!G.bank.ready()) return;
        mixer.frame(fx.sounds, G.hearing());
        float buf[1600];
        mixer.render(buf, 800);
        for (float x : buf) peak = std::max(peak, std::fabs(x)), energy += double(x) * double(x);
        if (getenv("KESHII_WAV")) heardL.insert(heardL.end(), buf, buf + 1600);
    }
    void saveSound(const char* path) {
        if (heardL.empty()) return;
        std::ofstream f(path, std::ios::binary);
        auto u32 = [&](uint32_t x) { f.write(reinterpret_cast<char*>(&x), 4); };
        auto u16 = [&](uint16_t x) { f.write(reinterpret_cast<char*>(&x), 2); };
        uint32_t n = uint32_t(heardL.size() * 2);
        f << "RIFF", u32(36 + n), f << "WAVEfmt ", u32(16), u16(1), u16(2), u32(48000), u32(192000), u16(4), u16(16), f << "data", u32(n);
        for (float x : heardL) u16(uint16_t(int16_t(x * 32767)));
    }
    void draw(bool full) {
        if (!full && getenv("KESHII_BLIND")) return;           // long runs
        const float rot[4] = {1, 0, 0, 1};
        v.filmOnly = !full;
        dev.begin();
        R.draw(v, img.view, img.h, {w, h}, rot, img.fmt);
        dev.end();
    }
    float pace = 0;
    void step(bool full = false) {
        Fx fx;
        const float dt = pace > 0 ? pace : 1.f / 60;
        double t0 = nowSeconds();
        G.frame(dt, v, fx, [&](int id) { return mixer.mouth(id); });
        double t = nowSeconds() - t0;
        cpu += t, worst = std::max(worst, t), frames++, simulated += dt;
        for (const SoundReq& s : fx.sounds) {
            if (s.id == Snd::Count) {
                said++;
                if (s.line && getenv("KESHII_TALK")) logf("  %6.1f s  %3d %s", simulated, s.who, s.line->text.c_str());
                if (s.line || s.clip < 0 || size_t(s.clip) >= size_t(G.bank.size())) continue;
                const audio::Clip& c = G.bank[s.clip];
                if (getenv("KESHII_TALK")) logf("  %6.1f s  %3d %s %d gain %.2f pitch %.2f %.1f s", simulated, s.who, c.kind == audio::CRY ? "cries" : "says", c.id, s.gain, s.pitch, c.sec);
            } else noises++, heard[int(s.id)]++;
        }
        listen(fx);
        if (full || !v.splats.empty() || !v.clearTiles.empty() || !v.tileFlow.empty() || !v.lays.empty()) draw(full);
    }
    void wait(float s) { for (int n = std::max(1, int(s * 60)); n > 0; n--) step(); }
    // How much everybody in sight trembles, frame by frame, as seen through the present lens. Frame times vary as on a phone.
    void jitter(float s, float fps = 120) {
        struct Track { std::vector<vec2> p; float mm = 0; std::vector<vec3> q; };
        std::map<int, Track> all;
        Rng r(5);
        for (float t = 0; t < s;) {
            pace = (1.f / fps) * (r.chance(0.06f) ? 2.f : r.range(0.93f, 1.07f)), t += pace;
            step();
            Stage& g = G.stage();
            for (auto& a : g.actors) {
                if (a->hidden || a->held || a->body < 0) continue;
                vec2 k;
                const vec3 w = body::restToWorld(a->g, {0, 55, 8});       // as it is drawn, bent and stretched
                if (!G.project(w, k) || k.x < 0 || k.x > G.aspect() || k.y < 0 || k.y > 1) continue;
                all[a->e.id].p.push_back(k), all[a->e.id].q.push_back(w);
            }
        }
        pace = 0;
        logf("jitter: lens %.3f", G.cam.tanX);
        for (auto& [id, k] : all) {
            const int n = int(k.p.size()), m = 6;
            if (n < 40) continue;
            // what is left when the slow part is taken away
            double sx = 0, sy = 0, wy = 0, wh = 0;
            float top = 0;
            int c = 0;
            for (int i = m; i < n - m; i++) {
                vec2 mean{};
                vec3 mw{};
                for (int j = -m; j <= m; j++) mean = mean + k.p[size_t(i + j)], mw += k.q[size_t(i + j)];
                const vec2 d = k.p[size_t(i)] - mean * (1.f / float(2 * m + 1));
                const vec3 e = k.q[size_t(i)] - mw / float(2 * m + 1);
                sx += double(d.x) * d.x, sy += double(d.y) * d.y, wy += double(e.y) * e.y, wh += double(e.x) * e.x + double(e.z) * e.z, top = std::max(top, std::fabs(d.y)), c++;
            }
            const Actor* a = G.stage().find(id);
            const float px = 1280;
            // how often it turns round between up and down, by more than a tenth of a millimetre at a time
            int turns = 0;
            for (int i = 1; i + 1 < n; i++) {
                const float u = k.q[size_t(i)].y - k.q[size_t(i - 1)].y, w = k.q[size_t(i + 1)].y - k.q[size_t(i)].y;
                if (u * w < 0 && std::min(std::fabs(u), std::fabs(w)) > 0.0001f) turns++;
            }
            logf("  %4d: %5.1f turns/s %6.2f px across %6.2f px up and down (worst %6.1f) | world %.4f mm up, %.4f mm aside | place %d lying %d asleep %d v %.4f w %.3f gait %d act %d", id, float(turns) / s, std::sqrt(sx / c) * px, std::sqrt(sy / c) * px, top * px, std::sqrt(wy / c) * 1000, std::sqrt(wh / c) * 1000,
                 a ? int(a->place) : -1, a ? int(a->lying) : -1, a && a->body >= 0 ? int(G.stage().phys.bodies[size_t(a->body)].asleep) : -1, a && a->body >= 0 ? length(G.stage().phys.bodies[size_t(a->body)].v) : 0, a && a->body >= 0 ? length(G.stage().phys.bodies[size_t(a->body)].w) : 0, a ? int(a->gait.kind) : 0, a ? int(a->order.act) : 0);
        }
    }
    void shot(const std::string& name) {
        step(true);
        dev.waitIdle();
        img.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        Bytes px = dev.readImage(img, 4);
        writePng(name.c_str(), int(w), int(h), px.data());
        logf("%7.1f s  %s", simulated, name.c_str());
    }
    // Names of places on the screen.
    vec2 at(const std::string& what) {
        vec2 p{-1, -1};
        const float A = G.aspect();
        auto body = [&](const Actor& a) { G.project(G.stage().boxOf(a).c + vec3{0, 0.006f, 0}, p); };
        if (what[0] == '#') { p = G.buttonPos(atoi(what.c_str() + 1)); }
        else if (what == "belt") {
            const Actor* best = nullptr;
            for (auto& a : G.factory.actors) if (a->place == mind::AT_BELT && (!best || G.factory.foot(*a).x > G.factory.foot(*best).x)) best = a.get();
            if (best) body(*best);
        } else if (what == "table") G.project({0, 0.036f + 0.036f, 0}, p);
        else if (what == "tray") G.project(TRAY + vec3{0, 0.034f, 0}, p);
        else if (what == "chute") G.project(CHUTE + vec3{0, 0.04f, 0}, p);
        else if (what == "scrap") G.project({-0.135f, 0.12f, -0.345f}, p);
        else if (what == "carton") G.project(STAND_AT + STAND * vec3{0, 0.04f, 0}, p);
        else if (what.rfind("cartonat", 0) == 0) {             // cartonat<x>/<y>/<z>: millimetres from its middle, z towards its lid
            vec3 q;
            sscanf(what.c_str() + 8, "%f/%f/%f", &q.x, &q.y, &q.z);
            G.project(STAND_AT + STAND * (q * 0.001f), p);
        }
        else if (what.rfind("deskat", 0) == 0) {               // deskat<x>/<z>: millimetres on the desk at home
            float x = 0, z = 0;
            sscanf(what.c_str() + 6, "%f/%f", &x, &z);
            spot = {x * 0.001f, DESK_Y, z * 0.001f}, G.project(spot + vec3{0, lifted, 0}, p);
        }
        else if (what == "press") G.project(PRESS + vec3{0, 0.04f, 0}, p);
        else if (what == "ram") G.project(PRESS + vec3{0.02f, 0.20f, 0}, p);
        else if (what == "lift") G.project(LIFT + vec3{0, 0.04f, 0}, p);
        else if (what == "plug") G.project(G.plugP_, p);
        else if (what == "socket") G.project(SOCKET, p);
        else if (what == "heater") G.project(HEATER_AT + vec3{0, 0.05f, 0}, p);
        else if (what == "pod") G.project(G.stage().podP + vec3{0, POD_H.y, 0}, p);
        else if (what == "paper") G.project(SHEET + vec3{0, 0.03f, 0}, p);
        else if (what == "blade") { if (G.snip.id) G.project(G.bladeSpot_, p); }
        else if (what == "grip") { if (G.snip.id) G.project(G.bladeGrip_, p); }
        else if (what.rfind("arm", 0) == 0) {
            int side = what[3] == 'R', n = atoi(what.c_str() + 4);
            for (auto& a : G.stage().actors) if (!a->held && !a->e.dead && n-- == 0) { G.project(a->arms[side].e, p); break; }
        }
        else if (what == "board") { vec3 b; quat q; if (G.board(G.stage(), b, q)) G.project(b + vec3{0, 0.06f, 0}, p); }
        else if (what == "door") G.project({0, 0.05f, G.tankSize().z * 0.5f}, p);
        else if (what == "bin") G.project(HOME_BIN + vec3{0, 0.12f, 0}, p);
        else if (what == "web") G.project(WEB_AT, p);
        else if (what == "hole") G.project(G.pit.den.at + vec3{0, 0.02f, 0}, p);
        else if (what == "gap") G.project({0.465f, 0.045f, -0.54f}, p);
        else if (what == "tank") G.project({0, 0.03f, 0}, p);
        else if (what.rfind("slot", 0) == 0) {
            for (auto& a : G.factory.actors) if (a->place == mind::AT_TRAY && a->slot == atoi(what.c_str() + 4)) body(*a);
        } else if (what.rfind("best", 0) == 0) {
            const Actor* b = nullptr;
            for (auto& a : G.factory.actors) if (a->place == mind::AT_TRAY && (!b || a->e.score() > b->e.score())) b = a.get();
            if (b) body(*b);
        } else if (what.rfind("any", 0) == 0) {
            int n = atoi(what.c_str() + 3);
            for (auto& a : G.stage().actors) if (!a->held && !a->e.dead && n-- == 0) { body(*a); break; }
        } else if (what == "corpse") {
            for (auto& a : G.stage().actors) if (a->e.dead) { body(*a); break; }
        } else if (what.rfind("bit", 0) == 0) {
            if (!G.stage().bits.empty()) G.project(G.stage().phys.bodies[size_t(G.stage().bits[0].body)].p, p);
        } else if (what.rfind("sleeve", 0) == 0) {
            if (!G.stage().loose.empty()) G.project(G.stage().phys.bodies[size_t(G.stage().loose[0].body)].p, p);
        } else {
            float x = 0, y = 0;
            if (sscanf(what.c_str(), "%f,%f", &x, &y) == 2) p = {x < 1.0001f && x > -1 ? x * A : x, y};
        }
        if (p.x < 0) logf("no such place on the screen: %s", what.c_str());
        return p;
    }
    vec3 spot;                     // the last place on the desk that was named
    float lifted = 0;              // the finger holds the middle of what it carries, not its foot
    void put(int f, int ph, vec2 p) { fingers[f] = p, G.touch(f, ph, p.x * float(h), p.y * float(h)); }
    void slide(int f, vec2 to, float sec) {
        vec2 a = fingers[f];
        int n = std::max(1, int(sec * 60));
        for (int i = 1; i <= n; i++) put(f, 1, a + (to - a) * smooth(0, 1, float(i) / float(n))), step();
    }
    void tap(vec2 p) { put(0, 0, p), wait(0.05f), put(0, 2, p), wait(0.05f); }
    bool carry(vec2 a, vec2 b, float sec = 0.35f) {
        if (a.x < 0 || b.x < 0) return false;
        put(0, 0, a), wait(0.05f), slide(0, b, sec), wait(0.25f), put(0, 2, fingers[0]), wait(0.35f);
        return true;
    }
    // Turns the head with a finger until the place stands well inside the picture.
    void face(const std::string& what) {
        for (int k = 0; k < 6; k++) {
            vec3 w = what == "carton" ? STAND_AT + STAND * vec3{0, 0.04f, 0} : what == "belt" ? BELT_END : what == "lift" ? LIFT : what == "press" ? PRESS : what == "tray" ? TRAY : what == "chute" ? CHUTE : vec3{0, 0.05f, 0};
            vec3 r = w - G.cam.pos;
            float yaw = std::atan2(r.x, -r.z), pitch = std::asin(r.y / length(r)), dy = yaw - G.eye_.yaw, dp = pitch - G.eye_.pitch;
            if (std::fabs(dy) < 0.10f && std::fabs(dp) < 0.15f) return;
            vec2 a = empty(), d{clampf(-dy * 0.8f, -0.5f, 0.5f), clampf(dp * 0.8f, -0.3f, 0.3f)};
            put(0, 0, a), wait(0.03f), slide(0, a + d, 0.25f), wait(0.15f), put(0, 2, fingers[0]), wait(0.15f);
        }
    }
    // Somewhere on the screen with nothing under it.
    vec2 empty() {
        for (int i = 0; i < 400; i++) {
            vec2 p{(0.35f + 0.3f * float(i % 20) / 20) * G.aspect(), 0.12f + 0.7f * float(i / 20) / 20};
            vec3 o, d;
            G.ray(p, o, d);
            if (!G.buttonAt(p) && !G.stage().pick(o, d, 0.02f).kind) return p;
        }
        return {0.5f * G.aspect(), 0.1f};
    }
    void state() {
        static const char* PH[] = {"work", "result", "phone", "home", "hospital"};
        logf("%7.1f s  %s view %d day %d money %d food %.0f drink %.0f | belt %d tray %d packed %d boxes %d parcels %d | line %d pit %d home %d pocket %d | bits %d loose %d drops %d flies %d | suspicion %.2f fines %d | said %d noises %d | cpu %.2f ms avg %.2f max",
             simulated, PH[int(G.phase)], int(G.view()), G.day, G.money, G.food, G.drink, int(std::count_if(G.factory.actors.begin(), G.factory.actors.end(), [](auto& a) { return a->place == mind::AT_BELT; })), G.trayCount(), G.packed(), G.tally.boxes, int(G.parcels.size()),
             int(G.factory.actors.size()), int(G.pit.actors.size()), int(G.home.actors.size()), int(G.pocket.size()), int(G.stage().bits.size()), int(G.stage().loose.size()), int(v.strands.size()), int(G.stage().flies.size()), G.suspicion, G.tally.fines(), said, noises, cpu / std::max(frames, 1) * 1000, worst * 1000);
        logf("            %s", G.inside().c_str());
        for (const Crumbs& c : G.stage().crumbs) logf("            crumbs %.2f ml at %.3f %.3f %.3f %s", c.ml, c.p.x, c.p.y, c.p.z, c.food ? "food" : c.black ? "black" : "white");
        if (G.jarWhite + G.jarBlack + G.feederWhite + G.feederBlack > 0) logf("            jars %.2f %.2f feeder %.2f %.2f", G.jarWhite, G.jarBlack, G.feederWhite, G.feederBlack);
        logf("            sound peak %.2f rms %.3f", peak, std::sqrt(energy / std::max(frames, 1) / 1600));
        worst = cpu = 0, frames = 0, peak = 0, energy = 0;
    }
    void who() {
        Stage& s = G.stage();
        for (const Strand& k : v.strands) logf("  strand %.3f %.3f %.3f r %.4f -> %.3f %.3f %.3f r %.4f", k.a.x, k.a.y, k.a.z, k.ra, k.b.x, k.b.y, k.b.z, k.rb);
        for (auto& a : s.actors) {
            vec3 f = s.foot(*a), b = s.phys.bodies[size_t(a->body)].p;
            const mind::Mind& m = a->e.mind;
            logf("  %3d place %d slot %2d foot %.3f %.3f %.3f body %.3f %.3f %.3f up %.2f %s%s%s act %d dmg %.2f blood %.2f | fear %.2f panic %.2f anger %.2f rage %.2f shame %.2f joy %.2f sad %.2f despair %.2f pain %.2f res %.2f", a->e.id, int(a->place), a->slot, f.x, f.y, f.z, b.x, b.y, b.z, a->upAxis.y, a->lying ? "lying " : "", a->held ? "held " : "", a->e.dead ? "dead " : "", int(a->a.act[0]), a->e.damage(), a->e.blood,
                 m.emo[mind::FEAR], m.emo[mind::PANIC], m.emo[mind::ANGER], m.emo[mind::RAGE], m.emo[mind::SHAME], m.emo[mind::JOY], m.emo[mind::SADNESS], m.emo[mind::DESPAIR], m.painTotal(), m.resistance());
            if (m.ordeal.kind != mind::Ache::None || m.swoon > 0) logf("        ache %d tier %d %.1f of %.1f s force %.2f torment %.2f swoon %.1f | mien %d awake %.2f shock %.2f", int(m.ordeal.kind), m.ordeal.tier(), m.ordeal.t, m.ordeal.span, m.ordeal.force, m.torment, m.swoon, int(a->a.mien), m.phys[mind::AWAKE], m.phys[mind::SHOCK]);
        }
    }
    // Inspects, sorts and packs one box the way a player would.
    bool box() {
        for (int again = 0; again < 4 && G.packed() < 10; again++) fill();      // some of them get up and walk off: then others are fetched
        if (G.packed() < 10) { logf("only %d in the box", G.packed()); return false; }
        const int before = G.tally.boxes;
        for (int again = 0; again < 3 && G.tally.boxes == before; again++) {      // the flap down, the tape across; an arm in the way, and once more
            if (again) logf("the box is not shut yet: lid %.2f shut %d tape %.2f", G.carton.lid, int(G.carton.shut), G.carton.tape), wait(1), face("carton");
            vec2 a, b;
            G.project(STAND_AT + STAND * vec3{0, 0.03f, -0.09f}, a);
            if (!G.carton.shut) put(0, 0, a), wait(0.05f), slide(0, a + vec2{0, 0.42f}, 0.5f), put(0, 2, fingers[0]), wait(0.4f);
            G.project(STAND_AT + STAND * vec3{-0.08f, 0.03f, 0}, a), G.project(STAND_AT + STAND * vec3{0.08f, 0.03f, 0}, b);
            put(0, 0, a), wait(0.05f), slide(0, a + vec2{0.55f, 0}, 0.6f), put(0, 2, fingers[0]), wait(1.6f);
        }
        return G.tally.boxes == before + 1;
    }
    void fill() {
        for (int guard = 0; guard < 60 && G.trayCount() < 15 && G.trayCount() + G.packed() < 10 + G.packed(); guard++) {
            if (G.view() != View::Bench) tap(G.buttonPos(B_BELOW)), wait(1.2f);
            face("belt");
            vec2 p = at("belt");
            if (p.x < 0) { wait(0.5f); continue; }
            carry(p, at("tray"));
        }
        int tray = G.trayCount();
        face("carton");
        for (int guard = 0; guard < 30 && G.packed() < 10 && G.trayCount() > 0; guard++) carry(at("best"), at("carton"));
        logf("packed %d of %d", G.packed(), tray);
    }
    // Somebody who does anything at all, for so many seconds: taps, drags, two fingers, things carried about, saving and going on from there.
    bool soak(float seconds, uint64_t seed) {
        Rng r(seed);
        const float end = float(simulated) + seconds;
        float saved = float(simulated), told = saved;
        const double t0 = nowSeconds();
        auto any = [&] { return vec2{r.range(0.02f, G.aspect() - 0.02f), r.range(0.05f, 0.97f)}; };
        while (float(simulated) < end) {
            const float w = r.f();
            if (w < 0.30f) tap(any());
            else if (w < 0.58f) carry(any(), any());
            else if (w < 0.66f) { put(0, 0, any()), put(1, 0, any()), wait(0.05f), slide(0, any(), r.range(0.2f, 1)), slide(1, any(), r.range(0.2f, 1)), put(0, 2, fingers[0]), put(1, 2, fingers[1]), wait(0.05f); }
            else if (w < 0.72f) { put(0, 0, any()), wait(r.range(0.5f, 3)), put(0, 2, fingers[0]), wait(0.05f); }
            else if (w < 0.74f && G.stage().site == FACTORY) box();
            else wait(r.range(0.3f, 5));
            for (const Stage* q : {&G.factory, &G.pit, &G.home}) for (auto& a : q->actors) if (a->body >= 0) if (const vec3 p = q->phys.bodies[size_t(a->body)].p; !(len2(p) < 1e8f)) { logf("SOAK: %d is nowhere", a->e.id); return false; }
            if (float(simulated) - saved > 240) { saved = float(simulated); if (!G.save() || !(G.resume() || G.load())) { logf("SOAK: cannot go on from what was saved"); return false; } }
            if (float(simulated) - told > 300) told = float(simulated), logf("soak: %.0f s played in %.0f s, place %d, day %d, %d alive", simulated, nowSeconds() - t0, G.stage().site, G.day, G.souls());
        }
        return true;
    }
    void run(std::istream& in, const std::string& dir) {
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream s(line);
            std::string c, x, y;
            float t = 0.3f;
            if (!(s >> c) || c[0] == '/') continue;
            if (c == "wait") s >> t, wait(t);
            else if (c == "shot") s >> x, shot(dir + "/" + x + ".png");
            else if (c == "state") state();
            else if (c == "gauge") {                                          // what the picture costs, part by part, as on the pause screen
                static constexpr const char* WHAT[] = {"town and works", "erasers", "faces", "things", "sun", "shade", "glow", "wet", "the rest"};
                constexpr int N = Game::Gauge::N;
                s >> x, step(true), G.gauge.start(), G.gauge.run = 4 * (N + 1);
                while (G.gauge.run > 0) {
                    const int k = --G.gauge.run % (N + 1);
                    R.without = k ? 1u << (k - 1) : 0, dev.tag = uint32_t(k) + 1, draw(true), dev.waitIdle();
                    if (const uint32_t n = dev.gpuTag) G.gauge.ms[n - 1] += dev.gpuMs, G.gauge.n[n - 1]++;
                }
                R.without = 0, dev.tag = 0, G.gauge.end(0, 0);
                std::string l;
                for (int i = 0; i <= N; i++) l += std::string(WHAT[i]) + " " + std::to_string(lround(G.gauge.share[i])) + ", ";
                logf("COST %s: %.0f ms; %s", x.c_str(), double(G.gauge.whole), l.c_str());
            }
            else if (c == "jitter") {
                float fps = 120;
                s >> t;
                if (!(s >> fps)) fps = 120;
                jitter(t, fps);
            }
            else if (c == "packed") {                      // everybody who counts as packed lies on the open side, in its place
                int n = 0, want = 0, wrong = 0;
                s >> want;
                for (auto& a : G.factory.actors) {
                    if (a->place != mind::AT_BOX || a->held) continue;
                    vec3 f; quat q;
                    G.boxSlot(a->slot, f, q);
                    const vec3 b = G.factory.phys.bodies[size_t(a->body)].p;
                    const float up = dot(b - STAND_AT, STAND.c[1]), off = length(b - f - rotate(q, a->e.centre() * 0.001f));
                    n++, wrong += up < 0.002f || off > 0.03f;
                    logf("  packed %d in %d: %.1f mm on the open side, %.1f mm from its place", a->e.id, a->slot, up * 1000, off * 1000);
                }
                if (n < want || wrong) logf("CARTON WRONG: %d packed, %d wanted, %d not in their place", n, want, wrong), ok = false;
            }
            else if (c == "fire") {                        // does the shot arrive where the finger is?
                lifted = 0, s >> x;
                const vec2 a = at(x);
                if (a.x < 0) continue;
                const int had = G.pellets;
                put(0, 0, a), wait(0.12f), put(0, 2, a), wait(0.05f);
                const float off = length(G.struckAt() - spot) * 1000;
                logf("  shot at %s: %.1f mm off%s", x.c_str(), off, had == G.pellets ? ", NOT FIRED" : "");
                if (off > 6 || had == G.pellets) ok = false, logf("SHOT WRONG");
                wait(0.6f);
            }
            else if (c == "place") {                       // carries somebody to a spot on the desk and lets go: does it stand there?
                s >> x >> y;
                lifted = 0;
                const vec2 a = at(x);
                Actor* w = nullptr;
                float best = 1e9f;
                for (auto& q : G.stage().actors) { vec2 k; if (!q->held && !q->e.dead && G.project(G.stage().boxOf(*q).c + vec3{0, 0.006f, 0}, k) && length(k - a) < best) best = length(k - a), w = q.get(); }
                if (a.x < 0 || !w || best > 60) { logf("nobody to carry"), ok = false; continue; }
                lifted = 0.038f;
                const vec2 b0 = at(y);
                put(0, 0, a), wait(0.05f), slide(0, b0, 0.5f), wait(0.3f), slide(0, at(y), 0.1f), wait(0.3f), put(0, 2, fingers[0]), wait(0.32f);
                const vec3 f = G.stage().foot(*w);
                const float off = length(vec3{f.x - spot.x, f.y - spot.y, f.z - spot.z}) * 1000;
                logf("  %d set down at %s: %.1f mm off (%.0f %.0f %.0f)", w->e.id, y.c_str(), off, f.x * 1000, f.y * 1000, f.z * 1000);
                if (off > 12) ok = false, logf("PLACE WRONG");
            }
            else if (c == "who") who();
            else if (c == "tap") s >> x, tap(at(x));
            else if (c == "carry") {
                s >> x >> y >> t;
                vec2 a = at(x);
                if (a.x < 0) { logf("could not carry %s to %s", x.c_str(), y.c_str()); continue; }
                put(0, 0, a), wait(0.05f);
                slide(0, at(y), t), wait(0.5f), slide(0, at(y), 0.15f), wait(0.25f), slide(0, at(y), 0.05f), put(0, 2, fingers[0]), wait(0.35f);
            }
            else if (c == "down") { int f; s >> f >> x; put(f, 0, at(x)), wait(0.05f); }
            else if (c == "move") { int f; s >> f >> x >> t; slide(f, at(x), t); }
            else if (c == "shift") { int f; vec2 d; s >> f >> d.x >> d.y >> t; slide(f, fingers[f] + d, t); }
            else if (c == "up") { int f; s >> f; put(f, 2, fingers[f]), wait(0.05f); }
            else if (c == "flick") { int f; vec2 d; s >> f >> d.x >> d.y; for (int i = 0; i < 6; i++) put(f, 1, fingers[f] + d * (1.f / 60)), step(); put(f, 2, fingers[f]), step(); }
            else if (c == "kill") { int id = 0; s >> id; auto& q = G.stage(); if (id < int(q.actors.size())) { Fx fx; q.kill(*q.actors[size_t(id)], fx); } }
            else if (c == "maim") {                        // maim <index> eye|holes|band|rob|arm <kind>|act <n>
                int id = 0, k = 0; s >> id >> x >> k;
                auto& q = G.stage();
                if (id < 0) for (size_t i = 0; i < q.actors.size(); i++) if (q.actors[i]->place == mind::AT_TABLE || q.actors[i]->e.id == q.focus) id = int(i);      // whoever is on the table
                if (id < 0 || id >= int(q.actors.size())) continue;
                Actor& a = *q.actors[size_t(id)];
                if (x == "eye") a.e.blind(k);
                if (x == "holes") for (vec3 p : {vec3{6, 30, 8}, vec3{-7, 20, 8}, vec3{2, 12, 8}}) a.e.gouge(p, 1.6f, true), a.e.sleeve.pierce(p, 1.5f), q.refit(a);
                if (x == "band") a.e.bind({0, 52, 8}, 3, 9), a.e.bind({4, 26, 8}, 7, 8), a.e.band[0].soak = 0.7f, a.e.band[1].soak = 0.3f;
                if (x == "gash") a.e.slash({-4, 34, 8}, {0, 0, 1}, normalize(vec3{0.5f, 1, 0}), 8, 4.5f), a.e.slash({6, 60, 8}, {0, 0, 1}, normalize(vec3{1, 0.3f, 0}), 5, 3);
                if (x == "cut") { Fx fx; q.sever(a, normalize(vec3{0.35f, 1, 0.1f}), 56, 1, fx); }
                if (x == "strip") { Fx fx; q.strip(a, fx, true); }
                if (x == "pain") q.feel(a, k == 0 ? mind::S_CUT : k == 1 ? mind::S_STABBED : mind::S_TEAR, 1, -1, q.shoulder(a), k == 2 ? mind::P_ARM_L : mind::P_BELLY);
                if (x == "dirt") a.e.dirt = 0.1f * float(k), a.e.wear = 0.1f * float(k), a.e.sleeve.dirt = a.e.sleeve.wear = a.e.sleeve.crumple = 0.1f * float(k);
                if (x == "rob") a.e.sleeve.lost = 14;
                if (x == "arm") { Thing& t = q.put(Thing::Kind(k), q.foot(a) + vec3{0, 0.05f, 0}, {}); a.item = t.id, t.holder = a.e.id; }
                if (x == "thing") q.put(Thing::Kind(k), q.foot(a) + vec3{0.03f, 0.02f, 0.02f}, {});
                if (x == "act") a.order = {Act(k), q.foot(a) + vec3{0, 0.04f, 0.08f}, 1, 9}, a.think = 9;
            }
            else if (c == "cut") {                         // the one on the table, at this height (mm); the smaller part goes
                float y = 20;
                s >> y;
                for (auto& q : G.stage().actors)
                    if (Fx fx; q->place == mind::AT_TABLE) { G.stage().sever(*q, normalize(vec3{0.12f, y < 35 ? -1.f : 1.f, 0.1f}), y < 35 ? -y : y, 1, fx); break; }
            }
            else if (c == "folk") {                          // folk <who> <how far> <from where, degrees round them; 0: from the front> <height of the eye>
                size_t i; float d, a, h; s >> i >> d >> a >> h;
                if (i >= G.home.folk.size()) continue;
                const Folk& f = G.home.folk[i];
                printf("folk %zu at %.1f %.1f\n", i, f.w.p.x, f.w.p.z);
                const float y = f.w.yaw + a * PI / 180;
                Viewpoint e;
                e.p = f.w.p + vec3{std::sin(y) * d, h, std::cos(y) * d};
                const vec3 q = f.w.p + vec3{0, 0.52f * f.tall, 0} - e.p;
                e.yaw = std::atan2(q.x, -q.z), e.pitch = std::atan2(q.y, std::hypot(q.x, q.z));
                G.stand(e), wait(0.02f);
                printf("folk %zu at %.1f %.1f, %.2f m/s, mood %d\n", i, f.w.p.x, -f.w.p.z, f.w.v, f.mood);
            }
            else if (c == "stand") { Viewpoint e; s >> e.p.x >> e.p.y >> e.p.z >> e.yaw >> e.pitch; G.stand(e), wait(0.1f); }      // in the coordinates of the world, radians
            else if (c == "near") { Viewpoint e; s >> e.p.x >> e.p.y >> e.p.z >> e.yaw >> e.pitch, e.p += ORIGIN[G.site_], G.stand(e), wait(0.1f); }      // ... of the stage
            else if (c == "soak") { uint64_t k; s >> t >> k; const bool fine = soak(t, k); logf("soak %d: %s after %.0f s", int(k), fine ? "ok" : "WRONG", simulated), ok &= fine; }
            else if (c == "inside") {                      // inside <how far, m> <up, m>: before the newest cut of somebody that shows its inside
                float d, up; s >> d >> up;
                auto& q = G.stage();
                bool found = false;
                for (auto& a : q.actors) for (const vec4& w : a->g.cut) {
                    const vec3 n{w.x, w.y, w.z};
                    if (found || len2(n) < 0.5f) continue;
                    vec3 m{0, 36, 0};
                    m += n * (w.w - dot(n, m)), m.x = clampf(m.x, -10, 10), m.y = clampf(m.y, 4, 66), m.z = clampf(m.z, -5, 5);
                    const vec3 at = q.restToWorld(*a, m), out = normalize(body::dirWorld(a->g, n));
                    if (out.y < -0.5f) continue;
                    Viewpoint e;
                    e.p = at + out * d + vec3{0.001f, up, 0};
                    const vec3 l = at - e.p;
                    e.yaw = std::atan2(l.x, -l.z), e.pitch = std::atan2(l.y, std::hypot(l.x, l.z)), e.p += ORIGIN[G.site_], G.stand(e), found = true;
                }
                printf("inside: %d\n", found), wait(0.05f);
            }
            else if (c == "zoo") { int k, n, up; s >> k >> n >> up; G.home.zoo(k, n, G.eye_.p, G.eye_.yaw, up), step(); }      // zoo <first kind> <how many> <0 standing, 1 in the air>
            else if (c == "by") {                          // by <index> <how far, m> <from where, degrees round it; 0: from its front> <height of the eye above its middle, m>
                size_t i; float d, a, h; s >> i >> d >> a >> h;
                auto& q = G.stage();
                if (i >= q.actors.size()) continue;
                const Actor& k = *q.actors[i];
                const vec3 mid = q.restToWorld(k, {0, 40, 0}), to = normalize(vec3{body::dirWorld(k.g, {0, 0, 1}).x, 1e-4f, body::dirWorld(k.g, {0, 0, 1}).z});
                const float y = std::atan2(to.x, to.z) + a * PI / 180;
                Viewpoint e;
                e.p = mid + vec3{std::sin(y) * d, h, std::cos(y) * d};
                const vec3 l = mid - e.p;
                e.yaw = std::atan2(l.x, -l.z), e.pitch = std::atan2(l.y, std::hypot(l.x, l.z)), e.p += ORIGIN[G.site_];
                G.stand(e), wait(0.05f);
            }
            else if (c == "face") s >> x, face(x);
            else if (c == "look") {                        // one finger on nothing, by so much of the screen
                vec2 d, a = empty();
                s >> d.x >> d.y >> t;
                put(0, 0, a), wait(0.03f), slide(0, a + d, t), put(0, 2, fingers[0]), wait(0.05f);
            }
            else if (c == "pinch") {                       // two fingers around a place, apart by a factor
                float k = 2;
                s >> x >> k >> t;
                vec2 m = at(x);
                float r = k > 1 ? 0.10f : 0.36f;
                put(0, 0, m - vec2{r, 0}), wait(0.02f), put(1, 0, m + vec2{r, 0}), wait(0.02f);
                int n = std::max(1, int(t * 60));
                for (int i = 1; i <= n; i++) { float q = r * lerp(1.f, k, float(i) / float(n)); put(0, 1, m - vec2{q, 0}), put(1, 1, m + vec2{q, 0}), step(); }
                put(0, 2, fingers[0]), put(1, 2, fingers[1]), wait(0.05f);
            }
            else if (c == "box") { int n = 1; s >> n; for (int i = 0; i < n; i++) if (!box()) logf("box %d went wrong", i), ok = false; }
            else if (c == "set") {
                s >> x >> t;
                if (x == "money") G.money = int(t);
                else if (x == "age" || x == "pitage") {
                    Stage& q = x == "age" ? G.factory : G.pit;
                    R.resetFilm(q.site), q.age = t;
                }
                else if (x == "yaw") G.eye_.yaw = t, G.stand(G.eye_);
                else if (x == "pitch") G.eye_.pitch = t, G.stand(G.eye_);
                else if (x == "boxes") G.tally.boxes = int(t);
                else if (x == "jar") G.jarWhite = t;
                else if (x == "coats") G.coats.assign(size_t(t), 2);
                else if (x == "strip") { Fx fx; int k = int(t); for (auto& a : G.stage().actors) if (k-- > 0) a->e.sleeve.pattern = -1, G.stage().refit(*a); }
                else if (x == "trust") { int k = 0; for (auto& a : G.stage().actors) { mind::Trust& h = a->e.mind.hand; h.tie = mind::Tie((k + int(t)) % 7), h.pts = rules::TRUST_AT[int(h.tie)] + 5 + 9 * float(k % 5), a->e.mind.trust = a->e.mind.handWas = 0.12f * float(int(h.tie)), k++; } }
                else if (x == "pellets") G.pellets = int(t);
                else if (x == "house") { int n = 5; s >> n; G.furnish(int(t), n); }
                else if (x == "suspicion") G.suspicion = t;
                else if (x == "crew") {                              // the first five of those at home, or in the pit, are a group of this sort: herd, family, faith, gang
                    Stage& q = G.home.actors.size() > 1 ? G.home : G.pit;
                    int k = 0;
                    for (auto& a : q.actors) if (k++ < 5) { a->gang = q.actors[0]->e.id; auto& m = a->e.mind; if (int(t) == 1) m.trait[mind::EMPATHY] = m.trait[mind::LOYAL] = 0.95f; if (int(t) == 2) m.trait[mind::SUPERSTITIOUS] = 0.98f; if (int(t) == 3) m.trait[mind::DOMINANT] = m.trait[mind::TEMPER] = m.trait[mind::BRAVADO] = 0.95f; }
                }
                else if (x == "clock") G.clock = t;
                else if (x == "tool") G.tool = int(t);
                else if (x == "town") { for (int i = 0; i < int(t); i++) G.home.settle(G.make(0.3f + 0.01f * float(i % 50), 20 + float(i)), (i * 37) % poi::OUTSIDE); logf("%d alive, %d of them in the works", G.souls(), G.inWorks()); }
                else if (x == "gore") {                              // blood in so many places he can see from here, on whatever is there; dried
                    Stage& q = G.stage();
                    int n = 0;
                    for (int k = 0; k < 400 && n < int(t); k++) {
                        vec3 o, d, m;
                        G.ray({(0.12f + 0.76f * std::fmod(float(k) * 0.618f, 1.f)) * G.aspect(), 0.15f + 0.75f * std::fmod(float(k) * 0.755f, 1.f)}, o, d);
                        if (const float f = q.phys.cast(o, d, 5, [](int) { return true; }, &m); f < 5) for (n++; int i : {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}) q.fluids.emit(o + d * f + m * 0.03f + q.rng.dir() * 0.008f, m * -1.2f + q.rng.dir() * 0.25f, 0.0014f, 0, -1);
                    }
                    logf("blood in %d places", n);
                }
                else if (x == "food") G.food = t;
                else if (x == "drink") G.drink = t;
                else if (x == "day") G.day = int(t);
                else if (x == "merit") G.career.merit = t;
                else if (x == "rank") G.career.rank = int(t);
                else if (x == "wish") G.career.wish = uint8_t(t);
                else if (x == "boom") G.career.boom = t;
                else if (x == "glove") G.glove = t;
                else if (x == "audit") G.auditIn = t;
                else if (x == "camera") G.camera = t > 0;
                else if (x == "annex") G.annex = t > 0;
                else if (x == "pod") G.pod = t > 0, G.rebuildTank();
                else if (x == "heater") G.heater = t > 0;
                else if (x == "mop") G.mop = t > 0;
                else if (x == "soap") G.soap = t;
                else if (x == "bales") G.bales = int(t);
                else if (x == "mikans") G.mikans = int(t);
                else if (x == "cups") G.cupsN = G.cupsD = int(t);
                else if (x == "gas") { for (auto& a : G.stage().actors) a->gas = t, a->gasMax = std::min(a->gasMax, t); }
                else if (x == "reel") { Fx fx; G.startReel(fx); logf("the lantern: %s", G.filming().c_str()); }
                else if (x == "bladder") { for (auto& a : G.home.actors) a->bladder = t; }
                else if (x == "feud") {                    // the first two at home: 0 a quarrel, 1 the worst of it
                    Stage& q = G.home;
                    if (q.actors.size() > 1) {
                        Actor &a = *q.actors[0], &b = *q.actors[1];
                        a.e.mind.trait[mind::CRUEL] = 0.95f, a.e.mind.trait[mind::EMPATHY] = 0.05f, a.e.mind.trait[mind::VIGOUR] = 1;
                        will::Offer o;
                        o.deed = t > 0 ? will::D_GRAPPLE : will::D_QUARREL, o.who = b.e.id, o.at = q.foot(b), o.reach = 0.055f, o.value = 1;
                        a.will.begin(o), a.think = 3;
                    }
                }
                else if (x == "dying") { if (G.stage().actors.size() > size_t(t)) { Actor& a = *G.stage().actors[size_t(t)]; a.dying = 12, a.e.blood = rules::BLOOD_FATAL; Fx fx; G.stage().sever(a, normalize(vec3{0.2f, 1, 0.1f}), 58, 1, fx); logf("moments %zu", a.past.size()); } }
                else if (x == "outage") G.outAt = G.clock + t;
                else if (x == "den") { G.pit.den = {t >= 1 ? 2 : 1, {0.090f, 0.001f, -0.6235f}, t}, G.pit.den.shown = 1e9f; for (auto& a : G.pit.actors) a->lore |= L_TUNNEL; }
                else if (x == "spider") { auto& k = G.pit.spider; k = {}, k.there = true, k.p = k.to = WEB_AT, k.web = t; }
                else if (x == "breed") { int k = 0; for (auto& a : G.stage().actors) if (k < 3) a->e.breed = uint8_t(1 + (k++ + int(t)) % 3); }
                else if (x == "twins") { auto a = G.make(0.6f, 300); Fx fx; if (a) G.twins(std::move(a), G.atHome() ? vec3{-0.03f, 0.002f, 0.02f} : vec3{0, 0.002f, 0}, 0, fx); }
                else if (x == "hate") for (auto& a : G.stage().actors) { mind::Mind& m = a->e.mind; m.belief[mind::B_HAND_CRUEL] = 1, m.trust = -0.9f, m.trait[mind::COWARD] = 0.1f, m.trait[mind::DOMINANT] = m.trait[mind::BRAVADO] = 0.8f, m.social = 0.7f; }
                else if (x == "lodge") { for (int i = 0; i < int(t); i++) if (auto a = G.make(0.6f, 300)) a->lodger = a->escapee = true, a->place = mind::AT_LOOSE, G.lodgers.push_back(std::move(a)); G.lodgeT_ = 1; }
                else if (x == "hot") G.home.heat_ = t;
                else if (x == "ajar") { Fx fx; G.home.openDoor(t > 0.5f, fx); G.home.cages[0].latched = false; }
                else if (x == "restless") for (auto& a : G.home.actors) { mind::Mind& m = a->e.mind; m.trait[mind::CURIOUS] = 0.95f, m.need[mind::N_FREEDOM] = 0.9f, m.trait[mind::COWARD] = m.trait[mind::LAZY] = 0.05f, m.phys[mind::AWAKE] = 1; }
                else if (x == "old") {                     // a save as version 0.4 wrote it: does what he owns survive?
                    G.money = 12345, G.noodles = 3, G.house = 2, G.save();
                    const std::string f = g_dataDir + "/save.bin";
                    Bytes b;
                    readFile(f, b);
                    reinterpret_cast<uint32_t*>(b.data())[1] = uint32_t(t), b.resize(b.size() * 2 / 3);
                    writeFileAtomic(f, b.data(), b.size());
                }
                else if (x == "belly") { for (auto& a : G.home.actors) a->belly = t; }
                else if (x == "steal") { for (int i = 0; i < int(t); i++) { auto a = G.make(0.6f, 300); if (a) G.pocket.push_back(std::move(a)); } }
                else if (x == "phase") G.jump(Phase(int(t)));
            } else if (c == "save") ok &= G.save();
            else if (c == "load") { bool r = G.resume() || G.load(); logf("load: %d", r), ok &= r; }
            else logf("unknown command %s", c.c_str());
        }
    }
};
static bool play(gfx::Device& dev, Renderer& R, const char* script, const char* dir, uint32_t w, uint32_t h) {
    Player* p = new Player(dev, R, w, h, 20261228);
    if (!strcmp(script, "-")) p->run(std::cin, dir);
    else { std::ifstream f(script); p->run(f, dir); }
    p->state();
    if (const char* f = getenv("KESHII_WAV")) p->saveSound(f);
    dev.waitIdle();
    logf("validation errors: %d", dev.validationErrors);
    bool ok = p->ok;
    dev.destroyImage(p->img);
    delete p;
    return ok;
}

int main(int argc, char** argv) {
    if (const char* a = getenv("KESHII_ASSETS")) assetDir = a;
    if (const char* a = getenv("KESHII_STEP")) Renderer::least = atoi(a);
    g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
    g_readAsset = [](const char* n, Bytes& o) { return readFile(assetDir + "/" + n, o); };
    g_mapAsset = [](const char* n, size_t& size) -> const uint8_t* {
        const int f = open((assetDir + "/" + n).c_str(), O_RDONLY);
        struct stat st {};
        void* p = f >= 0 && !fstat(f, &st) && st.st_size > 0 ? mmap(nullptr, size_t(st.st_size), PROT_READ, MAP_PRIVATE, f, 0) : MAP_FAILED;
        if (f >= 0) close(f);
        if (p == MAP_FAILED) return nullptr;
        size = size_t(st.st_size);
        return static_cast<const uint8_t*>(p);
    };
    gfx::Device dev;
    dev.init(true, !getenv("KESHII_NOVALIDATE"));
    Renderer r;
    r.init(dev);
    const char* mode = argc > 1 ? argv[1] : "table";
    uint32_t w = argc > 3 ? uint32_t(atoi(argv[3])) : 1386, h = argc > 4 ? uint32_t(atoi(argv[4])) : 640;
    bool ok = true;
    if (!strcmp(mode, "play")) ok = play(dev, r, argc > 5 ? argv[5] : "-", argc > 2 ? argv[2] : ".", w, h);
    else lookdev(dev, r, mode, argc > 2 ? argv[2] : "out.png", w, h);
    r.destroy();
    int bad = dev.validationErrors;
    dev.destroy();
    return bad ? 3 : ok ? 0 : 4;
}
