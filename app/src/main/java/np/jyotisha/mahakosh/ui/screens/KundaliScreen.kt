package np.jyotisha.mahakosh.ui.screens

import android.content.Intent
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
import java.util.UUID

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
    var statusMsg by remember { mutableStateOf("") }

    val y = bYear.toIntOrNull()?.coerceIn(1800, 2200) ?: 1995
    val m = bMonth.toIntOrNull()?.coerceIn(1, 12) ?: 5
    val d = bDay.toIntOrNull()?.coerceIn(1, 31) ?: 15
    val hr = bHour.toDoubleOrNull()?.coerceIn(0.0, 23.99) ?: 6.25

    val kundali = remember(y, m, d, hr, location, ephemMode) {
        NativeAstroCore.getKundali(y, m, d, hr, location, ephemMode, 0, 0)
    }
    val planets = kundali.optJSONArray("planets")
    val useDeva = language != AppLanguage.ENGLISH && language != AppLanguage.GERMAN
    val fmt = { s: String -> LocalizationManager.formatNumber(s, useNativeDigits, language) }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("जन्म कुण्डली तथा नेपाली चिना (Cheena)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                OutlinedTextField(value = personName, onValueChange = { personName = it }, label = { Text("नाम (Name)") }, modifier = Modifier.fillMaxWidth())
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedTextField(value = bYear, onValueChange = { bYear = it }, label = { Text("Year AD") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = bMonth, onValueChange = { bMonth = it }, label = { Text("Mo") }, modifier = Modifier.weight(0.7f))
                    OutlinedTextField(value = bDay, onValueChange = { bDay = it }, label = { Text("Day") }, modifier = Modifier.weight(0.7f))
                    OutlinedTextField(value = bHour, onValueChange = { bHour = it }, label = { Text("Hr") }, modifier = Modifier.weight(0.8f))
                }
            }
        }

        // Chart Style Switcher
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            FilterChip(
                selected = chartStyle == ChartStyle.NEPALI_DIAMOND,
                onClick = { chartStyle = ChartStyle.NEPALI_DIAMOND },
                label = { Text("नेपाली चिना", fontSize = 11.sp) }
            )
            FilterChip(
                selected = chartStyle == ChartStyle.SOUTH_INDIAN,
                onClick = { chartStyle = ChartStyle.SOUTH_INDIAN },
                label = { Text("South Indian", fontSize = 11.sp) }
            )
            FilterChip(
                selected = chartStyle == ChartStyle.SUDARSHANA_CHAKRA,
                onClick = { chartStyle = ChartStyle.SUDARSHANA_CHAKRA },
                label = { Text("सुदर्शन चक्र", fontSize = 11.sp) }
            )
        }

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(12.dp)) {
                KundaliCanvasView(planetsJson = planets, style = chartStyle, useDevanagari = useDeva)
                Spacer(Modifier.height(8.dp))
                val ghati = kundali.optInt("ghati", 0)
                val pala = kundali.optInt("pala", 0)
                val vipala = kundali.optInt("vipala", 0)
                val nwaran = kundali.optString("nwaran", "")
                InfoRow("इष्टकाल (Ishtakala)", fmt("$ghati घटी $pala पला $vipala विपला"))
                InfoRow("न्वारान अक्षर (Nwaran)", nwaran)
                val ganaNames = listOf("देव (Deva)", "मनुष्य (Manushya)", "राक्षस (Rakshasa)")
                val nadiNames = listOf("आदि (Adi)", "मध्य (Madhya)", "अन्त्य (Antya)")
                InfoRow("गण / नाडी", "${ganaNames[kundali.optInt("gana", 0)]} / ${nadiNames[kundali.optInt("nadi", 0)]}")
            }
        }

        // Actions: Save to StrongBox Vault & Export Print-Ready PDF
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Button(
                onClick = {
                    val lagnaR = if (planets != null && planets.length() > 9) planets.getJSONObject(9).optInt("rashi", 0) else 0
                    EncryptedVaultRepository.saveProfile(
                        context,
                        SavedCheenaProfile(
                            id = UUID.randomUUID().toString(),
                            fullName = personName,
                            birthDateBs = "$y-$m-$d AD",
                            birthTimeLocal = "$hr h",
                            birthPlace = location.name,
                            lagnaRashi = lagnaR,
                            nwaranSyllable = kundali.optString("nwaran", ""),
                            notes = "Saved offline in StrongBox AES-256-GCM vault"
                        )
                    )
                    statusMsg = "Saved '$personName' to encrypted StrongBox vault."
                },
                modifier = Modifier.weight(1f)
            ) { Text("🔒 Save to Vault") }

            OutlinedButton(
                onClick = {
                    val uri = CheenaPdfExporter.exportCheenaPdf(context, personName, "$y-$m-$d ${hr}h | ${location.name}", kundali)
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

        if (statusMsg.isNotEmpty()) {
            Text(statusMsg, fontSize = 12.sp, color = MaterialTheme.colorScheme.primary)
        }

        // Vimshottari & Yogini Dasha Summary
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text("विंशोत्तरी तथा योगिनी दशा (Dashas)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                HorizontalDivider()
                val vim = kundali.optJSONArray("vimshottari")
                if (vim != null) {
                    for (i in 0 until minOf(5, vim.length())) {
                        val v = vim.getJSONObject(i)
                        val lord = LocalizationManager.PLANET_NAMES_NE[v.optInt("lord", 0).coerceIn(0, 8)]
                        InfoRow("महा: $lord", "JD ${fmt(String.format("%.0f", v.optDouble("startJd")))} → ${fmt(String.format("%.0f", v.optDouble("endJd")))}")
                    }
                }
            }
        }
    }
}
