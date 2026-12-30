package com.ptagliav.polym
import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.min
import kotlin.math.sin
class VisualizerView @JvmOverloads constructor(
    context: Context,
    attrs: AttributeSet? = null
) : View(context, attrs) {
    var circularMode: Boolean = true
    private val state = FloatArray(2 + 4 * 19)
    private val trackColors = intArrayOf(
        Color.rgb(230, 77, 77),
        Color.rgb(64, 191, 115),
        Color.rgb(64, 140, 242),
        Color.rgb(242, 179, 51)
    )
    private val bgPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.rgb(24, 26, 32)
        style = Paint.Style.FILL
    }
    private val ringPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 3f
    }
    private val polyPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 5f
    }
    private val nodePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.FILL
    }
    private val nodeStrokePaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        color = Color.WHITE
        strokeWidth = 3f
    }
    private val handPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.argb(210, 255, 255, 255)
        strokeWidth = 4f
        strokeCap = Paint.Cap.ROUND
    }
    private val textPaint = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.WHITE
        textAlign = Paint.Align.CENTER
        textSize = 26f
        isFakeBoldText = true
    }
    private data class HitNode(val track: Int, val beat: Int, val x: Float, val y: Float, val r: Float)
    private val hitNodes = mutableListOf<HitNode>()
    fun updateState(newState: FloatArray) {
        System.arraycopy(newState, 0, state, 0, state.size)
        invalidate()
    }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        hitNodes.clear()
        val w = width.toFloat()
        val h = height.toFloat()
        canvas.drawRoundRect(0f, 0f, w, h, 24f, 24f, bgPaint)
        if (circularMode) {
            drawCircular(canvas, w, h)
        } else {
            drawLinear(canvas, w, h)
        }
    }
    private fun drawCircular(canvas: Canvas, w: Float, h: Float) {
        val cx = w / 2f
        val cy = h / 2f
        val maxR = min(w, h) * 0.43f
        val progress = state[0]
        for (t in 0 until 4) {
            val off = 2 + t * 19
            val enabled = state[off] > 0.5f
            if (!enabled) continue
            val subs = state[off + 1].toInt().coerceIn(1, 16)
            val curBeat = state[off + 2].toInt()
            val radius = maxR * (1.0f - t * 0.21f)
            val baseColor = trackColors[t]
            ringPaint.color = Color.argb(60, Color.red(baseColor), Color.green(baseColor), Color.blue(baseColor))
            canvas.drawCircle(cx, cy, radius, ringPaint)
            if (subs >= 2) {
                val path = Path()
                for (b in 0 until subs) {
                    val angle = (-PI / 2.0) + (2.0 * PI * b / subs)
                    val nx = cx + (radius * cos(angle)).toFloat()
                    val ny = cy + (radius * sin(angle)).toFloat()
                    if (b == 0) path.moveTo(nx, ny) else path.lineTo(nx, ny)
                }
                path.close()
                polyPaint.color = Color.argb(140, Color.red(baseColor), Color.green(baseColor), Color.blue(baseColor))
                canvas.drawPath(path, polyPaint)
            }
            for (b in 0 until subs) {
                val bState = state[off + 3 + b].toInt()
                val angle = (-PI / 2.0) + (2.0 * PI * b / subs)
                val nx = cx + (radius * cos(angle)).toFloat()
                val ny = cy + (radius * sin(angle)).toFloat()
                val isActive = (b == curBeat)
                val nodeR = when (bState) {
                    0 -> 14f
                    2 -> 24f
                    3 -> 28f
                    4 -> 14f
                    else -> 19f
                } * (if (isActive) 1.3f else 1.0f)
                if (bState == 4) {
                    nodePaint.color = Color.rgb(60, 64, 74)
                } else if (isActive) {
                    nodePaint.color = Color.WHITE
                } else {
                    nodePaint.color = baseColor
                }
                canvas.drawCircle(nx, ny, nodeR, nodePaint)
                if (bState == 2 || bState == 3 || isActive) {
                    canvas.drawCircle(nx, ny, nodeR, nodeStrokePaint)
                }
                textPaint.color = if (isActive && bState != 4) Color.BLACK else Color.WHITE
                textPaint.textSize = nodeR * 0.85f
                canvas.drawText("${b + 1}", nx, ny + textPaint.textSize * 0.35f, textPaint)
                hitNodes.add(HitNode(t, b, nx, ny, nodeR + 18f))
            }
        }
        val handAngle = (-PI / 2.0) + (2.0 * PI * progress)
        val hx = cx + (maxR * 1.05f * cos(handAngle)).toFloat()
        val hy = cy + (maxR * 1.05f * sin(handAngle)).toFloat()
        canvas.drawLine(cx, cy, hx, hy, handPaint)
    }
    private fun drawLinear(canvas: Canvas, w: Float, h: Float) {
        val pad = 32f
        val usableW = w - pad * 2f
        val rowH = (h - pad * 2f) / 4f
        val progress = state[0]
        for (t in 0 until 4) {
            val off = 2 + t * 19
            if (state[off] <= 0.5f) continue
            val subs = state[off + 1].toInt().coerceIn(1, 16)
            val curBeat = state[off + 2].toInt()
            val cy = pad + rowH * (t + 0.5f)
            val cellW = usableW / subs
            val baseColor = trackColors[t]
            for (b in 0 until subs) {
                val bState = state[off + 3 + b].toInt()
                val cx = pad + cellW * (b + 0.5f)
                val isActive = (b == curBeat)
                val r = min(cellW * 0.36f, rowH * 0.34f)
                nodePaint.color = when {
                    bState == 4 -> Color.rgb(60, 64, 74)
                    isActive -> Color.WHITE
                    else -> baseColor
                }
                canvas.drawCircle(cx, cy, r, nodePaint)
                if (bState == 2 || bState == 3) {
                    canvas.drawCircle(cx, cy, r, nodeStrokePaint)
                }
                textPaint.color = if (isActive && bState != 4) Color.BLACK else Color.WHITE
                textPaint.textSize = r * 0.8f
                canvas.drawText("${b + 1}", cx, cy + textPaint.textSize * 0.35f, textPaint)
                hitNodes.add(HitNode(t, b, cx, cy, r + 14f))
            }
        }
        val lineX = pad + usableW * progress
        canvas.drawLine(lineX, pad * 0.6f, lineX, h - pad * 0.6f, handPaint)
    }
    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action == MotionEvent.ACTION_DOWN) {
            for (node in hitNodes) {
                if (hypot((event.x - node.x).toDouble(), (event.y - node.y).toDouble()) <= node.r) {
                    PolymEngine.nativeCycleBeatState(node.track, node.beat)
                    performClick()
                    return true
                }
            }
        }
        return super.onTouchEvent(event)
    }
    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
