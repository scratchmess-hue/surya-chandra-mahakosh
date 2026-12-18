package np.jyotisha.mahakosh.ui.screens

import android.content.Intent
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import np.jyotisha.mahakosh.data.AppLanguage
import np.jyotisha.mahakosh.data.CheenaPdfExporter
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import np.jyotisha.mahakosh.security.EncryptedVaultRepository
import np.jyotisha.mahakosh.security.SavedCheenaProfile
import np.jyotisha.mahakosh.ui.components.ChartStyle
import np.jyotisha.mahakosh.ui.components.KundaliCanvasView
import org.json.JSONArray
import org.json.JSONObject
import java.util.UUID
import kotlin.math.floor

@Composable
fun KundaliScreen(
    location: ObserverLocation,
    language: AppLanguage,
    ephemMode: Int,
    useNativeDigits: Boolean
) {
    val context = LocalContext.current
    var personName by remember { mutableStateOf("Aarav Sharma") }
    var bYear by remember { mutableStateOf("1995") }
    var bMonth by remember { mutableStateOf("5") }
    var bDay by remember { mutableStateOf("15") }
    var bHour by remember { mutableStateOf("6.25") }
    var chartStyle by remember { mutableStateOf(ChartStyle.NEPALI_DIAMOND) }
    var vargaIdx by remember { mutableIntStateOf(0) } // 0=D1..15=D60
    var houseSys by remember { mutableIntStateOf(0) } // 0=Whole, 1=Sripati, 2=Equal, 3=Placidus
    var statusMsg by remember { mutableStateOf("") }

    val y = bYear.toIntOrNull()?.coerceIn(1800, 2200) ?: 1995
    val m = bMonth.toIntOrNull()?.coerceIn(1, 12) ?: 5
    val d = bDay.toIntOrNull()?.coerceIn(1, 31) ?: 15
    val hr = bHour.toDoubleOrNull()?.coerceIn(0.0, 23.99) ?: 6.25

    val kundali = remember(y, m, d, hr, location, ephemMode, houseSys) {
        NativeAstroCore.getKundali(y, m, d, hr, location, ephemMode, 0, houseSys)
    }
    val planets = kundali.optJSONArray("planets")
    val vargas = kundali.optJSONArray("vargas")

    // Build a JSONArray of planets mapped to the selected Varga chart (D1..D60)
    val displayPlanets = remember(planets, vargas, vargaIdx) {
        if (vargaIdx == 0 || planets == null || vargas == null || vargaIdx >= vargas.length()) {
            planets
        } else {
            val vArr = vargas.getJSONArray(vargaIdx)
            val out = JSONArray()
            for (i in 0 until minOf(10, planets.length())) {
                val orig = planets.getJSONObject(i)
                out.put(JSONObject(orig.toString()).apply {
                    put("rashi", vArr.optInt(i, orig.optInt("rashi", 0)))
                })
            }
            out
        }
    }

    val deva = LocalizationManager.isDeva(language)
    val fmt = { s: String -> LocalizationManager.formatNumber(s, useNativeDigits, language) }
    val vargaLabels = listOf("D1", "D2", "D3", "D4", "D7", "D9", "D10", "D12", "D16", "D20", "D24", "D27", "D30", "D40", "D45", "D60")

    val ishta = kundali.optDouble("ishtaGhati", 0.0)
    val ghati = floor(ishta).toInt()
    val palaRem = (ishta - ghati) * 60.0
    val pala = floor(palaRem).toInt()
    val vipala = floor((palaRem - pala) * 60.0).toInt()
    val nwaranIdx = kundali.optInt("nwaran", 0).coerceIn(0, 107)
    val nwaranSyllable = LocalizationManager.NWARAN_108[nwaranIdx]

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Birth Input Card
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text(if (deva) "जन्म कुण्डली तथा नेपाली चिना" else "Janma Kundali & Nepali Cheena", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                OutlinedTextField(value = personName, onValueChange = { personName = it }, label = { Text("Name") }, modifier = Modifier.fillMaxWidth())
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedTextField(value = bYear, onValueChange = { bYear = it }, label = { Text("AD Yr") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = bMonth, onValueChange = { bMonth = it }, label = { Text("Mo") }, modifier = Modifier.weight(0.7f))
                    OutlinedTextField(value = bDay, onValueChange = { bDay = it }, label = { Text("Day") }, modifier = Modifier.weight(0.7f))
                    OutlinedTextField(value = bHour, onValueChange = { bHour = it }, label = { Text("Hr") }, modifier = Modifier.weight(0.8f))
                }
                Row(modifier = Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    listOf("Whole Sign", "Sripati", "Equal", "Placidus").forEachIndexed { idx, lbl ->
                        FilterChip(selected = houseSys == idx, onClick = { houseSys = idx }, label = { Text(lbl, fontSize = 11.sp) })
                    }
                }
            }
        }

        // Chart Style + 16 Shodashvarga Selector
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            FilterChip(selected = chartStyle == ChartStyle.NEPALI_DIAMOND, onClick = { chartStyle = ChartStyle.NEPALI_DIAMOND }, label = { Text("नेपाली चिना", fontSize = 11.sp) })
            FilterChip(selected = chartStyle == ChartStyle.SOUTH_INDIAN, onClick = { chartStyle = ChartStyle.SOUTH_INDIAN }, label = { Text("South Indian", fontSize = 11.sp) })
            FilterChip(selected = chartStyle == ChartStyle.SUDARSHANA_CHAKRA, onClick = { chartStyle = ChartStyle.SUDARSHANA_CHAKRA }, label = { Text("सुदर्शन चक्र", fontSize = 11.sp) })
        }

        Row(modifier = Modifier.horizontalScroll(rememberScrollState()), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            vargaLabels.forEachIndexed { idx, lbl ->
                FilterChip(selected = vargaIdx == idx, onClick = { vargaIdx = idx }, label = { Text(lbl, fontSize = 11.sp) })
            }
        }

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text("Chart: ${vargaLabels[vargaIdx]}", fontWeight = FontWeight.Bold, fontSize = 13.sp)
                KundaliCanvasView(planetsJson = displayPlanets, style = chartStyle, useDevanagari = deva)
                Spacer(Modifier.height(6.dp))
                InfoRow("वि.सं. / ने.सं.", "BS ${fmt("${kundali.optInt("bsY")}-${kundali.optInt("bsM")}-${kundali.optInt("bsD")}")} | NS ${fmt("${kundali.optInt("nsY")}")}")
                InfoRow("इष्टकाल (Ishtakala)", fmt("$ghati घटी $pala पला $vipala विपला"))
                InfoRow("न्वारान अक्षर (Nwaran)", nwaranSyllable)
                val ganaNames = listOf("Deva", "Manushya", "Rakshasa")
                val nadiNames = listOf("Adi", "Madhya", "Antya")
                InfoRow("Gana / Nadi / Manglik", "${ganaNames[kundali.optInt("gana").coerceIn(0,2)]} / ${nadiNames[kundali.optInt("nadi").coerceIn(0,2)]} / ${if (kundali.optBoolean("manglik")) (if (kundali.optBoolean("manglikCancelled")) "Cancelled" else "Yes") else "No"}")
            }
        }

        // Save to StrongBox Vault & Export Print-Ready PDF
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(
                onClick = {
                    val lagnaR = if (planets != null && planets.length() > 9) planets.getJSONObject(9).optInt("rashi", 0) else 0
                    EncryptedVaultRepository.saveProfile(
                        context,
                        SavedCheenaProfile(
                            id = UUID.randomUUID().toString(),
                            fullName = personName,
                            birthDateBs = "$y-$m-$d AD (BS ${kundali.optInt("bsY")}-${kundali.optInt("bsM")}-${kundali.optInt("bsD")})",
                            birthTimeLocal = "$hr h",
                            birthPlace = location.name,
                            lagnaRashi = lagnaR,
                            nwaranSyllable = nwaranSyllable,
                            notes = "Saved offline in StrongBox AES-256-GCM vault"
                        )
                    )
                    statusMsg = "Saved '$personName' to StrongBox vault."
                },
                modifier = Modifier.weight(1f)
            ) { Text("🔒 Save to Vault") }

            OutlinedButton(
                onClick = {
                    val pdfJson = JSONObject(kundali.toString()).apply {
                        put("ghati", ghati); put("pala", pala); put("vipala", vipala); put("nwaran", nwaranSyllable)
                    }
                    val uri = CheenaPdfExporter.exportCheenaPdf(context, personName, "$y-$m-$d ${hr}h | ${location.name}", pdfJson)
                    val intent = Intent(Intent.ACTION_SEND).apply {
                        type = "application/pdf"
                        putExtra(Intent.EXTRA_STREAM, uri)
                        addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
                    }
                    context.startActivity(Intent.createChooser(intent, "Share Cheena PDF"))
                },
                modifier = Modifier.weight(1f)
            ) { Text("📄 Export PDF") }
        }
        if (statusMsg.isNotEmpty()) Text(statusMsg, fontSize = 12.sp, color = MaterialTheme.colorScheme.primary)

        // Planetary Positions + Sarvashtakavarga + Dashas
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text("ग्रह स्थिति (Planetary Longitudes & Dignity)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                HorizontalDivider()
                val digLabels = listOf("-", "Exalted", "Moola", "Own", "Friend", "Neutral", "Enemy", "Debilitated")
                if (planets != null) {
                    for (i in 0 until planets.length()) {
                        val p = planets.getJSONObject(i)
                        val rashi = LocalizationManager.RASHI_EN[p.optInt("rashi", 0).coerceIn(0, 11)].substringBefore(" ")
                        val deg = fmt(String.format("%.2f°", p.optDouble("deg")))
                        val nak = LocalizationManager.NAKSHATRA_EN[p.optInt("nak", 0).coerceIn(0, 26)]
                        val ret = if (p.optBoolean("retro")) " (R)" else ""
                        val dig = digLabels[p.optInt("dignity", 0).coerceIn(0, 7)]
                        InfoRow("${LocalizationManager.PLANET_NAMES_EN[i]}$ret", "$rashi $deg • $nak P${p.optInt("pada")} [$dig]")
                    }
                }
                Spacer(Modifier.height(6.dp))
                val sav = kundali.optJSONArray("sav")
                if (sav != null) {
                    val savStr = (0 until sav.length()).joinToString(" ") { "${sav.optInt(it)}" }
                    InfoRow("Sarvashtakavarga (1..12)", savStr)
                }
            }
        }
    }
}
