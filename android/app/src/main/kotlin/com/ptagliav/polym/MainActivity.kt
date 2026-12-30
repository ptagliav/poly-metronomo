package com.ptagliav.polym

import android.content.Context
import android.graphics.Color
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Gravity
import android.view.View
import android.view.WindowManager
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.Spinner
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity

class MainActivity : AppCompatActivity() {

    private lateinit var visualizer: VisualizerView
    private lateinit var btnStart: Button
    private lateinit var btnTap: Button
    private lateinit var btnView: Button
    private lateinit var btnUiLang: Button
    private lateinit var tvBpm: TextView
    private lateinit var seekBpm: SeekBar

    private lateinit var cbVoice: CheckBox
    private lateinit var cbAnd: CheckBox
    private lateinit var btnVoiceLang: Button
    private lateinit var btnVoiceGender: Button

    private lateinit var cbTrain: CheckBox
    private lateinit var tvTrainTarget: TextView
    private lateinit var tvTrainStep: TextView
    private lateinit var tvTrainBars: TextView

    private val visualBuf = FloatArray(2 + 4 * 19)
    private val uiHandler = Handler(Looper.getMainLooper())
    private var tapTimes = mutableListOf<Long>()

    private var uiEnglish = false
    private var voiceEnabled = true
    private var voiceAndEnabled = false
    private var voiceEnglish = false
    private var voiceFemale = false
    private var voiceVolume = 85

    private var trainEnabled = false
    private var trainTargetBpm = 140
    private var trainStepBpm = 5
    private var trainBars = 4

    private val trackEnabled = booleanArrayOf(true, true, false, false)
    private val trackSubs = intArrayOf(4, 3, 5, 7)
    private val trackSounds = intArrayOf(1, 0, 0, 0)
    private val trackVols = intArrayOf(80, 80, 80, 80)

    private val soundNames = arrayOf(
        "Beep", "Woodblock", "Cowbell", "Hi-Hat", "Clave", "Rimshot", "Tom", "Maraca"
    )

    private val frameRunnable = object : Runnable {
        override fun run() {
            PolymEngine.nativeGetVisualState(visualBuf)
            visualizer.updateState(visualBuf)
            val liveBpm = visualBuf[1].toInt()
            if (liveBpm in 20..300 && seekBpm.progress + 20 != liveBpm) {
                seekBpm.progress = liveBpm - 20
                tvBpm.text = "$liveBpm BPM"
            }
            uiHandler.postDelayed(this, 16L)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        PolymEngine.nativeInit()
        loadPrefs()

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(16, 18, 22))
            setPadding(24, 28, 24, 20)
        }

