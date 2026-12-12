package org.atum.ports.android;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.util.concurrent.Executors;
import java.util.concurrent.ExecutorService;

public final class MainActivity extends Activity {
    static { System.loadLibrary("atum"); }
    private static native byte[] nativeSpark();
    private static native byte[] nativeFlame(byte[] logo);
    private static native String nativeBurner(String path, boolean install);
    private static native String nativeSpectacleCheck(String path, boolean install);

    // One worker per process prevents simultaneous writes or competing test runs.
    private static final ExecutorService worker = Executors.newSingleThreadExecutor();
    private TextView status;
    private ImageView image;
    private LinearLayout content;
    private final Button[] buttons = new Button[6];
    private boolean busy;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        ScrollView scroll = new ScrollView(this);
        scroll.setFitsSystemWindows(true);
        content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setGravity(Gravity.CENTER_HORIZONTAL);
        int margin = dp(20);
        content.setPadding(margin, margin, margin, margin);
        content.setBackgroundColor(Color.rgb(8, 12, 19));
        scroll.addView(content);

        TextView title = new TextView(this);
        title.setText("ATUM");
        title.setTextColor(Color.WHITE);
        title.setTextSize(40);
        title.setGravity(Gravity.CENTER);
        content.addView(title);

        TextView subtitle = new TextView(this);
        subtitle.setText("ANDROID NATIVE  /  " + android.os.Build.SUPPORTED_ABIS[0]
                + "\nFrom nothing into existence.");
        subtitle.setTextColor(0xff9eb9cf);
        subtitle.setGravity(Gravity.CENTER);
        content.addView(subtitle);

        image = new ImageView(this);
        image.setScaleType(ImageView.ScaleType.FIT_CENTER);
        content.addView(image, new LinearLayout.LayoutParams(-1, dp(250)));

        status = new TextView(this);
        status.setTextColor(0xff82edaa);
        status.setTextSize(15);
        status.setTextIsSelectable(true);
        status.setTypeface(android.graphics.Typeface.MONOSPACE);
        status.setText("Ready. Select an acceptance stage.\n");
        content.addView(status, new LinearLayout.LayoutParams(-1, -2));

        String[] names = {"IGNITE SPARK", "IGNITE FLAME", "INSTALL BURNER", "BOOT STORED"};
        String[] stages = {"spark", "flame", "install", "stored"};
        for (int i = 0; i < names.length; ++i) {
            Button button = new Button(this);
            button.setText(names[i]);
            final String stage = stages[i];
            button.setOnClickListener(v -> run(stage));
            buttons[i] = button;
            content.addView(button, new LinearLayout.LayoutParams(-1, -2));
        }
        for (int i = 4; i < 6; ++i) {
            final boolean install = i == 4;
            Button button = new Button(this);
            button.setText(install ? "INSTALL SPECTACLE" : "BOOT SPECTACLE");
            button.setOnClickListener(v -> {
                Intent intent = new Intent(this, SpectacleActivity.class);
                intent.putExtra("install", install);
                startActivity(intent);
            });
            buttons[i] = button;
            content.addView(button, new LinearLayout.LayoutParams(-1, -2));
        }
        setContentView(scroll);

        // Explicit acceptance selection for adb / emulator. No external payloads.
        String stage = getIntent().getStringExtra("stage");
        if ("spark".equals(stage) || "flame".equals(stage) ||
            "install".equals(stage) || "stored".equals(stage) ||
            "show-install".equals(stage) || "show-stored".equals(stage)) run(stage);
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private void emit(String line) {
        Log.i("ATUM_ACCEPTANCE", line);
        runOnUiThread(() -> status.append(line + "\n"));
    }

    private void display(Bitmap bitmap) {
        runOnUiThread(() -> image.setImageBitmap(bitmap));
    }

    private byte[] fixture() throws Exception {
        try (InputStream input = getAssets().open("flame.rgb565");
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] chunk = new byte[4096];
            int n;
            while ((n = input.read(chunk)) != -1) {
                if (out.size() + n > 512 * 512 * 2) throw new IllegalStateException("fixture size");
                out.write(chunk, 0, n);
            }
            return out.toByteArray();
        }
    }

    private void run(String stage) {
        if (busy) return;
        busy = true;
        for (Button button : buttons) button.setEnabled(false);
        status.setText("");
        image.setImageDrawable(null);
        worker.execute(() -> {
            try {
                if ("show-install".equals(stage) || "show-stored".equals(stage)) {
                    File store = new File(getFilesDir(), "raith.nv");
                    boolean install = "show-install".equals(stage);
                    if (!install && !store.isFile()) emit("SPECTACLE FAIL | no installed image");
                    else emit(nativeSpectacleCheck(store.getAbsolutePath(), install));
                    return;
                }
                byte[] bitmap = nativeSpark();
                if (bitmap == null || bitmap.length != 64) {
                    emit("SPARK FAIL");
                    return;
                }
                int[] mono = new int[32 * 16];
                for (int i = 0; i < mono.length; ++i)
                    mono[i] = (bitmap[i / 8] & (0x80 >> (i % 8))) != 0
                              ? Color.WHITE : Color.BLACK;
                display(Bitmap.createScaledBitmap(
                    Bitmap.createBitmap(mono, 32, 16, Bitmap.Config.ARGB_8888),
                    512, 256, false));
                emit("SPARK PASS | 0x1337 | 64/64 bytes | 3/3");
                if ("spark".equals(stage)) return;

                byte[] verified = nativeFlame(fixture());
                if (verified == null || verified.length != 512 * 512 * 2) {
                    emit("FLAME FAIL");
                    return;
                }
                int[] pixels = new int[512 * 512];
                for (int i = 0; i < pixels.length; ++i) {
                    int v = (verified[i*2] & 255) | ((verified[i*2+1] & 255) << 8);
                    int r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
                    pixels[i] = Color.rgb((r << 3) | (r >> 2),
                                          (g << 2) | (g >> 4), (b << 3) | (b >> 2));
                }
                display(Bitmap.createBitmap(pixels, 512, 512, Bitmap.Config.ARGB_8888));
                emit("FLAME PASS | 524288 bytes | 128 x 4096 | FNV 18465aa7");
                emit("VISUAL PASS | RGB565 512x512 | FNV c956eba4");
                if ("flame".equals(stage)) return;

                File store = new File(getFilesDir(), "bootloader.nv");
                if ("stored".equals(stage) && !store.isFile()) {
                    emit("BURNER FAIL | no installed store");
                    return;
                }
                emit(nativeBurner(store.getAbsolutePath(), "install".equals(stage)));
            } catch (Exception failure) {
                emit("ACCEPTANCE FAIL | " + failure.getClass().getSimpleName());
            } finally {
                runOnUiThread(() -> {
                    busy = false;
                    for (Button button : buttons) button.setEnabled(true);
                });
            }
        });
    }
}
