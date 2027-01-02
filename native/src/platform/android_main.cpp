// The phone: one thread that plays and draws, paced by the display. Java only passes on surfaces, fingers and focus.
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <android/asset_manager_jni.h>
#include <android/native_window_jni.h>
#include <android/performance_hint.h>
#include <android/thermal.h>
#include <jni.h>
#include <sys/prctl.h>
#include <unistd.h>

#include <algorithm>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

#include "game/game.h"
#include "platform/speaker.h"

namespace {
struct Finger { int id, phase; float x, y; };

struct App {
    JavaVM* vm = nullptr;
    jobject activity = nullptr;
    jmethodID buzz = nullptr;
    std::vector<AAssetManager*> assets;                     // the game's own files, then those of the data packages
    std::thread thread;

    std::mutex mu;
    std::condition_variable cv;
    ANativeWindow* window = nullptr;       // the surface wanted
    int w = 0, h = 0;
    float hz = 120;
    uint32_t want = 0, have = 0;           // generations of surfaces
    bool active = false, asleep = true, backWorks = true;
    int backs = 0;
    std::vector<Finger> fingers;

    void run();
} app;

// Picks internal resolution and frame rate so that the graphics chip keeps up without running hot.
// It goes by pictures that come too late, not by how long the chip was at work: the chip slows its clock until it is four fifths busy with
// whatever it is given, so by its own time it never looks idle, and a picture once made coarser would stay coarse for good.
struct Governor {
    // Sixty pictures a second come first (A-80: made for the POCO F7, the pictures need not be as fine as the glass); the room is drawn as fine as
    // that allows and sharpened, signs and numbers are always as fine as the screen. Only when half the size is still too much, fewer pictures.
    struct Rung { float size, fps; };
    static constexpr Rung RUNG[] = {{0.80f, 60}, {0.71f, 60}, {0.63f, 60}, {0.56f, 60}, {0.50f, 60}, {0.50f, 40}};
    static constexpr int LAST = 5;
    int level = 1;
    float best = 120, fps = 60;                 // what the panel can do, what we aim for
    double late = 0, span = 0, calm = 0;        // share of late pictures of the last seconds, seconds watched, seconds without trouble
    double wait = 6, tried = -1;                // seconds of calm before the next finer step; when the last one was taken
    double heatAt = 0;
    bool hot = false;
    float head = 0;
    AThermalManager* heat = AThermal_acquireManager();

