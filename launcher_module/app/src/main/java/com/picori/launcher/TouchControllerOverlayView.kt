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
import kotlin.math.min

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
        val baseRadius: Float,
        val color: Int,
        val wide: Boolean
    )

    private fun buttons(): List<VirtualBtn> = listOf(
        VirtualBtn("A", KeyEvent.KEYCODE_Z, config.aX, config.aY, 36f, config.colorA, false),
        VirtualBtn("B", KeyEvent.KEYCODE_X, config.bX, config.bY, 36f, config.colorB, false),
        VirtualBtn("L", KeyEvent.KEYCODE_Q, config.lX, config.lY, 30f, config.colorLR, true),
        VirtualBtn("R", KeyEvent.KEYCODE_E, config.rX, config.rY, 30f, config.colorLR, true),
        VirtualBtn("SEL", KeyEvent.KEYCODE_SHIFT_RIGHT, config.selX, config.selY, 24f, config.colorSS, true),
        VirtualBtn("STA", KeyEvent.KEYCODE_ENTER, config.staX, config.staY, 24f, config.colorSS, true)
    )

    private fun withAlpha(color: Int, factor: Float): Int {
        val a = ((color ushr 24) and 0xFF)
        val effectiveA = if (a == 0) 255 else a
        val outA = (effectiveA * factor).toInt().coerceIn(0, 255)
        return (outA shl 24) or (color and 0x00FFFFFF)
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

        val density = resources.displayMetrics.density
        val sc = config.scale * density * 0.85f
        val op = config.opacity

        strokePaint.strokeWidth = config.strokeWidth * density * 0.75f
        strokePaint.color = withAlpha(config.colorBorder, op)
        textPaint.color = withAlpha(config.colorLabel, op)

        // Draw D-Pad / Floating Stick
        val dcx = config.dpadX * width
        val dcy = config.dpadY * height
        val dr = 62f * sc
        val dpadRect = RectF(dcx - dr, dcy - dr, dcx + dr, dcy + dr)
        val anyDir = activeKeys.any {
            it == KeyEvent.KEYCODE_DPAD_UP || it == KeyEvent.KEYCODE_DPAD_DOWN ||
            it == KeyEvent.KEYCODE_DPAD_LEFT || it == KeyEvent.KEYCODE_DPAD_RIGHT
        }
        fillPaint.color = withAlpha(if (anyDir) config.colorPressed else config.colorDpad, op)
        val dRadius = when (config.shapeStyle) {
            0 -> dr
            1 -> dr * 0.35f
            else -> 6f
        }
        canvas.drawRoundRect(dpadRect, dRadius, dRadius, fillPaint)
        canvas.drawRoundRect(dpadRect, dRadius, dRadius, strokePaint)
        textPaint.textSize = 26f * sc
        canvas.drawText("+", dcx, dcy + 9f * sc, textPaint)

        // Draw Action, Trigger, Select & Start buttons
        for (b in buttons()) {
            val cx = b.normX * width
            val cy = b.normY * height
            val hw = (if (b.wide) b.baseRadius * 1.35f else b.baseRadius) * sc
            val hh = (if (b.wide) b.baseRadius * 0.72f else b.baseRadius) * sc
            val rect = RectF(cx - hw, cy - hh, cx + hw, cy + hh)
            val pressed = activeKeys.contains(b.keyCode)
            fillPaint.color = withAlpha(if (pressed) config.colorPressed else b.color, op)
            val rad = when (config.shapeStyle) {
                0 -> min(hw, hh)
                1 -> min(hw, hh) * 0.35f
                else -> 4f
            }
            canvas.drawRoundRect(rect, rad, rad, fillPaint)
            canvas.drawRoundRect(rect, rad, rad, strokePaint)
            textPaint.textSize = (if (b.wide) 14f else 20f) * sc
            canvas.drawText(b.label, cx, cy + textPaint.textSize * 0.35f, textPaint)
        }
    }

    private fun hitTestKeys(x: Float, y: Float): Set<Int> {
        val density = resources.displayMetrics.density
        val sc = config.scale * density * 0.85f
        val dcx = config.dpadX * width
        val dcy = config.dpadY * height
        val dr = 74f * sc
        val dist = hypot(x - dcx, y - dcy)
        if (dist <= dr) {
            val out = mutableSetOf<Int>()
            val dead = 14f * sc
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
            val hw = (if (b.wide) b.baseRadius * 1.55f else b.baseRadius * 1.2f) * sc
            val hh = (if (b.wide) b.baseRadius * 0.95f else b.baseRadius * 1.2f) * sc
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
