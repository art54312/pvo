package com.airdefense.pvosim

import android.content.Context
import android.media.AudioAttributes
import android.media.SoundPool

/** Original synthesized, stereo WAV cues; no game audio has been copied. */
class SoundController(context: Context) {
    private val pool = SoundPool.Builder().setMaxStreams(8).setAudioAttributes(
        AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build()
    ).build()
    private val launch = pool.load(context, R.raw.launch, 1)
    private val cannon = pool.load(context, R.raw.cannon, 1)
    private val explosion = pool.load(context, R.raw.explosion, 1)
    private val ping = pool.load(context, R.raw.radar_ping, 1)
    private val ambience = pool.load(context, R.raw.coastal_ambience, 1)
    private var ambienceStream = 0

    init { pool.setOnLoadCompleteListener { _, sample, status -> if (sample == ambience && status == 0 && ambienceStream == 0) ambienceStream = pool.play(ambience, .16f, .16f, 1, -1, 1f) } }
    fun fire() { pool.play(launch, .72f, .72f, 3, 0, 1f) }
    fun cannonBurst() { pool.play(cannon, .57f, .57f, 2, 0, .94f) }
    fun targetLock() { pool.play(ping, .7f, .7f, 2, 0, 1f) }
    fun explosion() { pool.play(explosion, .75f, .75f, 2, 0, 1f) }
    fun pause() { pool.autoPause() }
    fun resume() { pool.autoResume() }
    fun release() { pool.release() }
}
