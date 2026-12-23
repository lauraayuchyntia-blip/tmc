package com.picori.launcher

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.os.Build
import android.os.VibrationEffect
import android.os.Vibrator
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import kotlin.math.hypot
import kotlin.math.max
import kotlin.math.min

/**
 * Exact 1:1 visual & positional match with C++ launcher_ui.cpp drawControllerPreview():
 *   sc = config.scale * (viewHeight / 240f)
 *   D-Pad: 60x60 * sc, A/B: 34x34 * sc, L/R: 44x20 * sc, SEL/STA: 34x16 * sc
 */
class TouchControllerOverlayView(
    context: Context,
    private val config: OverlayConfig,
    private val keyDispatcher: (keyCode: Int, isDown: Boolean) -> Unit
) : View(context) {

    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }
    private val strokePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        textAlign = Paint.Align.CENTER
        isFakeBoldText = true
    }

    private val vibrator = context.getSystemService(Context.VIBRATOR_SERVICE) as? Vibrator
    private val activeKeys = mutableSetOf<Int>()
    private val pointerKeyMap = mutableMapOf<Int, Set<Int>>()

    private data class VirtualBtn(
        val label: String,
        val keyCode: Int,
        val normX: Float,
        val normY: Float,
        val baseW: Float,
        val baseH: Float,
        val labelScale: Float,
        val color: Int
    )

    private fun buttons(): List<VirtualBtn> = listOf(
        VirtualBtn("A",   KeyEvent.KEYCODE_Z,           config.aX,   config.aY,   34f, 34f, 1.6f,  config.colorA),
        VirtualBtn("B",   KeyEvent.KEYCODE_X,           config.bX,   config.bY,   34f, 34f, 1.6f,  config.colorB),
        VirtualBtn("L",   KeyEvent.KEYCODE_Q,           config.lX,   config.lY,   44f, 20f, 1.25f, config.colorLR),
        VirtualBtn("R",   KeyEvent.KEYCODE_E,           config.rX,   config.rY,   44f, 20f, 1.25f, config.colorLR),
        VirtualBtn("SEL", KeyEvent.KEYCODE_SHIFT_RIGHT, config.selX, config.selY, 34f, 16f, 1.0f,  config.colorSS),
        VirtualBtn("STA", KeyEvent.KEYCODE_ENTER,       config.staX, config.staY, 34f, 16f, 1.0f,  config.colorSS)
    )

    private fun withOpacity(argb: Int, opacity: Float): Int {
        val srcA = (argb ushr 24) and 0xFF
        val outA = (srcA * opacity).toInt().coerceIn(0, 255)
        return (outA shl 24) or (argb and 0x00FFFFFF)
    }

    private fun pulse() {
        if (!config.haptics || config.hapticMs <= 0L) return
        runCatching {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                vibrator?.vibrate(VibrationEffect.createOneShot(config.hapticMs, VibrationEffect.DEFAULT_AMPLITUDE))
            } else {
                @Suppress("DEPRECATION")
                vibrator?.vibrate(config.hapticMs)
            }
        }
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        if (!config.ctrlEnabled || width <= 0 || height <= 0) return

        val sc = config.scale * (height / 240f)
        val op = config.opacity
        val strokePx = config.strokeWidth * (height / 240f) * 0.65f

        strokePaint.strokeWidth = strokePx
        strokePaint.color = withOpacity(config.colorBorder, op)
        textPaint.color = withOpacity(config.colorLabel, op)

        // D-Pad (exact 60x60 * sc)
        val dcx = config.dpadX * width
        val dcy = config.dpadY * height
        val dw = 60f * sc
        val dh = 60f * sc
        val dpadRect = RectF(dcx - dw * 0.5f, dcy - dh * 0.5f, dcx + dw * 0.5f, dcy + dh * 0.5f)
        val anyDir = activeKeys.any {
            it == KeyEvent.KEYCODE_DPAD_UP || it == KeyEvent.KEYCODE_DPAD_DOWN ||
            it == KeyEvent.KEYCODE_DPAD_LEFT || it == KeyEvent.KEYCODE_DPAD_RIGHT
        }
        fillPaint.color = if (anyDir) withOpacity(config.colorPressed, 1.0f) else withOpacity(config.colorDpad, op)
        val dRad = when (config.shapeStyle) {
            0 -> min(dw, dh) * 0.5f
            1 -> min(dw, dh) * 0.25f
            else -> max(2f, 2f * sc)
        }
        canvas.drawRoundRect(dpadRect, dRad, dRad, fillPaint)
        canvas.drawRoundRect(dpadRect, dRad, dRad, strokePaint)
        textPaint.textSize = 2.2f * 7f * sc
        canvas.drawText("+", dcx, dcy + textPaint.textSize * 0.35f, textPaint)

        // Action, Trigger, Select & Start buttons (exact match to launcher_ui.cpp)
        for (b in buttons()) {
            val cx = b.normX * width
            val cy = b.normY * height
            val bw = b.baseW * sc
            val bh = b.baseH * sc
            val rect = RectF(cx - bw * 0.5f, cy - bh * 0.5f, cx + bw * 0.5f, cy + bh * 0.5f)
            val pressed = activeKeys.contains(b.keyCode)
            fillPaint.color = if (pressed) withOpacity(config.colorPressed, 1.0f) else withOpacity(b.color, op)
            val rad = when (config.shapeStyle) {
                0 -> min(bw, bh) * 0.5f
                1 -> min(bw, bh) * 0.25f
                else -> max(2f, 2f * sc)
            }
            canvas.drawRoundRect(rect, rad, rad, fillPaint)
            canvas.drawRoundRect(rect, rad, rad, strokePaint)
            textPaint.textSize = b.labelScale * 7f * sc
            canvas.drawText(b.label, cx, cy + textPaint.textSize * 0.35f, textPaint)
        }
    }

    private fun hitTestKeys(x: Float, y: Float): Set<Int> {
        val sc = config.scale * (height / 240f)
        val dcx = config.dpadX * width
        val dcy = config.dpadY * height
        val dr = 36f * sc
        if (hypot(x - dcx, y - dcy) <= dr) {
            val out = mutableSetOf<Int>()
            val dead = 8f * sc
            val dx = x - dcx
            val dy = y - dcy
            if (dx < -dead) out.add(KeyEvent.KEYCODE_DPAD_LEFT)
            if (dx > dead) out.add(KeyEvent.KEYCODE_DPAD_RIGHT)
            if (dy < -dead) out.add(KeyEvent.KEYCODE_DPAD_UP)
            if (dy > dead) out.add(KeyEvent.KEYCODE_DPAD_DOWN)
            return out
        }

        for (b in buttons()) {
            val cx = b.normX * width
            val cy = b.normY * height
            val hw = b.baseW * 0.60f * sc
            val hh = b.baseH * 0.65f * sc
            if (x in (cx - hw)..(cx + hw) && y in (cy - hh)..(cy + hh)) {
                return setOf(b.keyCode)
            }
        }
        return emptySet()
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (!config.ctrlEnabled) return false
        val action = event.actionMasked
        val idx = event.actionIndex
        val pid = event.getPointerId(idx)

        when (action) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                val keys = hitTestKeys(event.getX(idx), event.getY(idx))
                if (keys.isNotEmpty()) {
                    pointerKeyMap[pid] = keys
                    syncKeys(triggerHaptic = true)
                    return true
                }
            }
            MotionEvent.ACTION_MOVE -> {
                var handled = false
                for (i in 0 until event.pointerCount) {
                    val id = event.getPointerId(i)
                    if (pointerKeyMap.containsKey(id)) {
                        pointerKeyMap[id] = hitTestKeys(event.getX(i), event.getY(i))
                        handled = true
                    }
                }
                if (handled) {
                    syncKeys(triggerHaptic = false)
                    return true
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_CANCEL -> {
                if (pointerKeyMap.remove(pid) != null) {
                    syncKeys(triggerHaptic = false)
                    return true
                }
            }
        }
        return false
    }

    private fun syncKeys(triggerHaptic: Boolean) {
        val next = mutableSetOf<Int>()
        pointerKeyMap.values.forEach { next.addAll(it) }

        val newlyDown = next - activeKeys
        val newlyUp = activeKeys - next
        if (newlyDown.isNotEmpty() && triggerHaptic) pulse()

        newlyUp.forEach { keyDispatcher(it, false) }
        newlyDown.forEach { keyDispatcher(it, true) }

        activeKeys.clear()
        activeKeys.addAll(next)
        invalidate()
    }
}
