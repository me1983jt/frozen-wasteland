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
        // SDLActivity requires SDL2 to be loaded before the game entry library.
        // Omitting SDL2 can leave the SDL surface blank on Android at launch.
        return new String[]{"SDL2", "fallout2-ce"};
    }
}
