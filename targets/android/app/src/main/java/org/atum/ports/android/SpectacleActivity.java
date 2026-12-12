package org.atum.ports.android;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.Toast;
import java.io.File;

public final class SpectacleActivity extends Activity implements SurfaceHolder.Callback {
    static { System.loadLibrary("atum"); }
    private native String nativeRun(String path, boolean install, Surface surface);
    private volatile boolean running;
    private Thread renderer;
    private SurfaceView view;
    private boolean resumed, install;

    // Called on the native rendering thread, not the UI thread.
    public boolean isRunning() { return running; }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        install = getIntent().getBooleanExtra("install", false);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE);

        FrameLayout screen = new FrameLayout(this);
        screen.setBackgroundColor(Color.BLACK);
        view = new SurfaceView(this);
        FrameLayout.LayoutParams params = new FrameLayout.LayoutParams(1, 1, Gravity.CENTER);
        screen.addView(view, params);
        screen.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob) -> {
            int w = Math.min(r-l, (b-t)*16/9);
            int h = w*9/16;
            if (w > 0 && h > 0 && (params.width != w || params.height != h)) {
                params.width = w;
                params.height = h;
                view.setLayoutParams(params);
            }
        });
        view.getHolder().addCallback(this);
        setContentView(screen);
    }

    private void start() {
        if (!resumed || renderer != null || !view.getHolder().getSurface().isValid()) return;
        File image = new File(getFilesDir(), "raith.nv");
        if (!install && !image.isFile()) {
            Toast.makeText(this, "Install Spectacle first", Toast.LENGTH_LONG).show();
            finish();
            return;
        }
        Surface surface = view.getHolder().getSurface();
        running = true;
        renderer = new Thread(() -> {
            String status = nativeRun(image.getAbsolutePath(), install, surface);
            Log.i("ATUM_SPECTACLE", String.valueOf(status));
            runOnUiThread(() -> {
                if (running && resumed && !isFinishing()) {
                    Toast.makeText(this, String.valueOf(status), Toast.LENGTH_LONG).show();
                    finish();
                }
            });
        }, "RAITH");
        renderer.start();
    }

    // The native loop observes running at the next frame boundary.
    private void stop() {
        running = false;
        if (renderer == null) return;
        boolean interrupted = false;
        for (;;) {
            try { renderer.join(); break; }
            catch (InterruptedException e) { interrupted = true; }
        }
        renderer = null;
        if (interrupted) Thread.currentThread().interrupt();
    }

    @Override protected void onResume() { super.onResume(); resumed = true; start(); }
    @Override protected void onPause() { resumed = false; stop(); super.onPause(); }
    @Override public void surfaceCreated(SurfaceHolder holder) { start(); }
    @Override public void surfaceChanged(SurfaceHolder holder, int format, int w, int h) {}
    @Override public void surfaceDestroyed(SurfaceHolder holder) { stop(); }
}
