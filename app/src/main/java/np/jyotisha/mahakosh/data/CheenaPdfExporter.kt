package np.jyotisha.mahakosh.data

import android.content.Context
import android.graphics.Color
import android.graphics.Paint
import android.graphics.pdf.PdfDocument
import android.net.Uri
import androidx.core.content.FileProvider
import org.json.JSONObject
import java.io.File

/**
 * Print-ready vector Cheena PDF exporter writing strictly to cache/exports/
 * and sharing via restricted FileProvider. Temporary files are purged on exit.
 */
object CheenaPdfExporter {
    fun exportCheenaPdf(
        context: Context,
        personName: String,
        birthSummary: String,
        kundaliJson: JSONObject
    ): Uri {
        val dir = File(context.cacheDir, "exports").apply { mkdirs() }
        val outFile = File(dir, "Cheena_${System.currentTimeMillis()}.pdf")

        val doc = PdfDocument()
        val pageInfo = PdfDocument.PageInfo.Builder(595, 842, 1).create() // A4
        val page = doc.startPage(pageInfo)
        val canvas = page.canvas

        val borderPaint = Paint().apply {
            color = Color.rgb(155, 28, 28) // Simrik Crimson
            style = Paint.Style.STROKE
            strokeWidth = 3f
        }
        val goldPaint = Paint().apply {
            color = Color.rgb(198, 146, 20)
            style = Paint.Style.STROKE
            strokeWidth = 1.5f
        }
        val titlePaint = Paint().apply {
            color = Color.rgb(127, 29, 29)
            textSize = 20f
            isFakeBoldText = true
            isAntiAlias = true
        }
        val textPaint = Paint().apply {
            color = Color.rgb(30, 30, 30)
            textSize = 11.5f
            isAntiAlias = true
        }

        // Traditional Border
        canvas.drawRect(24f, 24f, 571f, 818f, borderPaint)
        canvas.drawRect(30f, 30f, 565f, 812f, goldPaint)

        canvas.drawText("श्री गणेशाय नमः — जन्मपत्रिका (Traditional Nepali Cheena)", 48f, 68f, titlePaint)
        canvas.drawText("Name: $personName", 48f, 100f, textPaint)
        canvas.drawText(birthSummary, 48f, 118f, textPaint)

        val ghati = kundaliJson.optInt("ghati", 0)
        val pala = kundaliJson.optInt("pala", 0)
        val vipala = kundaliJson.optInt("vipala", 0)
        val nwaran = kundaliJson.optString("nwaran", "")
        canvas.drawText("Ishtakala: $ghati Ghati $pala Pala $vipala Vipala  |  Nwaran Syllable: $nwaran", 48f, 138f, textPaint)

        // Draw Nepali Diamond Kundali (D1)
        val cx = 297f
        val cy = 295f
        val half = 125f
        val left = cx - half
        val top = cy - half
        val right = cx + half
        val bottom = cy + half
        canvas.drawRect(left, top, right, bottom, borderPaint)
        canvas.drawLine(left, top, right, bottom, borderPaint)
        canvas.drawLine(right, top, left, bottom, borderPaint)
        canvas.drawLine(cx, top, right, cy, goldPaint)
        canvas.drawLine(right, cy, cx, bottom, goldPaint)
        canvas.drawLine(cx, bottom, left, cy, goldPaint)
        canvas.drawLine(left, cy, cx, top, goldPaint)

        val planets = kundaliJson.optJSONArray("planets")
        val lagnaRashi = if (planets != null && planets.length() > 9) planets.getJSONObject(9).optInt("rashi", 0) else 0
        val houseBuckets = Array(12) { mutableListOf<String>() }
        if (planets != null) {
            for (i in 0 until 9) {
                val p = planets.getJSONObject(i)
                val r = p.optInt("rashi", 0)
                val h = ((r - lagnaRashi + 12) % 12)
                val lbl = LocalizationManager.PLANET_SHORT_EN[i] + if (p.optBoolean("retro")) "*" else ""
                houseBuckets[h].add(lbl)
            }
        }
        val hPos = arrayOf(
            cx to (cy - 55f), (cx - 60f) to (cy - 92f), (cx - 95f) to (cy - 55f), (cx - 58f) to cy,
            (cx - 95f) to (cy + 58f), (cx - 60f) to (cy + 95f), cx to (cy + 58f), (cx + 60f) to (cy + 95f),
            (cx + 95f) to (cy + 58f), (cx + 58f) to cy, (cx + 95f) to (cy - 55f), (cx + 60f) to (cy - 92f)
        )
        for (h in 0 until 12) {
            val rNum = ((lagnaRashi + h) % 12) + 1
            val txt = "$rNum: ${houseBuckets[h].joinToString(" ")}"
            canvas.drawText(txt, hPos[h].first - 28f, hPos[h].second, textPaint)
        }

        // Planetary Longitude Table
        var y = 465f
        canvas.drawText("Planetary Positions (Sidereal Lahiri):", 48f, y, titlePaint.apply { textSize = 14f })
        y += 22f
        if (planets != null) {
            for (i in 0 until planets.length()) {
                val p = planets.getJSONObject(i)
                val rashi = LocalizationManager.RASHI_EN[p.optInt("rashi", 0)]
                val deg = String.format("%.2f°", p.optDouble("deg", 0.0))
                val nak = LocalizationManager.NAKSHATRA_EN[p.optInt("nak", 0)]
                val pada = p.optInt("pada", 1)
                canvas.drawText("${LocalizationManager.PLANET_NAMES_EN[i]}: $rashi $deg | $nak (P$pada)", 52f, y, textPaint)
                y += 18f
            }
        }

        doc.finishPage(page)
        outFile.outputStream().use { doc.writeTo(it) }
        doc.close()

        return FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", outFile)
    }

    fun purgeExports(context: Context) {
        val dir = File(context.cacheDir, "exports")
        dir.listFiles()?.forEach { it.delete() }
    }
}
