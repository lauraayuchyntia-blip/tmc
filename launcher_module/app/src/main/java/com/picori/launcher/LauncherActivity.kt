package com.picori.launcher

import android.app.Activity
import android.content.Intent
import android.os.Build
import android.os.Bundle
import android.os.VibrationEffect
import android.os.Vibrator
import android.view.View
import android.view.WindowManager
import android.widget.Toast
import java.io.File
import java.util.concurrent.Executors

class LauncherActivity : Activity() {
    companion object {
        private const val REQ_PICK_ROM = 1001
        private const val ACTION_PICK_ROM = 1
        private const val ACTION_RUN_NATIVE = 2
        private const val ACTION_VIBRATE = 4
    }

    private lateinit var glView: LauncherGLSurfaceView
    private lateinit var dataDir: File
    private lateinit var romFile: File
    private lateinit var cfgFile: File
    private val ioPool = Executors.newSingleThreadExecutor()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        applyImmersiveMode()

        dataDir = getExternalFilesDir(null) ?: filesDir
        dataDir.mkdirs()
        romFile = File(dataDir, "baserom.gba")
        cfgFile = File(dataDir, "launcher_config.cfg")

        glView = LauncherGLSurfaceView(
            context = this,
            configPath = cfgFile.absolutePath,
            defaultRomPath = if (romFile.exists()) romFile.absolutePath else ""
        ) { action ->
            handleAction(action)
        }
        setContentView(glView)
    }

    private fun handleAction(action: Int) {
        when (action) {
            ACTION_PICK_ROM -> openRomPicker()
            ACTION_RUN_NATIVE -> launchNativeGame()
            ACTION_VIBRATE -> pulseHaptic()
        }
    }

    private fun openRomPicker() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
        }
        runCatching {
            startActivityForResult(intent, REQ_PICK_ROM)
        }.onFailure {
            Toast.makeText(this, "No file picker available", Toast.LENGTH_SHORT).show()
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == REQ_PICK_ROM && resultCode == RESULT_OK) {
            val uri = data?.data ?: return
            glView.setStatus("IMPORTING ROM...", false)
            ioPool.execute {
                val res = RomImporter.importFromUri(this, uri, romFile)
                runOnUiThread {
                    if (res.ok) {
                        glView.notifyRomUpdated(res.path)
                        Toast.makeText(this, "baserom.gba loaded", Toast.LENGTH_SHORT).show()
                    } else {
                        glView.setStatus(res.message, true)
                        Toast.makeText(this, res.message, Toast.LENGTH_LONG).show()
                    }
                }
            }
        }
    }

    private fun launchNativeGame() {
        if (!romFile.exists()) {
            glView.setStatus("LOAD .GBA FIRST", true)
            openRomPicker()
            return
        }
        val intent = Intent(this, GameOverlayActivity::class.java)
        startActivity(intent)
    }

    private fun pulseHaptic() {
        val vib = getSystemService(VIBRATOR_SERVICE) as? Vibrator ?: return
        runCatching {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                vib.vibrate(VibrationEffect.createOneShot(18L, VibrationEffect.DEFAULT_AMPLITUDE))
            } else {
                @Suppress("DEPRECATION")
                vib.vibrate(18L)
            }
        }
    }

    private fun applyImmersiveMode() {
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE or
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or
            View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_FULLSCREEN
        )
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) applyImmersiveMode()
    }

    override fun onResume() {
        super.onResume()
        glView.onResume()
    }

    override fun onPause() {
        glView.onPause()
        super.onPause()
    }

    override fun onDestroy() {
        glView.shutdownNative()
        ioPool.shutdown()
        super.onDestroy()
    }
}
