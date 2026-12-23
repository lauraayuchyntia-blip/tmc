package com.picori.launcher

import android.os.Bundle
import android.view.KeyEvent
import android.view.View
import android.view.ViewGroup
import android.view.ViewTreeObserver
import android.widget.FrameLayout
import dev.picori.tmc.TMCActivity
import java.io.File

/**
 * Hosts the real native Project Picori (zeldaret/tmc) engine via TMCActivity / libmain.so,
 * hides ALL non-SDLSurface upstream overlay views (including custom SurfaceView overlays),
 * and layers our single custom-themed TouchControllerOverlayView (with live Joystick) on top.
 */
class GameOverlayActivity : TMCActivity() {
    private var customOverlay: TouchControllerOverlayView? = null
    private var layoutListener: ViewTreeObserver.OnGlobalLayoutListener? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val cfgFile = File(getExternalFilesDir(null) ?: filesDir, "launcher_config.cfg")
        val cfg = LauncherConfigStore.load(cfgFile)

        if (cfg.ctrlEnabled) {
            val overlay = TouchControllerOverlayView(this, cfg) { keyCode, isDown ->
                val ev = KeyEvent(if (isDown) KeyEvent.ACTION_DOWN else KeyEvent.ACTION_UP, keyCode)
                dispatchKeyEvent(ev)
            }
            customOverlay = overlay
            val params = FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
            addContentView(overlay, params)
        }

        val root = window.decorView as? ViewGroup
        suppressUpstreamOverlays(root)
        val listener = ViewTreeObserver.OnGlobalLayoutListener {
            suppressUpstreamOverlays(root)
            customOverlay?.bringToFront()
        }
        layoutListener = listener
        root?.viewTreeObserver?.addOnGlobalLayoutListener(listener)
    }

    private fun isExactSdlGameSurface(view: View): Boolean {
        val name = view.javaClass.name
        return name == "org.libsdl.app.SDLSurface" || name.endsWith(".SDLSurface")
    }

    private fun containsExactSdlGameSurface(view: View): Boolean {
        if (isExactSdlGameSurface(view)) return true
        if (view is ViewGroup) {
            for (i in 0 until view.childCount) {
                if (containsExactSdlGameSurface(view.getChildAt(i))) return true
            }
        }
        return false
    }

    private fun suppressUpstreamOverlays(group: ViewGroup?) {
        if (group == null) return
        for (i in 0 until group.childCount) {
            val child = group.getChildAt(i) ?: continue
            if (child === customOverlay) continue
            if (isExactSdlGameSurface(child)) continue

            // Ignore system status/navigation bar background views
            val cls = child.javaClass.name
            if (cls.startsWith("android.view.View") && child.id == View.NO_ID && child !is ViewGroup) {
                continue
            }

            if (child is ViewGroup && containsExactSdlGameSurface(child)) {
                suppressUpstreamOverlays(child)
            } else if (child.visibility != View.GONE) {
                child.visibility = View.GONE
                child.isEnabled = false
                child.isClickable = false
                child.alpha = 0f
            }
        }
    }

    override fun onDestroy() {
        val root = window.decorView as? ViewGroup
        layoutListener?.let { l ->
            root?.viewTreeObserver?.removeOnGlobalLayoutListener(l)
        }
        layoutListener = null
        super.onDestroy()
    }
}
