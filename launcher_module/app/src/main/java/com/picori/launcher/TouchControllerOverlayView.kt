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
 *   Joystick: 60x60 * sc outer ring + movable 26x26 * sc thumb knob
 *   A/B: 34x34 * sc, L/R: 44x20 * sc, SEL/STA: 34x16 * sc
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

    // Live joystick visual offset in normalized range [-1..1]
    private var stickPointerId: Int = -1
    private var stickOffX: Float = 0f
    private var stickOffY: Float = 0f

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

        // --- Virtual Joystick (matches preview 1:1) ---
        val jcx = config.dpadX * width
        val jcy = config.dpadY * height
        val outerR = 30f * sc
        val innerR = 13f * sc
        val maxTravel = 15f * sc

        // Base ring
        fillPaint.color = withOpacity(config.colorDpad, op)
        canvas.drawCircle(jcx, jcy, outerR, fillPaint)
        canvas.drawCircle(jcx, jcy, outerR, strokePaint)

        // 4 subtle directional dots (N / S / E / W)
        val dotOffset = 22f * sc
        val dotR = 2.0f * sc
        fillPaint.color = withOpacity(config.colorLabel, op * 0.45f)
        canvas.drawCircle(jcx, jcy - dotOffset, dotR, fillPaint)
        canvas.drawCircle(jcx, jcy + dotOffset, dotR, fillPaint)
        canvas.drawCircle(jcx - dotOffset, jcy, dotR, fillPaint)
        canvas.drawCircle(jcx + dotOffset, jcy, dotR, fillPaint)

        // Movable thumbstick knob
        val stickActive = (stickPointerId != -1)
        val knobCx = jcx + stickOffX * maxTravel
        val knobCy = jcy + stickOffY * maxTravel
        fillPaint.color = if (stickActive) {
            withOpacity(config.colorPressed, 0.95f)
        } else {
            withOpacity(config.colorLabel, op * 0.85f)
        }
        canvas.drawCircle(knobCx, knobCy, innerR, fillPaint)
        canvas.drawCircle(knobCx, knobCy, innerR, strokePaint)

        // --- Action, Trigger, Select & Start buttons (exact match to launcher_ui.cpp) ---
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

    private fun updateStick(x: Float, y: Float): Set<Int> {
        val sc = config.scale * (height / 240f)
        val jcx = config.dpadX * width
        val jcy = config.dpadY * height
        val maxTravel = 15f * sc
        val dx = x - jcx
        val dy = y - jcy
        val dist = hypot(dx, dy)
        if (dist > 0.001f) {
            val clamped = min(dist, maxTravel) / maxTravel
            stickOffX = (dx / dist) * clamped
            stickOffY = (dy / dist) * clamped
        } else {
            stickOffX = 0f
            stickOffY = 0f
        }
        val out = mutableSetOf<Int>()
        val dead = 0.28f
        if (stickOffX < -dead) out.add(KeyEvent.KEYCODE_DPAD_LEFT)
        if (stickOffX > dead) out.add(KeyEvent.KEYCODE_DPAD_RIGHT)
        if (stickOffY < -dead) out.add(KeyEvent.KEYCODE_DPAD_UP)
        if (stickOffY > dead) out.add(KeyEvent.KEYCODE_DPAD_DOWN)
        return out
    }

    private fun isInsideJoystick(x: Float, y: Float): Boolean {
        val sc = config.scale * (height / 240f)
        val jcx = config.dpadX * width
        val jcy = config.dpadY * height
        return hypot(x - jcx, y - jcy) <= 44f * sc
    }

    private fun hitTestButton(x: Float, y: Float): Set<Int> {
        val sc = config.scale * (height / 240f)
        for (b in buttons()) {
            val cx = b.normX * width
            val cy = b.normY * height
            val hw = b.baseW * 0.62f * sc
            val hh = b.baseH * 0.68f * sc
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
                val tx = event.getX(idx)
                val ty = event.getY(idx)
                if (stickPointerId == -1 && isInsideJoystick(tx, ty)) {
                    stickPointerId = pid
                    pointerKeyMap[pid] = updateStick(tx, ty)
                    syncKeys(triggerHaptic = true)
                    return true
                }
                val keys = hitTestButton(tx, ty)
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
                    if (id == stickPointerId) {
                        pointerKeyMap[id] = updateStick(event.getX(i), event.getY(i))
                        handled = true
                    } else if (pointerKeyMap.containsKey(id)) {
                        pointerKeyMap[id] = hitTestButton(event.getX(i), event.getY(i))
                        handled = true
                    }
                }
                if (handled) {
                    syncKeys(triggerHaptic = false)
                    return true
                }
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_CANCEL -> {
                if (pid == stickPointerId) {
                    stickPointerId = -1
                    stickOffX = 0f
                    stickOffY = 0f
                }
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
