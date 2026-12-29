package com.fpvdroid.app

import android.os.Bundle
import org.json.JSONObject
import java.util.Locale
import android.os.SystemClock
import android.view.MotionEvent
import android.view.KeyEvent
import android.graphics.Color
import android.graphics.Paint
import android.view.Surface
import android.widget.Toast

/** Minimal native OpenXR viewer. The radio, USB permissions, and decoder remain fpvDROID's. */
class QuestActivity : MainActivity() {
    override val questMode = true
    private var started = false

    // Quest 1 reports the two volume buttons on different input devices.
    private val keys = android.os.Handler(android.os.Looper.getMainLooper())
    private var held = 0
    private var chord = false
    private var pendingVolume: KeyEvent? = null
    private val forwardVolume = Runnable {
        pendingVolume?.let { super.dispatchKeyEvent(it) }
        pendingVolume = null
    }
    private val toggleMenu = Runnable {
        if (held == 3 && chord && hasWindowFocus() && !isFinishing && !isDestroyed) {
            Engine.get().log("Volume chord toggled settings")
            questCommand(2)
        }
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        val bit = when (event.keyCode) {
            KeyEvent.KEYCODE_VOLUME_UP -> 1
            KeyEvent.KEYCODE_VOLUME_DOWN -> 2
            else -> return super.dispatchKeyEvent(event)
        }
        when (event.action) {
            KeyEvent.ACTION_DOWN -> {
                if (event.repeatCount > 0 || held and bit != 0)
                    return chord || pendingVolume != null || super.dispatchKeyEvent(event)
                held = held or bit
                if (chord) return true
                if (held == bit) {
                    pendingVolume = KeyEvent(event)
                    keys.postDelayed(forwardVolume, 300)
                    return true
                }
                if (pendingVolume != null) {
                    keys.removeCallbacks(forwardVolume)
                    pendingVolume = null
                    chord = true
                    keys.postDelayed(toggleMenu, 600)
                    return true
                }
            }
            KeyEvent.ACTION_UP -> {
                held = held and bit.inv()
                keys.removeCallbacks(toggleMenu)
                if (chord) {
                    if (held == 0) chord = false
                    return true
                }
                if (pendingVolume != null) {
                    keys.removeCallbacks(forwardVolume)
                    if (!event.isCanceled) forwardVolume.run()
                    pendingVolume = null
                }
            }
        }
        return super.dispatchKeyEvent(event)
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        if (!hasFocus) resetKeys()
        super.onWindowFocusChanged(hasFocus)
    }

    private fun resetKeys() {
        keys.removeCallbacksAndMessages(null)
        pendingVolume = null
        held = 0
        chord = false
    }

    override fun onPause() {
        resetKeys()
        super.onPause()
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        started = QuestMenuBridge.start(this)
        if (!started) onXrEnded("OpenXR thread could not start")
    }

    // Called on the XR thread. Detach synchronously before XR destroys the swapchain.
    @Suppress("unused")
    fun onXrSurface(surface: Surface?) {
        Engine.get().setSurface(surface)
    }

    @Suppress("unused")
    fun onXrCommand(command: Int) = runOnUiThread {
        if (isFinishing || isDestroyed) return@runOnUiThread
        if (command == 3) {
            metrics = !metrics
            getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("quest_hud", metrics).apply()
            if (!metrics) QuestMenuBridge.showHud(false)
            lastDraw = 0
            Engine.get().log("Performance HUD enabled=$metrics")
        } else questCommand(command)
    }