        visualizer = VisualizerView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                0,
                0.42f
            )
        }
        root.addView(visualizer)

        val topBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, 14, 0, 6)
        }

        btnStart = Button(this).apply {
            setTextColor(Color.WHITE)
            setBackgroundColor(Color.rgb(46, 160, 67))
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.2f)
            setOnClickListener { toggleRun() }
        }

        btnTap = Button(this).apply {
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 0.8f)
            setOnClickListener { handleTapTempo() }
        }

        btnView = Button(this).apply {
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f)
            setOnClickListener {
                visualizer.circularMode = !visualizer.circularMode
                visualizer.invalidate()
                savePrefs()
            }
        }

        btnUiLang = Button(this).apply {
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 0.75f)
            setOnClickListener {
                uiEnglish = !uiEnglish
                applyUiStrings()
                savePrefs()
            }
        }

        topBar.addView(btnStart)
        topBar.addView(btnTap)
        topBar.addView(btnView)
        topBar.addView(btnUiLang)
        root.addView(topBar)

        val bpmBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, 4, 0, 10)
        }

        val btnMinus = Button(this).apply {
            text = "-"
            setOnClickListener { updateBpm(PolymEngine.nativeGetBpm() - 1) }
        }
        val btnPlus = Button(this).apply {
            text = "+"
            setOnClickListener { updateBpm(PolymEngine.nativeGetBpm() + 1) }
        }
        val startBpm = PolymEngine.nativeGetBpm()
        tvBpm = TextView(this).apply {
            text = "$startBpm BPM"
            setTextColor(Color.WHITE)
            textSize = 18f
            gravity = Gravity.CENTER
            setPadding(14, 0, 14, 0)
        }
        seekBpm = SeekBar(this).apply {
            max = 280
            progress = startBpm - 20
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                    override fun onProgressChanged(sb: SeekBar?, p: Int, fromUser: Boolean) {
                        if (fromUser) updateBpm(p + 20)
                    }
                    override fun onStartTrackingTouch(sb: SeekBar?) {}
                    override fun onStopTrackingTouch(sb: SeekBar?) {
                        savePrefs()
                    }
                })
        }

        bpmBar.addView(btnMinus)
        bpmBar.addView(tvBpm)
        bpmBar.addView(seekBpm)
        bpmBar.addView(btnPlus)
        root.addView(bpmBar)

        val scroll = ScrollView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                0,
                0.58f
            )
        }
        val controlsCol = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
        }

        controlsCol.addView(buildVoiceCard())
        controlsCol.addView(buildTrainingCard())

        for (t in 0 until 4) {
            controlsCol.addView(buildTrackCard(t))
        }

        scroll.addView(controlsCol)
        root.addView(scroll)
        setContentView(root)

        applyUiStrings()

        PolymEngine.initTts(this) {
            PolymEngine.reloadVoicesAsync(this, voiceEnglish, voiceFemale) {}
        }

        uiHandler.post(frameRunnable)
    }

    private fun buildVoiceCard(): View {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(28, 32, 40))
            setPadding(20, 14, 20, 14)
            val lp = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            )
            lp.setMargins(0, 0, 0, 12)
            layoutParams = lp
        }

        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }

        cbVoice = CheckBox(this).apply {
            isChecked = voiceEnabled
            setTextColor(Color.WHITE)
            setOnCheckedChangeListener { _, checked ->
                voiceEnabled = checked
                PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                savePrefs()
            }
        }

        cbAnd = CheckBox(this).apply {
            isChecked = voiceAndEnabled
            setTextColor(Color.WHITE)
            setOnCheckedChangeListener { _, checked ->
                voiceAndEnabled = checked
                PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                savePrefs()
            }
        }
        btnVoiceLang = Button(this).apply {
            text = if (voiceEnglish) "EN" else "IT"
            setOnClickListener {
                voiceEnglish = !voiceEnglish
                text = if (voiceEnglish) "EN" else "IT"
                PolymEngine.reloadVoicesAsync(this@MainActivity, voiceEnglish, voiceFemale) {}
                savePrefs()
            }
        }
        btnVoiceGender = Button(this).apply {
            text = if (voiceFemale) "F" else "M"
            setOnClickListener {
                voiceFemale = !voiceFemale
                text = if (voiceFemale) "F" else "M"
                PolymEngine.reloadVoicesAsync(this@MainActivity, voiceEnglish, voiceFemale) {}
                savePrefs()
            }
        }
        row1.addView(cbVoice)
        row1.addView(cbAnd)
        row1.addView(btnVoiceLang)
        row1.addView(btnVoiceGender)
        card.addView(row1)
        val seekVol = SeekBar(this).apply {
            max = 150
            progress = voiceVolume
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                    override fun onProgressChanged(sb: SeekBar?, p: Int, fromUser: Boolean) {
                        if (fromUser) {
                            voiceVolume = p
                            PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                        }
                    }
                    override fun onStartTrackingTouch(sb: SeekBar?) {}
                    override fun onStopTrackingTouch(sb: SeekBar?) {
                        savePrefs()
                    }
                })
        }
        card.addView(seekVol)
        return card
    }
    private fun buildTrainingCard(): View {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(28, 32, 40))
            setPadding(20, 14, 20, 14)
            val lp = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            )
            lp.setMargins(0, 0, 0, 12)
            layoutParams = lp
        }
        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        cbTrain = CheckBox(this).apply {
            isChecked = trainEnabled
            setTextColor(Color.rgb(120, 200, 255))
            setOnCheckedChangeListener { _, checked ->
                trainEnabled = checked
                syncTraining()
            }
        }
        val btnTargetMinus = Button(this).apply {
            text = "-"
            setOnClickListener {
                if (trainTargetBpm > 30) {
                    trainTargetBpm -= 5
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        tvTrainTarget = TextView(this).apply {
            setTextColor(Color.WHITE)
            setPadding(8, 0, 8, 0)
        }
        val btnTargetPlus = Button(this).apply {
            text = "+"
            setOnClickListener {
                if (trainTargetBpm < 300) {
                    trainTargetBpm += 5
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        row1.addView(cbTrain)
        row1.addView(btnTargetMinus)
        row1.addView(tvTrainTarget)
        row1.addView(btnTargetPlus)
        card.addView(row1)
        val row2 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val btnStepMinus = Button(this).apply {
            text = "-"
            setOnClickListener {
                if (trainStepBpm > 1) {
                    trainStepBpm--
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        tvTrainStep = TextView(this).apply {
            setTextColor(Color.WHITE)
            setPadding(8, 0, 8, 0)
        }
        val btnStepPlus = Button(this).apply {
            text = "+"
            setOnClickListener {
                if (trainStepBpm < 30) {
                    trainStepBpm++
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        val btnBarsMinus = Button(this).apply {
            text = "-"
            setOnClickListener {
                if (trainBars > 1) {
                    trainBars--
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        tvTrainBars = TextView(this).apply {
            setTextColor(Color.WHITE)
            setPadding(8, 0, 8, 0)
        }
        val btnBarsPlus = Button(this).apply {
            text = "+"
            setOnClickListener {
                if (trainBars < 32) {
                    trainBars++
                    updateTrainLabels()
                    syncTraining()
                }
            }
        }
        row2.addView(btnStepMinus)
        row2.addView(tvTrainStep)
        row2.addView(btnStepPlus)
        row2.addView(btnBarsMinus)
        row2.addView(tvTrainBars)
        row2.addView(btnBarsPlus)
        card.addView(row2)
        updateTrainLabels()
        return card
    }
    private fun updateTrainLabels() {
        tvTrainTarget.text = if (uiEnglish) "Target: $trainTargetBpm" else "Obiettivo: $trainTargetBpm"
        tvTrainStep.text = if (uiEnglish) "+$trainStepBpm BPM" else "+$trainStepBpm BPM"
        tvTrainBars.text = if (uiEnglish) "/ $trainBars bars" else "/ $trainBars batt."
    }
    private fun syncTraining() {
        PolymEngine.nativeSetTraining(trainEnabled, trainTargetBpm, trainStepBpm, trainBars)
        savePrefs()
    }
    private fun buildTrackCard(track: Int): View {
        val trackColors = intArrayOf(
            Color.rgb(230, 77, 77),
            Color.rgb(64, 191, 115),
            Color.rgb(64, 140, 242),
            Color.rgb(242, 179, 51)
        )
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(28, 32, 40))
            setPadding(20, 14, 20, 14)
            val lp = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            )
            lp.setMargins(0, 0, 0, 12)
            layoutParams = lp
        }
        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val cb = CheckBox(this).apply {
            text = "T${track + 1}"
            isChecked = trackEnabled[track]
            setTextColor(trackColors[track])
            setOnCheckedChangeListener { _, isChecked ->
                trackEnabled[track] = isChecked
                syncTrack(track)
            }
        }
        val tvSubs = TextView(this).apply {
            text = "${trackSubs[track]}"
            setTextColor(Color.WHITE)
            textSize = 16f
            setPadding(16, 0, 16, 0)
        }
        val btnSubMinus = Button(this).apply {
            text = "-"
            setOnClickListener {
                if (trackSubs[track] > 1) {
                    trackSubs[track]--
                    tvSubs.text = "${trackSubs[track]}"
                    syncTrack(track)
                }
            }
        }
        val btnSubPlus = Button(this).apply {
            text = "+"
            setOnClickListener {
                if (trackSubs[track] < 16) {
                    trackSubs[track]++
                    tvSubs.text = "${trackSubs[track]}"
                    syncTrack(track)
                }
            }
        }
        val spinnerSound = Spinner(this).apply {
            val adapter = ArrayAdapter(
                this@MainActivity,
                android.R.layout.simple_spinner_dropdown_item,
                soundNames
            )
            this.adapter = adapter
            setSelection(trackSounds[track])
            onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
                override fun onItemSelected(p: AdapterView<*>?, v: View?, pos: Int, id: Long) {
                    if (trackSounds[track] != pos) {
                        trackSounds[track] = pos
                        syncTrack(track)
                    }
                }
                override fun onNothingSelected(p: AdapterView<*>?) {}
            }
        }
        row1.addView(cb)
        row1.addView(btnSubMinus)
        row1.addView(tvSubs)
        row1.addView(btnSubPlus)
        row1.addView(spinnerSound)
        card.addView(row1)
        val seekVol = SeekBar(this).apply {
            max = 100
            progress = trackVols[track]
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                    override fun onProgressChanged(sb: SeekBar?, p: Int, fromUser: Boolean) {
                        if (fromUser) {
                            trackVols[track] = p
                            PolymEngine.nativeSetTrack(
                                track,
                                trackEnabled[track],
                                trackSubs[track],
                                trackSounds[track],
                                trackVols[track]
                            )
                        }
                    }
                    override fun onStartTrackingTouch(sb: SeekBar?) {}
                    override fun onStopTrackingTouch(sb: SeekBar?) {
                        savePrefs()
                    }
                })
        }
        card.addView(seekVol)
        return card
    }
    private fun syncTrack(track: Int) {
        PolymEngine.nativeSetTrack(
            track,
            trackEnabled[track],
            trackSubs[track],
            trackSounds[track],
            trackVols[track]
        )
        savePrefs()
    }
    private fun applyUiStrings() {
        val running = PolymEngine.nativeIsRunning()
        btnStart.text = if (running) "STOP" else "START"
        btnTap.text = "TAP"
        btnView.text = if (uiEnglish) "VIEW" else "VISTA"
        btnUiLang.text = if (uiEnglish) "UI: EN" else "UI: IT"
        cbVoice.text = if (uiEnglish) "Voice" else "Voce"
        cbAnd.text = if (uiEnglish) "+ and" else "+ e"
        cbTrain.text = if (uiEnglish) "Trainer" else "Training"
        if (::tvTrainTarget.isInitialized) updateTrainLabels()
    }
    private fun toggleRun() {
        if (PolymEngine.nativeIsRunning()) {
            PolymEngine.nativeStop()
            btnStart.text = "START"
            btnStart.setBackgroundColor(Color.rgb(46, 160, 67))
        } else {
            if (PolymEngine.nativeStart()) {
                btnStart.text = "STOP"
                btnStart.setBackgroundColor(Color.rgb(218, 54, 51))
            }
        }
    }
    private fun updateBpm(newBpm: Int) {
        val clamped = newBpm.coerceIn(20, 300)
        PolymEngine.nativeSetBpm(clamped)
        tvBpm.text = "$clamped BPM"
        seekBpm.progress = clamped - 20
    }
    private fun handleTapTempo() {
        val now = System.currentTimeMillis()
        if (tapTimes.isNotEmpty() && now - tapTimes.last() > 2000L) {
            tapTimes.clear()
        }
        tapTimes.add(now)
        if (tapTimes.size > 4) tapTimes.removeAt(0)
        if (tapTimes.size >= 2) {
            val avgInterval = (tapTimes.last() - tapTimes.first()).toDouble() / (tapTimes.size - 1)
            if (avgInterval > 0) {
                updateBpm((60000.0 / avgInterval).toInt())
                savePrefs()
            }
        }
    }
    private fun savePrefs() {
        val prefs = getSharedPreferences("polym_prefs", Context.MODE_PRIVATE).edit()
        prefs.putInt("bpm", PolymEngine.nativeGetBpm())
        prefs.putBoolean("uiEnglish", uiEnglish)
        prefs.putBoolean("voiceEnabled", voiceEnabled)
        prefs.putBoolean("voiceAndEnabled", voiceAndEnabled)
        prefs.putBoolean("voiceEnglish", voiceEnglish)
        prefs.putBoolean("voiceFemale", voiceFemale)
        prefs.putInt("voiceVolume", voiceVolume)
        prefs.putBoolean("trainEnabled", trainEnabled)
        prefs.putInt("trainTargetBpm", trainTargetBpm)
        prefs.putInt("trainStepBpm", trainStepBpm)
        prefs.putInt("trainBars", trainBars)
        for (t in 0 until 4) {
            prefs.putBoolean("t_en_$t", trackEnabled[t])
            prefs.putInt("t_sub_$t", trackSubs[t])
            prefs.putInt("t_snd_$t", trackSounds[t])
            prefs.putInt("t_vol_$t", trackVols[t])
        }
        prefs.apply()
    }
    private fun loadPrefs() {
        val prefs = getSharedPreferences("polym_prefs", Context.MODE_PRIVATE)
        val savedBpm = prefs.getInt("bpm", 80)
        PolymEngine.nativeSetBpm(savedBpm)
        uiEnglish = prefs.getBoolean("uiEnglish", false)
        voiceEnabled = prefs.getBoolean("voiceEnabled", true)
        voiceAndEnabled = prefs.getBoolean("voiceAndEnabled", false)
        voiceEnglish = prefs.getBoolean("voiceEnglish", false)
        voiceFemale = prefs.getBoolean("voiceFemale", false)
        voiceVolume = prefs.getInt("voiceVolume", 85)
        PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
        trainEnabled = prefs.getBoolean("trainEnabled", false)
        trainTargetBpm = prefs.getInt("trainTargetBpm", 140)
        trainStepBpm = prefs.getInt("trainStepBpm", 5)
        trainBars = prefs.getInt("trainBars", 4)
        PolymEngine.nativeSetTraining(trainEnabled, trainTargetBpm, trainStepBpm, trainBars)
        for (t in 0 until 4) {
            trackEnabled[t] = prefs.getBoolean("t_en_$t", trackEnabled[t])
            trackSubs[t] = prefs.getInt("t_sub_$t", trackSubs[t])
            trackSounds[t] = prefs.getInt("t_snd_$t", trackSounds[t])
            trackVols[t] = prefs.getInt("t_vol_$t", trackVols[t])
            PolymEngine.nativeSetTrack(t, trackEnabled[t], trackSubs[t], trackSounds[t], trackVols[t])
        }
    }
    override fun onDestroy() {
        uiHandler.removeCallbacks(frameRunnable)
        PolymEngine.shutdown()
        super.onDestroy()
    }
}
