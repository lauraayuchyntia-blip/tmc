package com.picori.launcher

import android.os.Bundle
import android.view.KeyEvent
import android.view.ViewGroup
import android.widget.FrameLayout
import dev.picori.tmc.TMCActivity
import java.io.File

/**
 * Hosts the real native Project Picori (zeldaret/tmc) engine via TMCActivity / libmain.so
 * and layers the user's custom-themed TouchControllerOverlayView directly on top.
 */
class GameOverlayActivity : TMCActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val cfgFile = File(getExternalFilesDir(null) ?: filesDir, "launcher_config.cfg")
        val cfg = LauncherConfigStore.load(cfgFile)
        if (!cfg.ctrlEnabled) return

        val overlay = TouchControllerOverlayView(this, cfg) { keyCode, isDown ->
            val ev = KeyEvent(if (isDown) KeyEvent.ACTION_DOWN else KeyEvent.ACTION_UP, keyCode)
            dispatchKeyEvent(ev)
        }
        val params = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT
        )
        addContentView(overlay, params)
    }
}
