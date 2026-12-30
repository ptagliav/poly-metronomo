package com.ptagliav.polym

import android.app.AlertDialog
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.content.res.Configuration
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.WindowManager
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.SeekBar
import android.widget.Spinner
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity

class MainActivity : AppCompatActivity() {

    private lateinit var visualizer: VisualizerView
    private lateinit var btnStart: TextView
    private lateinit var btnTap: TextView
    private lateinit var btnView: TextView
    private lateinit var btnUiLang: TextView
    private lateinit var tvBpm: TextView
    private lateinit var seekBpm: SeekBar

    private lateinit var cbVoice: CheckBox
    private lateinit var cbAnd: CheckBox
    private lateinit var btnVoiceLang: TextView
    private lateinit var btnVoiceGender: TextView
    private lateinit var tvVoiceVol: TextView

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

    private fun dp(v: Int): Int =
    TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v.toFloat(), resources.displayMetrics).toInt()

    private fun makeCardBg(fillColor: Int, strokeColor: Int = Color.rgb(48, 54, 68)): GradientDrawable =
    GradientDrawable().apply {
        shape = GradientDrawable.RECTANGLE
        cornerRadius = dp(12).toFloat()
        setColor(fillColor)
        setStroke(dp(1), strokeColor)
    }

    private fun makePillButton(
        label: String,
        bgColor: Int = Color.rgb(42, 48, 60),
        textColor: Int = Color.WHITE,
        minWidthDp: Int = 44,
        onClick: (TextView) -> Unit
    ): TextView {
        return TextView(this).apply {
            text = label
            setTextColor(textColor)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 14f)
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            maxLines = 1
            isSingleLine = true
            minWidth = dp(minWidthDp)
            minHeight = dp(42)
            setPadding(dp(14), dp(8), dp(14), dp(8))
            background = makeCardBg(bgColor, Color.rgb(66, 74, 92))
            setOnClickListener { onClick(this) }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)

        PolymEngine.nativeInit()
        loadPrefs()

        val isLandscape = resources.configuration.orientation == Configuration.ORIENTATION_LANDSCAPE

        val root = LinearLayout(this).apply {
            orientation = if (isLandscape) LinearLayout.HORIZONTAL else LinearLayout.VERTICAL
            setBackgroundColor(Color.rgb(14, 16, 21))
            setPadding(dp(14), dp(14), dp(14), dp(14))
        }

        // Pannello sinistro / superiore: Visualizer
        visualizer = VisualizerView(this).apply {
            layoutParams = if (isLandscape) {
                LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 0.48f).apply {
                    setMargins(0, 0, dp(12), 0)
                }
            } else {
                LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.42f).apply {
                    setMargins(0, 0, 0, dp(10))
                }
            }
        }
        root.addView(visualizer)

        // Pannello destro / inferiore: Controlli
        val rightCol = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = if (isLandscape) {
                LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 0.52f)
            } else {
                LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.58f)
            }
        }

        // Barra superiore: START, TAP, VISTA, LINGUA
        val topBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, 0, 0, dp(8))
        }

        btnStart = makePillButton("START", Color.rgb(35, 134, 54), Color.WHITE, 90) {
            toggleRun()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(0, dp(44), 1.3f).apply { setMargins(0, 0, dp(6), 0) }
        }

        btnTap = makePillButton("TAP", Color.rgb(42, 48, 60), Color.WHITE, 64) {
            handleTapTempo()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(0, dp(44), 0.85f).apply { setMargins(0, 0, dp(6), 0) }
        }

        btnView = makePillButton("VISTA", Color.rgb(42, 48, 60), Color.WHITE, 74) {
            visualizer.circularMode = !visualizer.circularMode
            visualizer.invalidate()
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(0, dp(44), 0.95f).apply { setMargins(0, 0, dp(6), 0) }
        }

        btnUiLang = makePillButton("IT", Color.rgb(42, 48, 60), Color.rgb(130, 195, 255), 56) {
            uiEnglish = !uiEnglish
            applyUiStrings()
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(0, dp(44), 0.7f)
        }

        val btnAbout = makePillButton("?", Color.rgb(42, 48, 60), Color.rgb(180, 195, 215), 42) {
            showCreditsDialog()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(dp(44), dp(44)).apply { setMargins(dp(6), 0, 0, 0) }
        }

        topBar.addView(btnStart)
        topBar.addView(btnTap)
        topBar.addView(btnView)
        topBar.addView(btnUiLang)
        topBar.addView(btnAbout)
        rightCol.addView(topBar)

        // Barra BPM
        val bpmCard = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            background = makeCardBg(Color.rgb(24, 28, 36))
            setPadding(dp(10), dp(8), dp(10), dp(8))
            val lp = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)
            lp.setMargins(0, 0, 0, dp(8))
            layoutParams = lp
        }

        val btnMinus5 = makePillButton("-5", Color.rgb(38, 43, 54), Color.WHITE, 44) {
            updateBpm(PolymEngine.nativeGetBpm() - 5)
            savePrefs()
        }
        val btnMinus = makePillButton("-", Color.rgb(46, 53, 66), Color.WHITE, 42) {
            updateBpm(PolymEngine.nativeGetBpm() - 1)
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(40)).apply {
                setMargins(dp(4), 0, 0, 0)
            }
        }

        val startBpm = PolymEngine.nativeGetBpm()
        tvBpm = TextView(this).apply {
            text = "$startBpm BPM"
            setTextColor(Color.WHITE)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 17f)
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            minWidth = dp(92)
            setPadding(dp(8), 0, dp(8), 0)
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

        val btnPlus = makePillButton("+", Color.rgb(46, 53, 66), Color.WHITE, 42) {
            updateBpm(PolymEngine.nativeGetBpm() + 1)
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(40)).apply {
                setMargins(0, 0, dp(4), 0)
            }
        }
        val btnPlus5 = makePillButton("+5", Color.rgb(38, 43, 54), Color.WHITE, 44) {
            updateBpm(PolymEngine.nativeGetBpm() + 5)
            savePrefs()
        }
        bpmCard.addView(btnMinus5)
        bpmCard.addView(btnMinus)
        bpmCard.addView(tvBpm)
        bpmCard.addView(seekBpm)
        bpmCard.addView(btnPlus)
        bpmCard.addView(btnPlus5)
        rightCol.addView(bpmCard)
        // Area scorrevole: Voce, Speed Trainer, 4 Tracce
        val scroll = ScrollView(this).apply {
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f)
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
        rightCol.addView(scroll)
        root.addView(rightCol)
        setContentView(root)
        applyUiStrings()
        PolymEngine.initTts(this) {
            PolymEngine.reloadVoicesAsync(this, voiceEnglish, voiceFemale) {}
        }
        uiHandler.post(frameRunnable)
    }
    private fun styleCheckBox(cb: CheckBox, textColor: Int) {
        cb.setTextColor(textColor)
        cb.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15f)
        cb.typeface = Typeface.DEFAULT_BOLD
        cb.buttonTintList = android.content.res.ColorStateList.valueOf(Color.rgb(90, 165, 255))
    }
    private fun buildVoiceCard(): View {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = makeCardBg(Color.rgb(24, 28, 36))
            setPadding(dp(12), dp(10), dp(12), dp(10))
            val lp = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)
            lp.setMargins(0, 0, 0, dp(8))
            layoutParams = lp
        }
        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        cbVoice = CheckBox(this).apply {
            isChecked = voiceEnabled
            styleCheckBox(this, Color.WHITE)
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnCheckedChangeListener { _, checked ->
                voiceEnabled = checked
                PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                savePrefs()
            }
        }
        cbAnd = CheckBox(this).apply {
            isChecked = voiceAndEnabled
            styleCheckBox(this, Color.rgb(210, 218, 230))
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnCheckedChangeListener { _, checked ->
                voiceAndEnabled = checked
                PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                savePrefs()
            }
        }
        btnVoiceLang = makePillButton(if (voiceEnglish) "EN" else "IT", Color.rgb(42, 48, 60), Color.WHITE, 52) { btn ->
            voiceEnglish = !voiceEnglish
            btn.text = if (voiceEnglish) "EN" else "IT"
            PolymEngine.reloadVoicesAsync(this@MainActivity, voiceEnglish, voiceFemale) {}
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(38)).apply {
                setMargins(dp(6), 0, dp(6), 0)
            }
        }
        btnVoiceGender = makePillButton(if (voiceFemale) "F" else "M", Color.rgb(42, 48, 60), Color.WHITE, 48) { btn ->
            voiceFemale = !voiceFemale
            btn.text = if (voiceFemale) "F" else "M"
            PolymEngine.reloadVoicesAsync(this@MainActivity, voiceEnglish, voiceFemale) {}
            savePrefs()
        }.apply {
            layoutParams = LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, dp(38))
        }
        row1.addView(cbVoice)
        row1.addView(cbAnd)
        row1.addView(btnVoiceLang)
        row1.addView(btnVoiceGender)
        card.addView(row1)
        val row2 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, dp(6), 0, 0)
        }
        tvVoiceVol = TextView(this).apply {
            text = "Vol: $voiceVolume%"
            setTextColor(Color.rgb(180, 190, 205))
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            minWidth = dp(76)
        }
        val seekVol = SeekBar(this).apply {
            max = 150
            progress = voiceVolume
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                    override fun onProgressChanged(sb: SeekBar?, p: Int, fromUser: Boolean) {
                        if (fromUser) {
                            voiceVolume = p
                            tvVoiceVol.text = "Vol: $voiceVolume%"
                            PolymEngine.nativeSetVoiceOptions(voiceEnabled, voiceAndEnabled, voiceVolume)
                        }
                    }
                    override fun onStartTrackingTouch(sb: SeekBar?) {}
                    override fun onStopTrackingTouch(sb: SeekBar?) {
                        savePrefs()
                    }
                })
        }
        row2.addView(tvVoiceVol)
        row2.addView(seekVol)
        card.addView(row2)
        return card
    }
    private fun buildTrainingCard(): View {
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = makeCardBg(Color.rgb(24, 28, 36))
            setPadding(dp(12), dp(10), dp(12), dp(10))
            val lp = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)
            lp.setMargins(0, 0, 0, dp(8))
            layoutParams = lp
        }
        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        cbTrain = CheckBox(this).apply {
            isChecked = trainEnabled
            styleCheckBox(this, Color.rgb(120, 200, 255))
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnCheckedChangeListener { _, checked ->
                trainEnabled = checked
                syncTraining()
            }
        }
        val btnTargetMinus = makePillButton("-", Color.rgb(42, 48, 60), Color.WHITE, 40) {
            if (trainTargetBpm > 30) {
                trainTargetBpm -= 5
                updateTrainLabels()
                syncTraining()
            }
        }
        tvTrainTarget = TextView(this).apply {
            setTextColor(Color.WHITE)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 14f)
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            setPadding(dp(8), 0, dp(8), 0)
        }
        val btnTargetPlus = makePillButton("+", Color.rgb(42, 48, 60), Color.WHITE, 40) {
            if (trainTargetBpm < 300) {
                trainTargetBpm += 5
                updateTrainLabels()
                syncTraining()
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
            setPadding(0, dp(8), 0, 0)
        }
        val btnStepMinus = makePillButton("-", Color.rgb(42, 48, 60), Color.WHITE, 38) {
            if (trainStepBpm > 1) {
                trainStepBpm--
                updateTrainLabels()
                syncTraining()
            }
        }
        tvTrainStep = TextView(this).apply {
            setTextColor(Color.rgb(210, 220, 235))
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            gravity = Gravity.CENTER
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        }
        val btnStepPlus = makePillButton("+", Color.rgb(42, 48, 60), Color.WHITE, 38) {
            if (trainStepBpm < 30) {
                trainStepBpm++
                updateTrainLabels()
                syncTraining()
            }
        }
        val spacer = View(this).apply {
            layoutParams = LinearLayout.LayoutParams(dp(12), 1)
        }
        val btnBarsMinus = makePillButton("-", Color.rgb(42, 48, 60), Color.WHITE, 38) {
            if (trainBars > 1) {
                trainBars--
                updateTrainLabels()
                syncTraining()
            }
        }
        tvTrainBars = TextView(this).apply {
            setTextColor(Color.rgb(210, 220, 235))
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            gravity = Gravity.CENTER
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
        }
        val btnBarsPlus = makePillButton("+", Color.rgb(42, 48, 60), Color.WHITE, 38) {
            if (trainBars < 32) {
                trainBars++
                updateTrainLabels()
                syncTraining()
            }
        }
        row2.addView(btnStepMinus)
        row2.addView(tvTrainStep)
        row2.addView(btnStepPlus)
        row2.addView(spacer)
        row2.addView(btnBarsMinus)
        row2.addView(tvTrainBars)
        row2.addView(btnBarsPlus)
        card.addView(row2)
        updateTrainLabels()
        return card
    }
    private fun updateTrainLabels() {
        tvTrainTarget.text = if (uiEnglish) "Target: $trainTargetBpm" else "Obiettivo: $trainTargetBpm"
        tvTrainStep.text = "+$trainStepBpm BPM"
        tvTrainBars.text = if (uiEnglish) "every $trainBars bars" else "ogni $trainBars batt."
    }
    private fun syncTraining() {
        PolymEngine.nativeSetTraining(trainEnabled, trainTargetBpm, trainStepBpm, trainBars)
        savePrefs()
    }
    private fun buildTrackCard(track: Int): View {
        val trackColors = intArrayOf(
            Color.rgb(235, 85, 85),
            Color.rgb(70, 200, 120),
            Color.rgb(75, 150, 245),
            Color.rgb(245, 185, 55)
        )
        val card = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = makeCardBg(Color.rgb(24, 28, 36), trackColors[track])
            setPadding(dp(12), dp(10), dp(12), dp(10))
            val lp = LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)
            lp.setMargins(0, 0, 0, dp(8))
            layoutParams = lp
        }
        val row1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        val cb = CheckBox(this).apply {
            text = "Traccia ${track + 1}"
            isChecked = trackEnabled[track]
            styleCheckBox(this, trackColors[track])
            buttonTintList = android.content.res.ColorStateList.valueOf(trackColors[track])
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnCheckedChangeListener { _, isChecked ->
                trackEnabled[track] = isChecked
                syncTrack(track)
            }
        }
        val tvSubs = TextView(this).apply {
            text = "${trackSubs[track]}"
            setTextColor(Color.WHITE)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 17f)
            typeface = Typeface.DEFAULT_BOLD
            gravity = Gravity.CENTER
            minWidth = dp(34)
            setPadding(dp(6), 0, dp(6), 0)
        }
        val btnSubMinus = makePillButton("-", Color.rgb(42, 48, 60), Color.WHITE, 40) {
            if (trackSubs[track] > 1) {
                trackSubs[track]--
                tvSubs.text = "${trackSubs[track]}"
                syncTrack(track)
            }
        }
        val btnSubPlus = makePillButton("+", Color.rgb(42, 48, 60), Color.WHITE, 40) {
            if (trackSubs[track] < 16) {
                trackSubs[track]++
                tvSubs.text = "${trackSubs[track]}"
                syncTrack(track)
            }
        }
        val spinnerSound = Spinner(this).apply {
            background = makeCardBg(Color.rgb(42, 48, 60))
            setPadding(dp(8), 0, dp(8), 0)
            layoutParams = LinearLayout.LayoutParams(dp(135), dp(40)).apply {
                setMargins(dp(8), 0, 0, 0)
            }
            val adapter = object : ArrayAdapter<String>(
                this@MainActivity,
                android.R.layout.simple_spinner_item,
                soundNames
            ) {
                override fun getView(position: Int, convertView: View?, parent: ViewGroup): View {
                    val v = super.getView(position, convertView, parent) as TextView
                    v.setTextColor(Color.WHITE)
                    v.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14f)
                    v.typeface = Typeface.DEFAULT_BOLD
                    return v
                }
                override fun getDropDownView(position: Int, convertView: View?, parent: ViewGroup): View {
                    val v = super.getDropDownView(position, convertView, parent) as TextView
                    v.setTextColor(Color.WHITE)
                    v.setBackgroundColor(Color.rgb(32, 37, 48))
                    v.setPadding(dp(14), dp(12), dp(14), dp(12))
                    return v
                }
            }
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
        val row2 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setPadding(0, dp(6), 0, 0)
        }
        val tvVol = TextView(this).apply {
            text = "Vol: ${trackVols[track]}%"
            setTextColor(Color.rgb(180, 190, 205))
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            minWidth = dp(76)
        }
        val seekVol = SeekBar(this).apply {
            max = 100
            progress = trackVols[track]
            layoutParams = LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                    override fun onProgressChanged(sb: SeekBar?, p: Int, fromUser: Boolean) {
                        if (fromUser) {
                            trackVols[track] = p
                            tvVol.text = "Vol: ${trackVols[track]}%"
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
        row2.addView(tvVol)
        row2.addView(seekVol)
        card.addView(row2)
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
        btnUiLang.text = if (uiEnglish) "EN" else "IT"
        cbVoice.text = if (uiEnglish) "Voice" else "Voce"
        cbAnd.text = if (uiEnglish) "+ and" else "+ e"
        cbTrain.text = if (uiEnglish) "Trainer" else "Training"
        if (::tvTrainTarget.isInitialized) updateTrainLabels()
    }
    private fun toggleRun() {
        if (PolymEngine.nativeIsRunning()) {
            PolymEngine.nativeStop()
            btnStart.text = "START"
            btnStart.background = makeCardBg(Color.rgb(35, 134, 54), Color.rgb(65, 180, 90))
        } else {
            if (PolymEngine.nativeStart()) {
                btnStart.text = "STOP"
                btnStart.background = makeCardBg(Color.rgb(218, 54, 51), Color.rgb(245, 95, 90))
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
    private fun showCreditsDialog() {
        val verName = try {
            packageManager.getPackageInfo(packageName, 0).versionName ?: "1.2.8"
        } catch (e: Exception) {
            "1.2.8"
        }

        val title = if (uiEnglish) "About Polym v$verName" else "Informazioni su Polym v$verName"
        val message = if (uiEnglish) {
            "Sample-accurate 4-track vocal polymetronome.\n\n" +
            "Author: Paolo Tagliavini (ptagliav)\n" +
            "License: MIT Open Source\n\n" +
            "Credits & Technologies:\n" +
            "• Audio Engine: miniaudio (44.1 kHz 64-bit clock)\n" +
            "• Native Core: C11 / Android NDK (JNI)\n" +
            "• Voice Synthesis: Android TextToSpeech\n" +
            "• Desktop Edition: GTK3, Cairo & libespeak-ng"
        } else {
            "Polimetronomo vocale a 4 tracce con precisione al singolo campione.\n\n" +
            "Autore: Paolo Tagliavini (ptagliav)\n" +
            "Licenza: MIT Open Source\n\n" +
            "Crediti e Tecnologie:\n" +
            "• Motore Audio: miniaudio (clock 44.1 kHz a 64-bit)\n" +
            "• Core Nativo: C11 / Android NDK (JNI)\n" +
            "• Sintesi Vocale: Android TextToSpeech\n" +
            "• Edizione Desktop: GTK3, Cairo e libespeak-ng"
        }

        val closeText = if (uiEnglish) "Close" else "Chiudi"

        AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(title)
            .setMessage(message)
            .setPositiveButton(closeText, null)
            .setNeutralButton("GitHub") { _, _ ->
                val intent = Intent(Intent.ACTION_VIEW, Uri.parse("https://github.com"))
                startActivity(intent)
            }
            .show()
    }

    override fun onDestroy() {
        uiHandler.removeCallbacks(frameRunnable)
        PolymEngine.shutdown()
        super.onDestroy()
    }
}
