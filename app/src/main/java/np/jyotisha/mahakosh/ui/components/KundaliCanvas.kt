package np.jyotisha.mahakosh.ui.components

import android.graphics.Paint
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.nativeCanvas
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.ui.theme.HimalDhakaColors
import org.json.JSONArray
import kotlin.math.cos
import kotlin.math.sin

enum class ChartStyle {
    NEPALI_DIAMOND,
    SOUTH_INDIAN,
    SUDARSHANA_CHAKRA
}

@Composable
fun KundaliCanvasView(
    planetsJson: JSONArray?,
    style: ChartStyle,
    useDevanagari: Boolean,
    modifier: Modifier = Modifier
) {
    val lineCol = HimalDhakaColors.SimrikCrimson
    val accentCol = HimalDhakaColors.TempleBrassGold
    val labels = if (useDevanagari) LocalizationManager.PLANET_SHORT_NE else LocalizationManager.PLANET_SHORT_EN

    Canvas(
        modifier = modifier
            .fillMaxWidth()
            .aspectRatio(1f)
    ) {
        val w = size.width
        val h = size.height
        val pad = w * 0.04f
        val box = w - 2f * pad

        val lagnaRashi = if (planetsJson != null && planetsJson.length() > 9) {
            planetsJson.getJSONObject(9).optInt("rashi", 0)
        } else 0
        val moonRashi = if (planetsJson != null && planetsJson.length() > 1) {
            planetsJson.getJSONObject(1).optInt("rashi", 0)
        } else 0
        val sunRashi = if (planetsJson != null && planetsJson.length() > 0) {
            planetsJson.getJSONObject(0).optInt("rashi", 0)
        } else 0

        val textPaint = Paint().apply {
            color = android.graphics.Color.rgb(40, 25, 20)
            textSize = w * 0.036f
            textAlign = Paint.Align.CENTER
            isAntiAlias = true
            isFakeBoldText = true
        }
        val numPaint = Paint().apply {
            color = android.graphics.Color.rgb(155, 28, 28)
            textSize = w * 0.032f
            textAlign = Paint.Align.CENTER
            isAntiAlias = true
        }

        when (style) {
            ChartStyle.NEPALI_DIAMOND -> {
                drawRect(
                    color = HimalDhakaColors.CreamCard,
                    topLeft = Offset(pad, pad),
                    size = Size(box, box)
                )
                drawRect(
                    color = lineCol,
                    topLeft = Offset(pad, pad),
                    size = Size(box, box),
                    style = Stroke(width = 4f)
                )
                val cx = w / 2f
                val cy = h / 2f
                val r = pad + box
                drawLine(lineCol, Offset(pad, pad), Offset(r, r), strokeWidth = 3f)
                drawLine(lineCol, Offset(r, pad), Offset(pad, r), strokeWidth = 3f)
                drawLine(accentCol, Offset(cx, pad), Offset(r, cy), strokeWidth = 3f)
                drawLine(accentCol, Offset(r, cy), Offset(cx, r), strokeWidth = 3f)
                drawLine(accentCol, Offset(cx, r), Offset(pad, cy), strokeWidth = 3f)
                drawLine(accentCol, Offset(pad, cy), Offset(cx, pad), strokeWidth = 3f)

                val buckets = Array(12) { mutableListOf<String>() }
                if (planetsJson != null) {
                    for (i in 0 until 9) {
                        val p = planetsJson.getJSONObject(i)
                        val hr = (p.optInt("rashi", 0) - lagnaRashi + 12) % 12
                        val retro = if (p.optBoolean("retro")) "*" else ""
                        buckets[hr].add("${labels[i]}$retro")
                    }
                }
                val centers = arrayOf(
                    Offset(cx, cy - box * 0.22f),
                    Offset(cx - box * 0.24f, cy - box * 0.37f),
                    Offset(cx - box * 0.38f, cy - box * 0.22f),
                    Offset(cx - box * 0.22f, cy),
                    Offset(cx - box * 0.38f, cy + box * 0.22f),
                    Offset(cx - box * 0.24f, cy + box * 0.37f),
                    Offset(cx, cy + box * 0.22f),
                    Offset(cx + box * 0.24f, cy + box * 0.37f),
                    Offset(cx + box * 0.38f, cy + box * 0.22f),
                    Offset(cx + box * 0.22f, cy),
                    Offset(cx + box * 0.38f, cy - box * 0.22f),
                    Offset(cx + box * 0.24f, cy - box * 0.37f)
                )
                for (i in 0 until 12) {
                    val rNum = ((lagnaRashi + i) % 12) + 1
                    drawContext.canvas.nativeCanvas.drawText("$rNum", centers[i].x, centers[i].y - w * 0.025f, numPaint)
                    drawContext.canvas.nativeCanvas.drawText(buckets[i].joinToString(" "), centers[i].x, centers[i].y + w * 0.025f, textPaint)
                }
            }

            ChartStyle.SOUTH_INDIAN -> {
                drawRect(color = HimalDhakaColors.CreamCard, topLeft = Offset(pad, pad), size = Size(box, box))
                val cell = box / 4f
                for (row in 0..4) {
                    val y = pad + row * cell
                    drawLine(lineCol, Offset(pad, y), Offset(pad + box, y), strokeWidth = 2.5f)
                }
                for (col in 0..4) {
                    val x = pad + col * cell
                    drawLine(lineCol, Offset(x, pad), Offset(x, pad + box), strokeWidth = 2.5f)
                }
                // Clear center 2x2
                drawRect(
                    color = HimalDhakaColors.LoktaPaper,
                    topLeft = Offset(pad + cell + 2f, pad + cell + 2f),
                    size = Size(cell * 2f - 4f, cell * 2f - 4f)
                )
                // South Indian fixed rashi coordinates (row, col)
                val rc = arrayOf(
                    0 to 1, 0 to 2, 0 to 3, 1 to 3,
                    2 to 3, 3 to 3, 3 to 2, 3 to 1,
                    3 to 0, 2 to 0, 1 to 0, 0 to 0
                )
                val buckets = Array(12) { mutableListOf<String>() }
                buckets[lagnaRashi].add("Lg")
                if (planetsJson != null) {
                    for (i in 0 until 9) {
                        val p = planetsJson.getJSONObject(i)
                        buckets[p.optInt("rashi", 0)].add(labels[i])
                    }
                }
                for (r in 0 until 12) {
                    val cxCell = pad + (rc[r].second + 0.5f) * cell
                    val cyCell = pad + (rc[r].first + 0.5f) * cell
                    drawContext.canvas.nativeCanvas.drawText("${r + 1}", cxCell, cyCell - cell * 0.18f, numPaint)
                    drawContext.canvas.nativeCanvas.drawText(buckets[r].joinToString(" "), cxCell, cyCell + cell * 0.18f, textPaint)
                }
            }

            ChartStyle.SUDARSHANA_CHAKRA -> {
                // 3-Ring Concentric Chart: Inner=Lagna, Middle=Chandra, Outer=Surya
                val cx = w / 2f
                val cy = h / 2f
                val radii = floatArrayOf(box * 0.48f, box * 0.34f, box * 0.20f, box * 0.08f)
                for (r in radii) {
                    drawCircle(color = lineCol, radius = r, center = Offset(cx, cy), style = Stroke(width = 3f))
                }
                for (k in 0 until 12) {
                    val ang = Math.toRadians((k * 30.0) - 90.0)
                    val x1 = cx + radii[3] * cos(ang).toFloat()
                    val y1 = cy + radii[3] * sin(ang).toFloat()
                    val x2 = cx + radii[0] * cos(ang).toFloat()
                    val y2 = cy + radii[0] * sin(ang).toFloat()
                    drawLine(accentCol, Offset(x1, y1), Offset(x2, y2), strokeWidth = 2f)
                }
                val refs = intArrayOf(lagnaRashi, moonRashi, sunRashi)
                val ringMid = floatArrayOf(
                    (radii[2] + radii[3]) * 0.5f,
                    (radii[1] + radii[2]) * 0.5f,
                    (radii[0] + radii[1]) * 0.5f
                )
                for (ring in 0..2) {
                    for (hIdx in 0 until 12) {
                        val rashi = (refs[ring] + hIdx) % 12
                        val ang = Math.toRadians((hIdx * 30.0) - 75.0)
                        val tx = cx + ringMid[ring] * cos(ang).toFloat()
                        val ty = cy + ringMid[ring] * sin(ang).toFloat()
                        drawContext.canvas.nativeCanvas.drawText("${rashi + 1}", tx, ty, numPaint)
                    }
                }
            }
        }
    }
}
