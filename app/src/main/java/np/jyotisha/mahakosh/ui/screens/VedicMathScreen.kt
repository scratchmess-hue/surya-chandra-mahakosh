package np.jyotisha.mahakosh.ui.screens

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.horizontalScroll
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
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.ui.theme.HimalDhakaColors
import kotlin.math.cos
import kotlin.math.sin
import kotlin.random.Random

@Composable
fun VedicMathScreen() {
    var selectedModule by remember { mutableIntStateOf(0) }
    var numA by remember { mutableStateOf("97") }
    var numB by remember { mutableStateOf("94") }
    var simStep by remember { mutableIntStateOf(3) }
    var elongationDeg by remember { mutableFloatStateOf(72f) }

    // Speed Mastery Arena state
    var drillA by remember { mutableIntStateOf(96) }
    var drillB by remember { mutableIntStateOf(93) }
    var drillInput by remember { mutableStateOf("") }
    var score by remember { mutableIntStateOf(0) }
    var streak by remember { mutableIntStateOf(0) }
    var drillFeedback by remember { mutableStateOf("") }

    val modules = listOf(
        "1. Nikhilam (Base 100)",
        "2. Urdhva-Tiryagbhyam",
        "3. Duplex Squaring",
        "4. Algebraic Sutras",
        "5. Beejank & Speed Arena",
        "6. Jyotisha Ganita Lab"
    )

    val a = numA.toLongOrNull() ?: 97L
    val b = numB.toLongOrNull() ?: 94L
    val da = a - 100L
    val db = b - 100L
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
                Row(modifier = Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    modules.forEachIndexed { idx, title ->
                        FilterChip(
                            selected = selectedModule == idx,
                            onClick = { selectedModule = idx },
                            label = { Text(title, fontSize = 11.sp) }
                        )
                    }
                }
            }
        }

        when (selectedModule) {
            0, 1, 2, 3 -> {
                Card(shape = RoundedCornerShape(16.dp)) {
                    Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("Step-by-Step Sutra Simulator (${modules[selectedModule]})", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedTextField(value = numA, onValueChange = { numA = it }, label = { Text("A") }, modifier = Modifier.weight(1f))
                            OutlinedTextField(value = numB, onValueChange = { numB = it }, label = { Text("B") }, modifier = Modifier.weight(1f))
                        }
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                            OutlinedButton(onClick = { if (simStep > 1) simStep-- }, modifier = Modifier.weight(1f)) { Text("◀ Step") }
                            OutlinedButton(onClick = { if (simStep < 3) simStep++ }, modifier = Modifier.weight(1f)) { Text("Step ▶") }
                        }
                        HorizontalDivider()
                        if (simStep >= 1) Text("Step 1 (Base 100 Complements): $a → $da,  $b → $db", fontSize = 13.sp)
                        if (simStep >= 2) Text("Step 2 (Crosswise Sum): $a + ($db) = $leftPart", fontSize = 13.sp)
                        if (simStep >= 3) {
                            Text("Step 3 (Vertical Product): ($da) × ($db) = $rightPart", fontSize = 13.sp)
                            Text(
                                "Result: $a × $b = $product  |  Beejank: ${digitalRoot(a)}×${digitalRoot(b)} ≡ ${digitalRoot(product)} (mod 9)",
                                fontWeight = FontWeight.Bold,
                                color = HimalDhakaColors.SimrikCrimson
                            )
                        }
                        // Animated Urdhva crosswise arrow diagram
                        Canvas(modifier = Modifier.fillMaxWidth().height(90.dp)) {
                            val x1 = size.width * 0.35f
                            val x2 = size.width * 0.65f
                            val y1 = 20f
                            val y2 = 70f
                            drawCircle(HimalDhakaColors.SimrikCrimson, 10f, Offset(x1, y1))
                            drawCircle(HimalDhakaColors.SimrikCrimson, 10f, Offset(x2, y1))
                            drawCircle(HimalDhakaColors.TempleBrassGold, 10f, Offset(x1, y2))
                            drawCircle(HimalDhakaColors.TempleBrassGold, 10f, Offset(x2, y2))
                            if (simStep >= 2) {
                                drawLine(HimalDhakaColors.SimrikCrimson, Offset(x1, y1), Offset(x2, y2), strokeWidth = 3f)
                                drawLine(HimalDhakaColors.SimrikCrimson, Offset(x2, y1), Offset(x1, y2), strokeWidth = 3f)
                            }
                            if (simStep >= 3) {
                                drawLine(HimalDhakaColors.TempleBrassGold, Offset(x2, y1), Offset(x2, y2), strokeWidth = 3f)
                            }
                        }
                    }
                }
            }

            4 -> {
                // Speed Mastery Arena
                Card(shape = RoundedCornerShape(16.dp)) {
                    Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("⚡ Speed Mastery Arena (Nikhilam Drill)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                        InfoRow("Score / Streak", "$score pts  |  🔥 $streak")
                        Text("Compute mentally: $drillA × $drillB = ?", fontSize = 20.sp, fontWeight = FontWeight.Bold, color = HimalDhakaColors.SimrikCrimson)
                        OutlinedTextField(value = drillInput, onValueChange = { drillInput = it }, label = { Text("Your Answer") }, modifier = Modifier.fillMaxWidth())
                        Button(
                            onClick = {
                                val ans = drillInput.toIntOrNull()
                                val expected = drillA * drillB
                                if (ans == expected) {
                                    score += 10; streak += 1
                                    drillFeedback = "Correct! $drillA × $drillB = $expected"
                                    drillA = Random.nextInt(88, 99)
                                    drillB = Random.nextInt(88, 99)
                                    drillInput = ""
                                } else {
                                    streak = 0
                                    drillFeedback = "Not quite — $drillA × $drillB = $expected (Hint: ${drillA + (drillB - 100)} | ${(drillA - 100) * (drillB - 100)})"
                                }
                            },
                            modifier = Modifier.fillMaxWidth()
                        ) { Text("Verify Answer") }
                        if (drillFeedback.isNotEmpty()) Text(drillFeedback, fontSize = 12.sp)
                    }
                }
            }

            5 -> {
                // Module 6: Jyotisha & Patro Ganita Lab
                Card(shape = RoundedCornerShape(16.dp)) {
                    Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                        Text("🔭 Jyotisha Ganita Lab (12° Tithi & 13°20' Nakshatra)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                        val tithiIdx = (elongationDeg / 12f).toInt().coerceIn(0, 29)
                        val nakIdx = (elongationDeg / (360f / 27f)).toInt().coerceIn(0, 26)
                        Text("Elongation: ${elongationDeg.toInt()}° → ${LocalizationManager.TITHI_NAMES_NE[tithiIdx]}", fontWeight = FontWeight.SemiBold)
                        Text("Arc Position → ${LocalizationManager.NAKSHATRA_NE[nakIdx]}", fontSize = 13.sp)
                        Slider(value = elongationDeg, onValueChange = { elongationDeg = it }, valueRange = 0f..359f)
                        Canvas(modifier = Modifier.fillMaxWidth().height(180.dp)) {
                            val cx = size.width / 2f
                            val cy = size.height / 2f
                            val r = minOf(size.width, size.height) * 0.38f
                            drawCircle(HimalDhakaColors.TempleBrassGold, radius = r, center = Offset(cx, cy), style = Stroke(3f))
                            drawCircle(Color(0xFFF59E0B), radius = 14f, center = Offset(cx, cy - r))
                            val rad = Math.toRadians(elongationDeg.toDouble() - 90.0)
                            drawCircle(Color(0xFF94A3B8), radius = 11f, center = Offset(cx + r * cos(rad).toFloat(), cy + r * sin(rad).toFloat()))
                        }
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