    float scale() const { return RUNG[level].size; }
    bool step(int to) { level = to, fps = std::min(best, RUNG[level].fps); return true; }
    // true: the caller has to resize
    bool update(double now, double dt, double gpuMs) {
        if (now > heatAt) {
            heatAt = now + 10;
            const float h = heat ? AThermal_getThermalHeadroom(heat, 10) : 0;
            head = h == h ? h : 0, hot = head > 0.92f;
        }
        const double due = 1.0 / double(fps);
        const bool full = gpuMs > 850 * due;                                   // late, and because of the drawing
        const double k = 1 - std::exp(-dt / 1.2);
        late += ((dt > 1.4 * due && dt < 0.09 && full ? 1.0 : 0.0) - late) * k, span += dt;
        calm = late < 0.03 && !hot ? calm + dt : 0;
        if (span < 1.5) return false;
        if (late > 0.12 || (hot && span > 20)) {
            if (tried > 0 && now - tried < 12) wait = std::min(wait * 3, 300.0);  // the finer step was one too many: not again soon
            tried = -1, late = span = calm = 0;
            return level < LAST && step(level + 1);
        }
        if (calm > wait && level > 0) {
            tried = now, late = span = calm = 0;
            return step(level - 1);
        }
        return false;
    }
};

void App::run() {
    prctl(PR_SET_NAME, "keshii");
    JNIEnv* env = nullptr;
    vm->AttachCurrentThread(&env, nullptr);
    gfx::Device dev;
    Renderer R;
    std::unique_ptr<Game> G;
    audio::Mixer mixer;
    Speaker speaker(mixer);
    Governor gov;
    SceneView v;
    ANativeWindow* cur = nullptr;
    int cw = 0, ch = 0;
    bool resize = false;
    double last = 0, step = 1.0 / 120, owed = 0, buzzedAt = 0, beat = 0, fpsT = 0;
    float buzzed = 0;
    int fpsN = 0, cpuN = 0;
    double cpuSum = 0, longest = 0, cpu0 = 0;
    APerformanceHintSession* hint = nullptr;
    AWorkDuration* work = AWorkDuration_create();
    std::vector<Finger> in;

    for (;;) {
        int back = 0;
        {
            std::unique_lock<std::mutex> l(mu);
            if (have != want) {
                if (dev.surface) dev.destroySurface();
                if (cur) ANativeWindow_release(cur);
                cur = window, window = nullptr, cw = w, ch = h, have = want, resize = true;
                gov.best = hz, gov.step(gov.level);
                cv.notify_all();
                if (!cur) continue;
            } else if (!active || !cur) {
                if (!asleep) {
                    l.unlock();
                    speaker.stop();
                    if (G) G->suspend(), R.settle(), dev.saveCache();
                    l.lock();
                    asleep = true;
                    cv.notify_all();
                }
                cv.wait(l, [&] { return have != want || (active && cur); });
                last = 0;
                continue;
            }
            asleep = false;
            in.swap(fingers), fingers.clear();
            std::swap(back, backs);
        }
        if (!G) {
            double t0 = nowSeconds();
            dev.init(false, false);
            R.init(dev);
            G = std::make_unique<Game>();
            G->init(&R, uint64_t(t0 * 1e6) ^ uint64_t(getpid()) << 32);
            G->begin();
            if (const auto net = G->net(); G->bank.ready()) mixer.open(&G->bank, true, &G->takes, &G->words, net.first, net.second);
            logf("ready after %.2f s", nowSeconds() - t0);
        }
        if (!dev.surface) dev.createSurface(cur);
        if (resize) {
            resize = false;
            dev.waitIdle();
            ANativeWindow_setFrameRateWithChangeStrategy(cur, gov.fps, ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT, ANATIVEWINDOW_CHANGE_FRAME_RATE_ONLY_IF_SEAMLESS);
            R.resize(uint32_t(float(cw) * gov.scale()) & ~1u, uint32_t(float(ch) * gov.scale()) & ~1u);
            G->resize(float(cw), float(ch));
            if (hint) APerformanceHint_closeSession(hint);
            int32_t tid = gettid();
            APerformanceHintManager* m = APerformanceHint_getManager();
            hint = m ? APerformanceHint_createSession(m, &tid, 1, int64_t(0.9e9 / double(gov.fps))) : nullptr;
        }

        // ---- pace: the display blocks us; at half rate we wait for every second refresh ourselves
        if (last > 0 && gov.fps < gov.best * 0.75f) {
            double due = last + 0.93 / double(gov.fps), n = nowSeconds();
            if (due > n) usleep(useconds_t((due - n) * 1e6));
        }
        if (!dev.begin()) { usleep(2000); continue; }
        double now = nowSeconds();
        const bool r90 = dev.swapTransform & VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR, r270 = dev.swapTransform & VK_SURFACE_TRANSFORM_ROTATE_270_BIT_KHR, r180 = dev.swapTransform & VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR;
        const float rot[4] = {r90 || r270 ? 0.f : r180 ? -1.f : 1.f, r90 ? -1.f : r270 ? 1.f : 0.f, r90 ? 1.f : r270 ? -1.f : 0.f, r90 || r270 ? 0.f : r180 ? -1.f : 1.f};
        bool all;
        while (!(all = R.prepare(dev.swapFmt)) && nowSeconds() - now < 0.06) {}
        if (!all) {
            dev.split();
            R.drawProgress(dev.swapViews[dev.swapIndex], dev.swapImages[dev.swapIndex], dev.swapExtent, rot, dev.swapFmt);
            dev.end();
            last = 0;
            continue;
        }
        double real = last > 0 ? std::min(now - last, 0.1) : 1.0 / double(gov.fps);
        last = now;
        // a smooth step that never drifts away from the clock
        step += (real - step) * 0.12, owed = clampf(float(owed + real), -0.1f, 0.1f);
        double dt = std::clamp(step + (owed - step) * 0.10, 1.0 / 240, 1.0 / 28);
        owed -= dt;

        for (const Finger& f : in) G->touch(f.id, f.phase, f.x, f.y);
        while (back-- > 0) G->back();
        Fx fx;
        G->frame(float(dt), v, fx, [&](int id) { return mixer.mouth(id); });
        mixer.frame(fx.sounds, G->hearing());
        G->aside();
        if (G->bank.ready()) speaker.start(now), speaker.keep(now);

        // ---- asked on the pause screen what costs how much: pictures with one thing left out take turns with whole ones
        if (G->gauge.run > 0) {
            constexpr int N = Game::Gauge::N;
            const int k = --G->gauge.run % (N + 1);
            R.without = k ? 1u << (k - 1) : 0, dev.tag = uint32_t(k) + 1;
            if (const uint32_t t = dev.gpuTag) G->gauge.ms[t - 1] += dev.gpuMs, G->gauge.n[t - 1]++;
            if (!G->gauge.run) G->gauge.end(float(cpuN ? cpuSum / cpuN : cpu0), mixer.voicing()), R.without = 0;
        } else R.without = 0, dev.tag = 0;
        R.draw(v, dev.swapViews[dev.swapIndex], dev.swapImages[dev.swapIndex], dev.swapExtent, rot, dev.swapFmt);
        double cpu = nowSeconds() - now;
        dev.end();

        // ---- what the hand feels
        float feel = fx.buzz;
        int kind = fx.buzzKind;
        if (float heart = G->loops[int(Loop::Heart)]; heart > 0.05f && !G->paused) {
            double was = beat;
            beat += dt * (1.15 + 1.6 * double(heart));
            if (beat >= 1) beat -= 1, was -= 1;
            if (was < 0 || (was < 0.16 && beat >= 0.16)) feel = std::max(feel, (was < 0 ? 0.55f : 0.35f) * heart);
        }
        if (G->buzzOn && feel > 0.03f && (now - buzzedAt > 0.045 || feel > buzzed * 1.4f)) {
            buzzedAt = now, buzzed = feel;
            std::lock_guard<std::mutex> l(mu);
            env->CallVoidMethod(activity, buzz, feel, kind);
        }

        // ---- keeping pace
        G->spare(float(cpu * double(gov.fps)), gov.head);
        fpsT += real, fpsN++;
        if (!G->paused) cpu0 = cpu * 1e3, cpuSum += cpu * 1e3, cpuN++, longest = std::max(longest, real * 1e3);
        if (fpsT > 5) {                                        // what has been measured while he played stays to be read when he pauses
            if (cpuN > 60) {
                long pages = 0, own = 0;
                if (FILE* f = fopen("/proc/self/statm", "r")) { if (fscanf(f, "%ld %ld", &pages, &own) != 2) own = 0; fclose(f); }
                G->speed = {float(fpsN / fpsT), float(dev.gpuMs), gov.scale(), float(cpuSum / cpuN), float(longest), gov.head, float(own) * float(getpagesize()) / 1e6f};
            }
            { const auto low = R.lowered(); for (size_t i = 0; i < 16; i++) G->speed.low[i] = i < low.size() ? low[i] : 0; }
            fpsT = 0, fpsN = 0, cpuSum = 0, cpuN = 0, longest = 0;
        }
        if (hint) {
            AWorkDuration_setWorkPeriodStartTimestampNanos(work, int64_t(now * 1e9));
            AWorkDuration_setActualTotalDurationNanos(work, std::max<int64_t>(1, int64_t(std::max(cpu, dev.gpuMs * 1e-3) * 1e9)));
            AWorkDuration_setActualCpuDurationNanos(work, std::max<int64_t>(1, int64_t(cpu * 1e9)));
            AWorkDuration_setActualGpuDurationNanos(work, int64_t(dev.gpuMs * 1e6));
            APerformanceHint_reportActualWorkDuration2(hint, work);
        }
        if (gov.update(now, real, dev.gpuMs)) resize = true, logf("scale %.2f at %.0f Hz, gpu %.1f ms", double(gov.scale()), double(gov.fps), dev.gpuMs);
        std::lock_guard<std::mutex> l(mu);
        backWorks = G->phase == Phase::Work || G->phase == Phase::Home;
    }
}
}  // namespace

