package com.alexbatalov.fallout2ce;

import android.view.KeyEvent;
import org.libsdl.app.SDLActivity;

public class MainActivity extends SDLActivity {
    @Override public void onBackPressed() {
        if (!isFinishing()) {
            onNativeKeyDown(KeyEvent.KEYCODE_ESCAPE);
            onNativeKeyUp(KeyEvent.KEYCODE_ESCAPE);
        }
    }
    @Override protected void onDestroy() {
        super.onDestroy();
        // Original CE behavior: release native resources via exit handlers.
        System.exit(0);
    }
    @Override protected String[] getLibraries() {
        // SDL2 is linked into the Android game library in this build.
        // Loading a separate SDL2 shared library fails because libSDL2.so
        // is not packaged as an independent Android native library.
        return new String[]{"fallout2-ce"};
    }
}
