package com.airdefense.pvosim

import android.opengl.GLSurfaceView
import android.os.SystemClock
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class GameRenderer(private val onTelemetry: (String, String, Int) -> Unit) : GLSurfaceView.Renderer {
    @Volatile private var lastTelemetry = 0L
    @Volatile private var frames = 0
    @Volatile private var fpsStart = SystemClock.elapsedRealtime()
    private var previous = 0L

    external fun nativeSurface(width: Int, height: Int)
    external fun nativeFrame(dt: Float)
    external fun nativeCommand(action: Int)
    external fun nativeVehicle(index: Int)
    external fun nativeMode(mode: Int)
    external fun nativeNight(night: Boolean)
    external fun nativeDrag(dx: Float, dy: Float)
    external fun nativeZoom(amount: Float)
    external fun nativeStatus(): String
    external fun nativeRadar(): String

    override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) { previous = SystemClock.elapsedRealtimeNanos(); fpsStart = SystemClock.elapsedRealtime(); nativeSurface(1, 1) }
    override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) { nativeSurface(width, height) }
    override fun onDrawFrame(gl: GL10?) {
        val now = SystemClock.elapsedRealtimeNanos()
        val dt = ((now - previous).coerceAtLeast(0L) / 1_000_000_000.0).toFloat()
        previous = now
        nativeFrame(dt)
        frames++
        val millis = SystemClock.elapsedRealtime()
        if (millis - lastTelemetry > 220) {
            val elapsed = (millis - fpsStart).coerceAtLeast(1L)
            val fps = (frames * 1000f / elapsed).toInt()
            onTelemetry(nativeStatus(), nativeRadar(), fps)
            lastTelemetry = millis
        }
        if (millis - fpsStart >= 1000) { frames = 0; fpsStart = millis }
    }

    companion object { init { System.loadLibrary("pvosim") } }
}