extern "C" {
JNIEXPORT void JNICALL Java_game_keshii_MainActivity_create(JNIEnv* env, jclass, jobject self, jobjectArray assets, jstring dir) {
    std::lock_guard<std::mutex> l(app.mu);
    if (app.activity) env->DeleteGlobalRef(app.activity);  // the game thread only uses it under the lock
    app.activity = env->NewGlobalRef(self);
    app.buzz = env->GetMethodID(env->GetObjectClass(self), "buzz", "(FI)V");
    if (app.vm) return;                                    // the activity came back, the game never left
    env->GetJavaVM(&app.vm);
    for (jsize i = 0; i < env->GetArrayLength(assets); i++) app.assets.push_back(AAssetManager_fromJava(env, env->NewGlobalRef(env->GetObjectArrayElement(assets, i))));
    const char* d = env->GetStringUTFChars(dir, nullptr);
    g_dataDir = d;
    env->ReleaseStringUTFChars(dir, d);
    g_readAsset = [](const char* n, Bytes& o) {
        AAsset* a = nullptr;
        for (AAssetManager* m : app.assets) if ((a = AAssetManager_open(m, n, AASSET_MODE_STREAMING))) break;
        if (!a) return false;
        o.resize(size_t(AAsset_getLength64(a)));
        size_t got = 0;
        while (got < o.size()) {
            int k = AAsset_read(a, o.data() + got, std::min<size_t>(o.size() - got, 1 << 20));
            if (k <= 0) break;
            got += size_t(k);
        }
        AAsset_close(a);
        return got == o.size();
    };
    g_mapAsset = [](const char* n, size_t& size) -> const uint8_t* {                   // only what lies uncompressed in its package
        AAsset* a = nullptr;
        for (AAssetManager* m : app.assets) if ((a = AAssetManager_open(m, n, AASSET_MODE_UNKNOWN))) break;
        if (!a) return nullptr;
        off64_t from = 0, len = 0;
        const int f = AAsset_openFileDescriptor64(a, &from, &len);
        AAsset_close(a);
        if (f < 0) return nullptr;
        const off64_t page = from & ~off64_t(sysconf(_SC_PAGESIZE) - 1);
        void* p = mmap64(nullptr, size_t(len + from - page), PROT_READ, MAP_SHARED, f, page);
        close(f);
        if (p == MAP_FAILED) return nullptr;
        size = size_t(len);
        return static_cast<const uint8_t*>(p) + (from - page);
    };
    app.thread = std::thread([] { app.run(); });
}
JNIEXPORT void JNICALL Java_game_keshii_MainActivity_surface(JNIEnv* env, jclass, jobject s, jint w, jint h, jfloat hz) {
    std::unique_lock<std::mutex> l(app.mu);
    if (app.window) ANativeWindow_release(app.window);
    app.window = s ? ANativeWindow_fromSurface(env, s) : nullptr;
    app.w = w, app.h = h, app.want++;
    if (s) app.hz = hz;
    app.cv.notify_all();
    // the old surface dies as soon as this returns
    if (!s) app.cv.wait(l, [] { return app.have == app.want; });
}
JNIEXPORT void JNICALL Java_game_keshii_MainActivity_active(JNIEnv*, jclass, jboolean on) {
    std::unique_lock<std::mutex> l(app.mu);
    app.active = on;
    app.cv.notify_all();
    if (!on) app.cv.wait_for(l, std::chrono::milliseconds(2500), [] { return app.asleep; });
}
JNIEXPORT void JNICALL Java_game_keshii_MainActivity_touch(JNIEnv*, jclass, jint id, jint phase, jfloat x, jfloat y) {
    std::lock_guard<std::mutex> l(app.mu);
    // only the newest position of each finger matters between two frames
    if (phase == 1)
        for (size_t i = app.fingers.size(); i-- > 0;)
            if (app.fingers[i].id == id) {
                if (app.fingers[i].phase == 1) { app.fingers[i].x = x, app.fingers[i].y = y; return; }
                break;
            }
    app.fingers.push_back({id, phase, x, y});
}
JNIEXPORT jboolean JNICALL Java_game_keshii_MainActivity_back(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> l(app.mu);
    if (!app.backWorks) return false;
    app.backs++;
    return true;
}
}
