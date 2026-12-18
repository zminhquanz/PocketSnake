package com.quanvu.pocketsnake;

import android.content.pm.ActivityInfo;
import android.os.Build;
import android.os.Bundle;
import android.view.DisplayCutout;
import android.view.WindowInsets;
import org.libsdl.app.SDLActivity;

public final class PocketActivity extends SDLActivity {
    private static native void setInsets(int left, int top, int right, int bottom);

    public void setGameOrientation(int mode) {
        int direction = mode == 1 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE
                : mode == 2 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT
                : ActivityInfo.SCREEN_ORIENTATION_FULL_USER;
        runOnUiThread(() -> {
            if (!isFinishing() && getRequestedOrientation() != direction)
                setRequestedOrientation(direction);
        });
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        if (mLayout == null) return;
        mLayout.setOnApplyWindowInsetsListener((view, insets) -> {
            if (Build.VERSION.SDK_INT >= 30) {
                android.graphics.Insets p = insets.getInsets(
                    WindowInsets.Type.displayCutout() | WindowInsets.Type.systemBars());
                setInsets(p.left, p.top, p.right, p.bottom);
            } else if (Build.VERSION.SDK_INT >= 28) {
                DisplayCutout c = insets.getDisplayCutout();
                if (c == null) setInsets(0, 0, 0, 0);
                else setInsets(c.getSafeInsetLeft(), c.getSafeInsetTop(),
                               c.getSafeInsetRight(), c.getSafeInsetBottom());
            }
            return insets;
        });
        mLayout.requestApplyInsets();
    }
}
