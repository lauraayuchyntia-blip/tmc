package com.picori.launcher

import android.graphics.Color
import java.io.File

data class OverlayConfig(
    var ctrlEnabled: Boolean = true,
    var haptics: Boolean = true,
    var hapticMs: Long = 25L,
    var dpadMode: Int = 0, // 0=Cross, 1=Stick
    var scale: Float = 1.0f,
    var opacity: Float = 0.82f,
    var dpadX: Float = 0.13f, var dpadY: Float = 0.72f,
    var aX: Float = 0.88f, var aY: Float = 0.66f,
    var bX: Float = 0.79f, var bY: Float = 0.78f,
    var lX: Float = 0.10f, var lY: Float = 0.16f,
    var rX: Float = 0.90f, var rY: Float = 0.16f,
    var selX: Float = 0.43f, var selY: Float = 0.88f,
    var staX: Float = 0.57f, var staY: Float = 0.88f,
    var colorDpad: Int = Color.parseColor("#222926"),
    var colorA: Int = Color.parseColor("#2F9E68"),
    var colorB: Int = Color.parseColor("#B84A4A"),
    var colorLR: Int = Color.parseColor("#27302C"),
    var colorSS: Int = Color.parseColor("#27302C"),
    var colorPressed: Int = Color.parseColor("#4EE09A"),
    var colorBorder: Int = Color.parseColor("#5B6E64"),
    var colorLabel: Int = Color.parseColor("#ECF2EE"),
    var shapeStyle: Int = 0, // 0=Circle, 1=Rounded, 2=Square
    var strokeWidth: Float = 2.0f,
    var aspectMode: Int = 1,
    var rendererMode: Int = 0,
    var audioEnabled: Boolean = true,
    var showFps: Boolean = true
)

object LauncherConfigStore {
    private fun parseHex(v: String, fallback: Int): Int {
        return try {
            Color.parseColor(if (v.startsWith("#")) v else "#$v")
        } catch (_: Exception) {
            fallback
        }
    }

    fun load(file: File): OverlayConfig {
        val cfg = OverlayConfig()
        if (!file.exists()) return cfg
        runCatching {
            file.forEachLine { raw ->
                val eq = raw.indexOf('=')
                if (eq <= 0) return@forEachLine
                val k = raw.substring(0, eq).trim()
                val v = raw.substring(eq + 1).trim()
                when (k) {
                    "ctrl_enabled" -> cfg.ctrlEnabled = v != "0"
                    "ctrl_haptics" -> cfg.haptics = v != "0"
                    "ctrl_haptic_ms" -> cfg.hapticMs = (v.toLongOrNull() ?: 25L).coerceIn(0L, 80L)
                    "ctrl_dpad_mode" -> cfg.dpadMode = v.toIntOrNull() ?: 0
                    "ctrl_scale" -> cfg.scale = (v.toFloatOrNull() ?: 1.0f).coerceIn(0.6f, 1.6f)
                    "ctrl_opacity" -> cfg.opacity = (v.toFloatOrNull() ?: 0.82f).coerceIn(0.2f, 1.0f)
                    "ctrl_dpad_x" -> cfg.dpadX = (v.toFloatOrNull() ?: 0.13f).coerceIn(0.05f, 0.95f)
                    "ctrl_dpad_y" -> cfg.dpadY = (v.toFloatOrNull() ?: 0.72f).coerceIn(0.08f, 0.95f)
                    "ctrl_a_x" -> cfg.aX = (v.toFloatOrNull() ?: 0.88f).coerceIn(0.05f, 0.95f)
                    "ctrl_a_y" -> cfg.aY = (v.toFloatOrNull() ?: 0.66f).coerceIn(0.08f, 0.95f)
                    "ctrl_b_x" -> cfg.bX = (v.toFloatOrNull() ?: 0.79f).coerceIn(0.05f, 0.95f)
                    "ctrl_b_y" -> cfg.bY = (v.toFloatOrNull() ?: 0.78f).coerceIn(0.08f, 0.95f)
                    "ctrl_l_x" -> cfg.lX = (v.toFloatOrNull() ?: 0.10f).coerceIn(0.05f, 0.95f)
                    "ctrl_l_y" -> cfg.lY = (v.toFloatOrNull() ?: 0.16f).coerceIn(0.08f, 0.95f)
                    "ctrl_r_x" -> cfg.rX = (v.toFloatOrNull() ?: 0.90f).coerceIn(0.05f, 0.95f)
                    "ctrl_r_y" -> cfg.rY = (v.toFloatOrNull() ?: 0.16f).coerceIn(0.08f, 0.95f)
                    "ctrl_sel_x" -> cfg.selX = (v.toFloatOrNull() ?: 0.43f).coerceIn(0.05f, 0.95f)
                    "ctrl_sel_y" -> cfg.selY = (v.toFloatOrNull() ?: 0.88f).coerceIn(0.08f, 0.95f)
                    "ctrl_sta_x" -> cfg.staX = (v.toFloatOrNull() ?: 0.57f).coerceIn(0.05f, 0.95f)
                    "ctrl_sta_y" -> cfg.staY = (v.toFloatOrNull() ?: 0.88f).coerceIn(0.08f, 0.95f)
                    "ct_dpad" -> cfg.colorDpad = parseHex(v, cfg.colorDpad)
                    "ct_a" -> cfg.colorA = parseHex(v, cfg.colorA)
                    "ct_b" -> cfg.colorB = parseHex(v, cfg.colorB)
                    "ct_lr" -> cfg.colorLR = parseHex(v, cfg.colorLR)
                    "ct_ss" -> cfg.colorSS = parseHex(v, cfg.colorSS)
                    "ct_pressed" -> cfg.colorPressed = parseHex(v, cfg.colorPressed)
                    "ct_border" -> cfg.colorBorder = parseHex(v, cfg.colorBorder)
                    "ct_label" -> cfg.colorLabel = parseHex(v, cfg.colorLabel)
                    "ct_shape" -> cfg.shapeStyle = (v.toIntOrNull() ?: 0).coerceIn(0, 2)
                    "ct_stroke" -> cfg.strokeWidth = (v.toFloatOrNull() ?: 2.0f).coerceIn(0.5f, 5.0f)
                    "aspect_mode" -> cfg.aspectMode = v.toIntOrNull() ?: 1
                    "renderer_mode" -> cfg.rendererMode = v.toIntOrNull() ?: 0
                    "audio_enabled" -> cfg.audioEnabled = v != "0"
                    "show_fps" -> cfg.showFps = v != "0"
                }
            }
        }
        return cfg
    }
}
