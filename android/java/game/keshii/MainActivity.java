package game.keshii;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.graphics.PixelFormat;
import android.graphics.Rect;
import android.os.Bundle;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.VibrationAttributes;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.view.Display;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.window.OnBackInvokedDispatcher;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.List;

/** The thinnest possible shell: a surface, fingers, the vibration motor and the life cycle. Everything else is native. */
public final class MainActivity extends Activity implements SurfaceHolder.Callback2 {
    static {
        System.loadLibrary("keshii");
    }

    private static native void create(MainActivity self, AssetManager[] assets, String dir);
    /** Blocks until the renderer has let go of the previous surface. */
    private static native void surface(Surface s, int w, int h, float hz);
    /** Turning it off blocks until everything is stored. */
    private static native void active(boolean on);
    private static native void touch(int id, int phase, float x, float y);
    private static native boolean back();

    private SurfaceView view;
    private Vibrator motor;
    private Handler hands;
    private boolean primitives, amplitude, started;
    private float hz = 60;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        // whatever goes wrong on this side is left for the next start as well
        Thread.UncaughtExceptionHandler usual = Thread.getDefaultUncaughtExceptionHandler();
        File note = new File(getFilesDir(), "last_error.txt");
        Thread.setDefaultUncaughtExceptionHandler((t, e) -> {
            try {
                Files.writeString(note.toPath(), t.getName() + ": " + android.util.Log.getStackTraceString(e), StandardOpenOption.CREATE, StandardOpenOption.APPEND);
            } catch (Throwable ignored) {
            }
            if (usual != null) usual.uncaughtException(t, e);
        });
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setDecorFitsSystemWindows(false);
        WindowManager.LayoutParams lp = getWindow().getAttributes();
        lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;
        // the fastest mode of the panel at its full resolution
        Display.Mode now = getDisplay().getMode(), best = now;
        for (Display.Mode m : getDisplay().getSupportedModes())
            if (m.getPhysicalWidth() == now.getPhysicalWidth() && m.getPhysicalHeight() == now.getPhysicalHeight() && m.getRefreshRate() > best.getRefreshRate()) best = m;
        lp.preferredDisplayModeId = best.getModeId();
        hz = best.getRefreshRate();
        getWindow().setAttributes(lp);

        VibratorManager vm = getSystemService(VibratorManager.class);
        motor = vm == null ? null : vm.getDefaultVibrator();
        if (motor != null && motor.hasVibrator()) {
            primitives = motor.areAllPrimitivesSupported(VibrationEffect.Composition.PRIMITIVE_TICK, VibrationEffect.Composition.PRIMITIVE_CLICK, VibrationEffect.Composition.PRIMITIVE_THUD);
            amplitude = motor.hasAmplitudeControl();
        } else motor = null;
        HandlerThread t = new HandlerThread("motor");
        t.start();
        hands = new Handler(t.getLooper());

