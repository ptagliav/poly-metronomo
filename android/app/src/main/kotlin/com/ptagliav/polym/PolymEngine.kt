package com.ptagliav.polym
import android.content.Context
import android.os.Bundle
import android.speech.tts.TextToSpeech
import android.speech.tts.UtteranceProgressListener
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.util.Locale
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import kotlin.concurrent.thread
object PolymEngine {
    init {
        System.loadLibrary("polym")
    }
    external fun nativeInit()
    external fun nativeStart(): Boolean
    external fun nativeStop()
    external fun nativeSetBpm(bpm: Int)
    external fun nativeGetBpm(): Int
    external fun nativeIsRunning(): Boolean
    external fun nativeSetTrack(track: Int, enabled: Boolean, subs: Int, sound: Int, volume: Int)
    external fun nativeCycleBeatState(track: Int, beat: Int): Int
    external fun nativeSetVoiceOptions(enabled: Boolean, andEnabled: Boolean, volume: Int)
    external fun nativeSetTraining(enabled: Boolean, targetBpm: Int, stepBpm: Int, bars: Int)
    external fun nativeLoadVoiceSample(index: Int, pcmData: ShortArray?)
    external fun nativeGetVisualState(outState: FloatArray)
    private var tts: TextToSpeech? = null
    private var ttsReady = false
    private val ITALIAN_WORDS = arrayOf(
        "uno", "due", "tre", "quattro", "cinque", "sei", "sette", "otto",
        "nove", "dieci", "undici", "dodici", "tredici", "quattordici", "quindici", "sedici", "e"
    )
    private val ENGLISH_WORDS = arrayOf(
        "one", "two", "three", "four", "five", "six", "seven", "eight",
        "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "and"
    )
    fun initTts(context: Context, onReady: () -> Unit) {
        if (tts != null && ttsReady) {
            onReady()
            return
        }
        tts = TextToSpeech(context.applicationContext) { status ->
            if (status == TextToSpeech.SUCCESS) {
                ttsReady = true
                onReady()
            }
        }
    }
    fun reloadVoicesAsync(context: Context, isEnglish: Boolean, isFemale: Boolean, onDone: () -> Unit) {
        val engine = tts ?: return
        if (!ttsReady) return
        thread {
            engine.language = if (isEnglish) Locale.US else Locale.ITALIAN
            engine.setSpeechRate(1.35f)
            engine.setPitch(if (isFemale) 1.25f else 0.85f)
            val words = if (isEnglish) ENGLISH_WORDS else ITALIAN_WORDS
            val cacheDir = context.cacheDir
            for (i in words.indices) {
                val wavFile = File(cacheDir, "tts_$i.wav")
                if (wavFile.exists()) wavFile.delete()
                val latch = CountDownLatch(1)
                val uttId = "utt_$i"
                engine.setOnUtteranceProgressListener(object : UtteranceProgressListener() {
                        override fun onStart(utteranceId: String?) {}
                        override fun onDone(utteranceId: String?) {
                            if (utteranceId == uttId) latch.countDown()
                        }
                        @Deprecated("Deprecated in Java")
                        override fun onError(utteranceId: String?) {
                            if (utteranceId == uttId) latch.countDown()
                        }
                    })
                val params = Bundle()
                engine.synthesizeToFile(words[i], params, wavFile, uttId)
                latch.await(3, TimeUnit.SECONDS)
                if (wavFile.exists() && wavFile.length() > 44) {
                    val pcm44k = decodeWavTo44100Mono(wavFile)
                    nativeLoadVoiceSample(i, pcm44k)
                    wavFile.delete()
                }
            }
            onDone()
        }
    }
    private fun decodeWavTo44100Mono(file: File): ShortArray {
        val bytes = file.readBytes()
        if (bytes.size <= 44) return ShortArray(0)
        val buf = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN)
        val channels = buf.getShort(22).toInt().coerceAtLeast(1)
        val sampleRate = buf.getInt(24).coerceAtLeast(8000)
        val bitsPerSample = buf.getShort(34).toInt()
        var pos = 12
        var dataOffset = 44
        var dataSize = bytes.size - 44
        while (pos + 8 <= bytes.size) {
            val id = String(bytes, pos, 4)
            val chunkSize = buf.getInt(pos + 4)
            if (id == "data") {
                dataOffset = pos + 8
                dataSize = chunkSize.coerceAtMost(bytes.size - dataOffset)
                break
            }
            pos += 8 + chunkSize
        }
        val bytesPerFrame = (bitsPerSample / 8) * channels
        if (bytesPerFrame <= 0) return ShortArray(0)
        val srcFrames = dataSize / bytesPerFrame
        val monoSrc = ShortArray(srcFrames)
        for (i in 0 until srcFrames) {
            val framePos = dataOffset + i * bytesPerFrame
            monoSrc[i] = if (bitsPerSample == 16 && framePos + 1 < bytes.size) {
                buf.getShort(framePos)
            } else {
                ((bytes[framePos].toInt() - 128) shl 8).toShort()
            }
        }
        val ratio = sampleRate.toDouble() / 44100.0
        val dstFrames = (srcFrames / ratio).toInt().coerceAtLeast(1)
        val out = ShortArray(dstFrames)
        for (i in 0 until dstFrames) {
            val srcIdx = (i * ratio).toInt().coerceAtMost(srcFrames - 1)
            out[i] = monoSrc[srcIdx]
        }
        return out
    }
    fun shutdown() {
        nativeStop()
        tts?.stop()
        tts?.shutdown()
        tts = null
        ttsReady = false
    }
}