    @Suppress("unused")
    fun onXrEnded(reason: String) = runOnUiThread {
        if (!isFinishing && !isDestroyed) {
            Engine.get().log("Quest1: $reason")
            Toast.makeText(this, reason, Toast.LENGTH_LONG).show()
            finish()
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() { finish() }

    override fun questScale(scale: Float) = QuestMenuBridge.setScale(scale)

    private var hud: Surface? = null
    private var metrics = true
    private var lastDraw = 0L
    private var nextLog = 0L
    private val label = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        typeface = android.graphics.Typeface.DEFAULT_BOLD
        textSize = 30f
    }

    @Suppress("unused")
    fun onHudSurface(surface: Surface) = runOnUiThread {
        if (!isDestroyed) {
            hud = surface
            metrics = getSharedPreferences("settings", MODE_PRIVATE).getBoolean("quest_hud", true)
        }
    }

    override fun questStats(raw: String?) {
        val surface = hud ?: return
        val now = SystemClock.elapsedRealtime()
        if (!metrics || showing || !surface.isValid || now - lastDraw < 500) return
        val first = lastDraw == 0L
        lastDraw = now
        val status = try { raw?.let { JSONObject(it) } } catch (_: org.json.JSONException) { null }
        val channel = questChannel(status?.optDouble("watch_hz", 0.0) ?: 0.0)
        val video = status?.optJSONObject("video")
        val live = video?.optBoolean("locked") == true && !video.optBoolean("holding") &&
            video.optDouble("fps", 0.0) > 0
        // Use the combiner output and both inputs on the same wideband SNR scale.
        val antennas = status?.optJSONObject("antennas")
        fun snr(key: String) = antennas?.optDouble(key)?.takeIf { live && it.isFinite() && it > -99 }
            ?.let { String.format(Locale.US, "%.1f dB", it) } ?: "--"
        val battery = getSystemService(android.os.BatteryManager::class.java)
            ?.getIntProperty(android.os.BatteryManager.BATTERY_PROPERTY_CAPACITY)
            ?.takeIf { it in 0..100 }?.let { "$it%" } ?: "--"
        val values = listOf(channel, "SNR ${snr("snr_c")}", "A ${snr("snr_a")}",
            "B ${snr("snr_b")}", "Quest $battery")
        val widths = intArrayOf(100, 240, 205, 205, 210)
        try {
            val canvas = surface.lockHardwareCanvas()
            try {
                canvas.drawColor(Color.rgb(13, 23, 33))
                label.textAlign = Paint.Align.CENTER
                var left = 0f
                values.forEachIndexed { index, text ->
                    label.color = if (index == 1) Color.CYAN else Color.WHITE
                    val width = widths[index]
                    label.textSize = 32f
                    val measured = label.measureText(text)
                    if (measured > width - 16) label.textSize *= (width - 16) / measured
                    canvas.drawText(text, left + width / 2f, 41f, label)
                    left += width
                }
            } finally { surface.unlockCanvasAndPost(canvas) }
            QuestMenuBridge.showHud(true)
            if (first || now >= nextLog) {
                Engine.get().log("HUD: ${values.joinToString()}")
                nextLog = now + 5000
            }
        } catch (e: RuntimeException) {
            QuestMenuBridge.showHud(false)
            hud = null
            Engine.get().log("HUD unavailable: $e")
        }
    }

    private var panel: Surface? = null
    private var showing = false
    private var x = 720f
    private var y = 450f
    private var down = false
    private var pressedAt = 0L
    private val cursor = Paint(Paint.ANTI_ALIAS_FLAG)

    @Suppress("unused")
    fun onMenuSurface(surface: Surface) = runOnUiThread {
        if (!isDestroyed) panel = surface
    }

    override fun panelChanged(open: Boolean) {
        if (!open && down) touch(MotionEvent.ACTION_CANCEL)
        down = false
        showing = open
        if (open) drawPanel()
        QuestMenuBridge.showMenu(open)
        Engine.get().log("Quest menu visible=$open size=${questPanel.width}x${questPanel.height}")
    }

    private fun touch(action: Int) {
        val now = SystemClock.uptimeMillis()
        if (action == MotionEvent.ACTION_DOWN) pressedAt = now
        val e = MotionEvent.obtain(pressedAt, now, action, x, y, 0)
        try { questPanel.dispatchTouchEvent(e) } finally { e.recycle() }
    }

    @Suppress("unused")
    fun onHandPointer(px: Float, py: Float, state: Int) = runOnUiThread {
        if (!showing || isDestroyed || isFinishing) return@runOnUiThread
        if (state < 0) {
            if (down) touch(MotionEvent.ACTION_CANCEL)
            down = false
        } else {
            x += (px.coerceIn(0f, 1439f) - x) * 0.28f
            y += (py.coerceIn(0f, 899f) - y) * 0.28f
            onPointer(0f, 0f, state == 1)
        }
    }

    @Suppress("unused")
    fun onPointer(dx: Float, dy: Float, click: Boolean) = runOnUiThread {
        if (!showing || isDestroyed || isFinishing) return@runOnUiThread
        fun speed(v: Float) = if (kotlin.math.abs(v) < 0.13f) 0f else v * kotlin.math.abs(v) * 17f
        x = (x + speed(dx)).coerceIn(0f, 1439f)
        y = (y - speed(dy)).coerceIn(0f, 899f)
        val before = down
        down = click
        if (click || before) touch(when {
            !before -> MotionEvent.ACTION_DOWN
            !click -> MotionEvent.ACTION_UP
            else -> MotionEvent.ACTION_MOVE
        })
        if (showing) drawPanel()
    }

    private fun drawPanel() {
        val target = panel?.takeIf { it.isValid } ?: return
        val canvas = target.lockHardwareCanvas()
        try {
            canvas.drawColor(Color.rgb(14, 19, 26))
            questPanel.draw(canvas)
            cursor.color = Color.BLACK
            canvas.drawCircle(x, y, 13f, cursor)
            cursor.color = if (down) Color.CYAN else Color.WHITE
            canvas.drawCircle(x, y, 9f, cursor)
        } finally { target.unlockCanvasAndPost(canvas) }
    }

    override fun onDestroy() {
        showing = false
        hud = null
        panel = null
        if (started) QuestMenuBridge.stop()
        super.onDestroy()
    }
}

object QuestMenuBridge {
    init { System.loadLibrary(if (BuildConfig.SEPARATE_BRIDGE) "questmenu" else "fpvdroid") }
    @JvmStatic external fun setScale(scale: Float)
    @JvmStatic external fun showHud(show: Boolean)
    @JvmStatic external fun showMenu(show: Boolean)
    @JvmStatic external fun start(activity: QuestActivity): Boolean
    @JvmStatic external fun stop()
}