        view = new SurfaceView(this);
        view.getHolder().setFormat(PixelFormat.RGBA_8888);
        view.setOnTouchListener((v, e) -> onFingers(e));
        view.addOnLayoutChangeListener((v, l, tp, r, b, ol, ot, or, ob) -> v.setSystemGestureExclusionRects(List.of(new Rect(0, 0, r - l, b - tp))));
        setContentView(view);
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, () -> {
            if (!back()) moveTaskToBack(true);
        });

        String trouble = lastTrouble();
        if (trouble == null) start();
        else {
            // Shown only after a crash, so that it can be passed on.
            AlertDialog d = new AlertDialog.Builder(this).setTitle("KESHII").setMessage(trouble).setCancelable(false)
                .setPositiveButton(android.R.string.ok, (x, w) -> start())
                .setNeutralButton(android.R.string.copy, null).create();
            d.setOnShowListener(x -> d.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener(b -> getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("KESHII", trouble))));
            d.show();
        }
    }

    private void start() {
        if (started) return;
        AssetManager[] files = packages();
        if (files == null) return;
        started = true;
        create(this, files, getFilesDir().getAbsolutePath());
        view.getHolder().addCallback(this);
        SurfaceHolder h = view.getHolder();
        if (h.getSurface() != null && h.getSurface().isValid()) surfaceChanged(h, PixelFormat.RGBA_8888, view.getWidth(), view.getHeight());
        if (hasWindowFocus()) active(true);
        immerse();
    }

    /**
     * The game's own files first, then those of the data packages, which are installed once. If one is missing or too old, its file name is
     * shown, and again until it is there.
     */
    private AssetManager[] packages() {
        List<AssetManager> all = new ArrayList<>();
        all.add(getAssets());
        StringBuilder missing = new StringBuilder();
        String list;
        try (var in = getAssets().open("packages.txt")) {
            list = new String(in.readAllBytes(), StandardCharsets.UTF_8);
        } catch (IOException whole) {
            return all.toArray(new AssetManager[0]);        // everything is in this one
        }
        for (String line : list.split("\n")) {
            String[] w = line.trim().split(" ");
            if (w.length != 2) continue;
            String name = "game.keshii." + w[0];
            try {
                boolean ours = getPackageManager().checkSignatures(getPackageName(), name) == PackageManager.SIGNATURE_MATCH;
                if (!ours || getPackageManager().getPackageInfo(name, 0).getLongVersionCode() < Long.parseLong(w[1])) throw new PackageManager.NameNotFoundException(name);
                all.add(createPackageContext(name, 0).getAssets());
            } catch (PackageManager.NameNotFoundException e) {
                missing.append("KESHII-").append(w[0]).append('-').append(w[1]).append(".apk\n");
            }
        }
        if (missing.length() == 0) return all.toArray(new AssetManager[0]);
        new AlertDialog.Builder(this).setIcon(android.R.drawable.stat_sys_download).setTitle("KESHII").setMessage(missing).setCancelable(false)
            .setPositiveButton(android.R.string.ok, (x, w) -> start()).show();
        return null;
    }

    private void immerse() {
        WindowInsetsController c = getWindow().getInsetsController();
        if (c == null) return;
        c.hide(WindowInsets.Type.systemBars());
        c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
    }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) immerse();
        if (started && focus) active(true);
    }

    @Override
    protected void onPause() {
        if (started) active(false);
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (started && hasWindowFocus()) active(true);
    }

    // ---------------------------------------------------------------- surface
    @Override
    public void surfaceCreated(SurfaceHolder h) {}

    @Override
    public void surfaceChanged(SurfaceHolder h, int format, int w, int height) {
        if (w > height && height > 0) surface(h.getSurface(), w, height, hz);
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder h) {
        surface(null, 0, 0, 0);
    }

    @Override
    public void surfaceRedrawNeeded(SurfaceHolder h) {}

    // ---------------------------------------------------------------- fingers
    private boolean onFingers(MotionEvent e) {
        int i = e.getActionIndex();
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN -> {
                view.requestUnbufferedDispatch(e);
                touch(e.getPointerId(i), 0, e.getX(i), e.getY(i));
            }
            case MotionEvent.ACTION_POINTER_DOWN -> touch(e.getPointerId(i), 0, e.getX(i), e.getY(i));
            case MotionEvent.ACTION_MOVE -> {
                for (int k = 0; k < e.getPointerCount(); k++) touch(e.getPointerId(k), 1, e.getX(k), e.getY(k));
            }
            case MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP ->
                touch(e.getPointerId(i), (e.getFlags() & MotionEvent.FLAG_CANCELED) != 0 ? 3 : 2, e.getX(i), e.getY(i));
            case MotionEvent.ACTION_CANCEL -> {
                for (int k = 0; k < e.getPointerCount(); k++) touch(e.getPointerId(k), 3, e.getX(k), e.getY(k));
            }
            default -> {}
        }
        return true;
    }

    /** Called from the game loop. kind 0 tick, 1 thud, 2 heavy; strength 0..1. */
    @SuppressWarnings("unused")
    private void buzz(float strength, int kind) {
        if (motor == null) return;
        float s = Math.clamp(strength, 0.02f, 1f);
        hands.post(() -> {
            if (motor == null) return;
            VibrationEffect e;
            if (primitives) {
                VibrationEffect.Composition c = VibrationEffect.startComposition();
                c.addPrimitive(kind == 0 ? VibrationEffect.Composition.PRIMITIVE_TICK : kind == 1 ? VibrationEffect.Composition.PRIMITIVE_CLICK : VibrationEffect.Composition.PRIMITIVE_THUD, s);
                if (kind == 2) c.addPrimitive(VibrationEffect.Composition.PRIMITIVE_THUD, s * 0.6f, 40);
                e = c.compose();
            } else if (amplitude) e = VibrationEffect.createOneShot(kind == 0 ? 10 : kind == 1 ? 22 : 60, Math.max(1, Math.round(255 * s)));
            else e = VibrationEffect.createPredefined(kind == 0 ? VibrationEffect.EFFECT_TICK : kind == 1 ? VibrationEffect.EFFECT_CLICK : VibrationEffect.EFFECT_HEAVY_CLICK);
            try {
                motor.vibrate(e, VibrationAttributes.createForUsage(VibrationAttributes.USAGE_MEDIA));
            } catch (RuntimeException broken) {
                motor = null;                   // better no vibration than no game
            }
        });
    }

    // ---------------------------------------------------------------- after a crash
    private String lastTrouble() {
        StringBuilder out = new StringBuilder();
        try {
            File f = new File(getFilesDir(), "last_error.txt");
            if (f.exists()) {
                out.append(new String(Files.readAllBytes(f.toPath()), StandardCharsets.UTF_8)).append('\n');
                f.delete();
            }
            SharedPreferences p = getPreferences(MODE_PRIVATE);
            long seen = p.getLong("seen", 0), newest = seen;
            ActivityManager am = getSystemService(ActivityManager.class);
            for (ApplicationExitInfo x : am.getHistoricalProcessExitReasons(null, 0, 3)) {
                newest = Math.max(newest, x.getTimestamp());
                if (x.getTimestamp() <= seen) continue;
                int r = x.getReason();
                if (r != ApplicationExitInfo.REASON_CRASH && r != ApplicationExitInfo.REASON_CRASH_NATIVE && r != ApplicationExitInfo.REASON_ANR && r != ApplicationExitInfo.REASON_LOW_MEMORY && r != ApplicationExitInfo.REASON_INITIALIZATION_FAILURE) continue;
                out.append("reason ").append(r).append(" status ").append(x.getStatus()).append(" rss ").append(x.getRss() / 1024).append(" MB\n").append(x.getDescription()).append('\n');
                try (var in = x.getTraceInputStream()) {
                    if (in != null) out.append(r == ApplicationExitInfo.REASON_CRASH_NATIVE ? Tombstone.read(in.readAllBytes()) : head(new String(in.readAllBytes(), StandardCharsets.UTF_8)));
                }
            }
            p.edit().putLong("seen", newest).apply();
        } catch (Throwable e) {
            out.append(e);
        }
        return out.length() == 0 ? null : out.toString();
    }

    private static String head(String s) {
        return s.length() > 3000 ? s.substring(0, 3000) : s;
    }
}
