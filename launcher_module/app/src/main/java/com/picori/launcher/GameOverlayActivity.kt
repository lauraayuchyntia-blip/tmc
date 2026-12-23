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
 * hides upstream TMCActivity's duplicate built-in touch overlay & corner icons ("timpa"),
 * and layers our single custom-themed TouchControllerOverlayView (with live Joystick) on top.
 */
class GameOverlayActivity : TMCActivity() {
    private var customOverlay: TouchControllerOverlayView? = null
    private var layoutListener: ViewTreeObserver.OnGlobalLayoutListener? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        val cfgFile = File(getExternalFilesDir(null) ?: filesDir, "launcher_config.cfg")
        val cfg = LauncherConfigStore.load(cfgFile)

        // Attach our custom overlay (even if disabled, we still suppress upstream duplicates if desired)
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

        // Hide all built-in upstream touch controls / hamburger / screen-toggle views
        val root = findViewById<ViewGroup>(android.R.id.content)
        suppressUpstreamOverlays(root)
        val listener = ViewTreeObserver.OnGlobalLayoutListener {
            suppressUpstreamOverlays(root)
            customOverlay?.bringToFront()
        }
        layoutListener = listener
        root?.viewTreeObserver?.addOnGlobalLayoutListener(listener)
    }

    private fun containsSdlSurface(view: View): Boolean {
        val name = view.javaClass.name
        if (name.contains("SDLSurface", ignoreCase = true) ||
            name.contains("SurfaceView", ignoreCase = true) ||
            name.contains("TextureView", ignoreCase = true)
        ) {
            return true
        }
        if (view is ViewGroup) {
            for (i in 0 until view.childCount) {
                if (containsSdlSurface(view.getChildAt(i))) return true
            }
        }
        return false
    }

    private fun suppressUpstreamOverlays(group: ViewGroup?) {
        if (group == null) return
        for (i in 0 until group.childCount) {
            val child = group.getChildAt(i) ?: continue
            if (child === customOverlay) continue
            val name = child.javaClass.name
            if (name.contains("SDLSurface", ignoreCase = true)) continue

            if (child is ViewGroup && containsSdlSurface(child)) {
                // Keep the container holding the game's SurfaceView, inspect its siblings
                suppressUpstreamOverlays(child)
            } else {
                // Any non-SDL overlay view (duplicate D-Pad, A/B, L/R, SEL/STA, menu, [=]) -> hide
                if (child.visibility != View.GONE) {
                    child.visibility = View.GONE
                    child.isEnabled = false
                    child.isClickable = false
                }
            }
        }
    }

    override fun onDestroy() {
        val root = findViewById<ViewGroup>(android.R.id.content)
        layoutListener?.let { l ->
            root?.viewTreeObserver?.removeOnGlobalLayoutListener(l)
        }
        layoutListener = null
        super.onDestroy()
    }
}
