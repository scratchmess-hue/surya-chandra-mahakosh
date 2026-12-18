package np.jyotisha.mahakosh.ui.screens

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import np.jyotisha.mahakosh.ui.theme.HimalDhakaColors
import kotlin.math.cos
import kotlin.math.sin

@Composable
fun VedicMathScreen() {
    var selectedModule by remember { mutableIntStateOf(0) }
    var numA by remember { mutableStateOf("97") }
    var numB by remember { mutableStateOf("94") }
    var elongationDeg by remember { mutableFloatStateOf(72f) }

    val modules = listOf(
        "1. Foundations & Complements (निखिलम्)",
        "2. Urdhva-Tiryagbhyam (ऊर्ध्वतिर्यग्भ्याम्)",
        "3. Squares & Duplex (द्वन्द्वयोग)",
        "4. Algebra & Equations (शून्यं साम्यसमुच्चये)",
        "5. Divisibility & Beejank (बीजाङ्क)",
        "6. Jyotisha & Patro Ganita Lab"
    )

    val a = numA.toLongOrNull() ?: 97L
    val b = numB.toLongOrNull() ?: 94L
    val base = 100L
    val da = a - base
    val db = b - base
    val leftPart = a + db
    val rightPart = da * db
    val product = a * b

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("🧮 वैदिक गणित (16 Sutras & 13 Sub-Sutras)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                modules.forEachIndexed { idx, title ->
                    FilterChip(
                        selected = selectedModule == idx,
                        onClick = { selectedModule = idx },
                        label = { Text(title, fontSize = 12.sp) }
                    )
                }
            }
        }

        if (selectedModule < 5) {
            Card(shape = RoundedCornerShape(16.dp)) {
                Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("Live Sutra Simulator (Nikhilam Base 100 & Urdhva)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        OutlinedTextField(value = numA, onValueChange = { numA = it }, label = { Text("Number A") }, modifier = Modifier.weight(1f))
                        OutlinedTextField(value = numB, onValueChange = { numB = it }, label = { Text("Number B") }, modifier = Modifier.weight(1f))
                    }
                    HorizontalDivider()
                    Text("Step 1 (Deficiency from 100): $a → $da,  $b → $db", fontSize = 13.sp)
                    Text("Step 2 (Cross Sum): $a + ($db) = $leftPart", fontSize = 13.sp)
                    Text("Step 3 (Vertical Product): ($da) × ($db) = $rightPart", fontSize = 13.sp)
                    Text("Result: $a × $b = $product  |  Beejank Check: ${digitalRoot(a)}×${digitalRoot(b)} ≡ ${digitalRoot(product)} (mod 9)", fontWeight = FontWeight.Bold, color = HimalDhakaColors.SimrikCrimson)
                }
            }
        } else {
            // Module 6: Interactive Jyotisha & Patro Ganita Lab
            Card(shape = RoundedCornerShape(16.dp)) {
                Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Text("🔭 Jyotisha Ganita Lab — Tithi Elongation (12°/Tithi)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                    val tithiNum = (elongationDeg / 12f).toInt() + 1
                    Text("Sun-Moon Elongation: ${elongationDeg.toInt()}° → Tithi #$tithiNum", fontWeight = FontWeight.SemiBold)
                    Slider(value = elongationDeg, onValueChange = { elongationDeg = it }, valueRange = 0f..359f)
                    Canvas(modifier = Modifier.fillMaxWidth().height(180.dp)) {
                        val cx = size.width / 2f
                        val cy = size.height / 2f
                        val r = minOf(size.width, size.height) * 0.38f
                        drawCircle(HimalDhakaColors.TempleBrassGold, radius = r, center = Offset(cx, cy), style = Stroke(3f))
                        // Sun fixed at 0 deg (top)
                        drawCircle(Color(0xFFF59E0B), radius = 14f, center = Offset(cx, cy - r))
                        // Moon at elongationDeg
                        val rad = Math.toRadians(elongationDeg.toDouble() - 90.0)
                        val mx = cx + r * cos(rad).toFloat()
                        val my = cy + r * sin(rad).toFloat()
                        drawCircle(Color(0xFF94A3B8), radius = 11f, center = Offset(mx, my))
                    }
                }
            }
        }
    }
}

private fun digitalRoot(n: Long): Long {
    val v = kotlin.math.abs(n)
    return if (v == 0L) 0L else 1L + (v - 1L) % 9L
}
