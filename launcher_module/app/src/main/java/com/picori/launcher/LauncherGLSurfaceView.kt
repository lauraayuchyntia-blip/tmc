package com.picori.launcher

import android.content.Context
import android.opengl.GLSurfaceView
import android.view.MotionEvent
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class LauncherGLSurfaceView(
    context: Context,
    private val configPath: String,
    private val defaultRomPath: String,
    private val onAction: (action: Int) -> Unit
) : GLSurfaceView(context) {

    init {
        System.loadLibrary("picori_launcher")
        setEGLContextClientVersion(3)
        setEGLConfigChooser(8, 8, 8, 8, 16, 0)
        preserveEGLContextOnPause = true
        setRenderer(object : Renderer {
            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                nativeInit(configPath, defaultRomPath)
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                nativeResize(width, height)
            }

            override fun onDrawFrame(gl: GL10?) {
                val act = nativeRender()
                if (act != 0) {
                    post { onAction(act) }
                }
            }
        })
        renderMode = RENDERMODE_CONTINUOUSLY
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val action = event.actionMasked
        val x = event.x
        val y = event.y
        queueEvent {
            nativeTouch(action, x, y)
        }
        return true
    }

    fun notifyRomUpdated(path: String) {
        queueEvent { nativeOnRomUpdated(path) }
    }

    fun setStatus(message: String, isError: Boolean) {
        queueEvent { nativeSetStatus(message, isError) }
    }

    fun shutdownNative() {
        queueEvent { nativeShutdown() }
    }

    private external fun nativeInit(configPath: String, defaultRomPath: String): Boolean
    private external fun nativeResize(width: Int, height: Int)
    private external fun nativeRender(): Int
    private external fun nativeTouch(action: Int, x: Float, y: Float)
    private external fun nativeOnRomUpdated(romPath: String)
    private external fun nativeSetStatus(message: String, isError: Boolean)
    private external fun nativeShutdown()
}
