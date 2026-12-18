package np.jyotisha.mahakosh.ui.screens

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import np.jyotisha.mahakosh.data.AppLanguage
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import np.jyotisha.mahakosh.ui.components.PalpaliDhakaDivider
import np.jyotisha.mahakosh.ui.theme.HimalDhakaColors
import java.util.Calendar
import kotlin.math.floor

@Composable
fun PatroScreen(
    location: ObserverLocation,
    language: AppLanguage,
    isLunarPrimary: Boolean,
    ephemMode: Int,
    useNativeDigits: Boolean
) {
    val cal = remember { Calendar.getInstance() }
    var gYear by remember { mutableIntStateOf(cal.get(Calendar.YEAR)) }
    var gMonth by remember { mutableIntStateOf(cal.get(Calendar.MONTH) + 1) }
    var gDay by remember { mutableIntStateOf(cal.get(Calendar.DAY_OF_MONTH)) }
    var purnimantaMode by remember { mutableStateOf(true) }

    val data = remember(gYear, gMonth, gDay, location, ephemMode) {
        NativeAstroCore.getDailyPanchanga(gYear, gMonth, gDay, location, ephemMode, 0)
    }

    val fmt = { s: String -> LocalizationManager.formatNumber(s, useNativeDigits, language) }

    fun jdToLocalTime(jdUt: Double): String {
        val local = jdUt + 0.5 + location.tzOffsetHours / 24.0
        val frac = local - floor(local)
        val totalMin = (frac * 1440.0).toInt().coerceIn(0, 1439)
        return fmt(String.format("%02d:%02d", totalMin / 60, totalMin % 60))
    }

    val bsY = data.optInt("bsYear", 2083)
    val bsM = data.optInt("bsMonth", 1)
    val bsD = data.optInt("bsDay", 1)
    val nsY = data.optInt("nsLunarYear", 1147)
    val nsM = data.optInt("nsLunarMonth", 1)
    val nsPak = data.optInt("nsLunarPaksha", 0)
    val nsTithi = data.optInt("nsLunarTithi", 1)
    val tithiIdx = data.optInt("tithiIdx", 0)
    val nakIdx = data.optInt("nakshatraIdx", 0)
    val vaaraIdx = data.optInt("vaara", 0)
    val moonIllum = data.optDouble("moonIllum", 50.0)

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Date Navigation Card
        Card(
            shape = RoundedCornerShape(16.dp),
            colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
        ) {
            Column(modifier = Modifier.padding(14.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    OutlinedButton(onClick = {
                        val c = Calendar.getInstance().apply { set(gYear, gMonth - 1, gDay); add(Calendar.DAY_OF_MONTH, -1) }
                        gYear = c.get(Calendar.YEAR); gMonth = c.get(Calendar.MONTH) + 1; gDay = c.get(Calendar.DAY_OF_MONTH)
                    }) { Text("◀ अघिल्लो") }

                    Text(
                        text = fmt("$gYear-${"%02d".format(gMonth)}-${"%02d".format(gDay)}"),
                        fontWeight = FontWeight.Bold,
                        fontSize = 15.sp,
                        color = HimalDhakaColors.SimrikCrimson
                    )

                    OutlinedButton(onClick = {
                        val c = Calendar.getInstance().apply { set(gYear, gMonth - 1, gDay); add(Calendar.DAY_OF_MONTH, 1) }
                        gYear = c.get(Calendar.YEAR); gMonth = c.get(Calendar.MONTH) + 1; gDay = c.get(Calendar.DAY_OF_MONTH)
                    }) { Text("अर्को ▶") }
                }

                Spacer(Modifier.height(10.dp))
                PalpaliDhakaDivider()
                Spacer(Modifier.height(10.dp))

                // Unified Solar & Lunar Header
                if (!isLunarPrimary) {
                    Text(
                        text = "☀️ वि.सं. ${fmt("$bsY")} ${LocalizationManager.BS_MONTHS_NE[(bsM - 1).coerceIn(0, 11)]} ${fmt("$bsD")} (${LocalizationManager.VAARA_NE[vaaraIdx]})",
                        fontWeight = FontWeight.Bold,
                        fontSize = 20.sp,
                        color = MaterialTheme.colorScheme.primary
                    )
                    Text(
                        text = "🌙 ने.सं. ${fmt("$nsY")} ${LocalizationManager.NS_MONTHS_NE[(nsM - 1).coerceIn(0, 11)]} ${if (nsPak == 0) "थ्वः" else "गाः"} ${fmt("$nsTithi")} (${LocalizationManager.NS_MONTHS_NEWA[(nsM - 1).coerceIn(0, 11)]})",
                        fontSize = 14.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                } else {
                    Text(
                        text = "🌙 ने.सं. ${fmt("$nsY")} ${LocalizationManager.NS_MONTHS_NE[(nsM - 1).coerceIn(0, 11)]} ${if (nsPak == 0) "थ्वः" else "गाः"} ${fmt("$nsTithi")}",
                        fontWeight = FontWeight.Bold,
                        fontSize = 20.sp,
                        color = MaterialTheme.colorScheme.primary
                    )
                    Text(
                        text = "☀️ वि.सं. ${fmt("$bsY")} ${LocalizationManager.BS_MONTHS_NE[(bsM - 1).coerceIn(0, 11)]} ${fmt("$bsD")} | कलि ${fmt("${data.optInt("kaliYuga")}")}",
                        fontSize = 14.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
        }

        // Panchanga 5 Limbs Card
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("पञ्चाङ्ग (Panchanga)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                    TextButton(onClick = { purnimantaMode = !purnimantaMode }) {
                        Text(if (purnimantaMode) "पूर्णिमान्त (Purnimanta)" else "अमान्त (Amanta)", fontSize = 12.sp)
                    }
                }
                HorizontalDivider()
                InfoRow("तिथि (Tithi)", "${LocalizationManager.TITHI_NAMES_NE[tithiIdx]} (समाप्ति ${jdToLocalTime(data.optDouble("tithiEndJd"))})")
                InfoRow("नक्षत्र (Nakshatra)", "${LocalizationManager.NAKSHATRA_NE[nakIdx]} (समाप्ति ${jdToLocalTime(data.optDouble("nakshatraEndJd"))})")
                InfoRow("चन्द्र प्रकाश (Moon Illum.)", "${fmt(String.format("%.1f%%", moonIllum))} | ${if (data.optBoolean("adhikaMasa")) "अधिकमास (Adhika)" else "शुद्ध मास"}")
                InfoRow("सूर्योदय / सूर्यास्त", "${jdToLocalTime(data.optDouble("sunriseJd"))} / ${jdToLocalTime(data.optDouble("sunsetJd"))}")
                InfoRow("चन्द्रोदय / चन्द्रास्त", "${jdToLocalTime(data.optDouble("moonriseJd"))} / ${jdToLocalTime(data.optDouble("moonsetJd"))}")
                InfoRow("दिनमान (Dinamana)", fmt(String.format("%.2f hrs", data.optDouble("dinamanaHours", 12.0))))
            }
        }

        // Dinamana Muhurta & Ashubha Timings Card
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("मुहूर्त तथा अशुभ काल (Dinamana Timings)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                HorizontalDivider()
                InfoRow("ब्रह्म मुहूर्त (Brahma)", "${jdToLocalTime(data.optDouble("brahmaStart"))} – ${jdToLocalTime(data.optDouble("brahmaEnd"))}")
                InfoRow("अभिजित् मुहूर्त (Abhijit)", "${jdToLocalTime(data.optDouble("abhijitStart"))} – ${jdToLocalTime(data.optDouble("abhijitEnd"))}")
                InfoRow("राहु काल (Rahu Kalam)", "${jdToLocalTime(data.optDouble("rahuStart"))} – ${jdToLocalTime(data.optDouble("rahuEnd"))}")
                InfoRow("यमगण्ड (Yamaganda)", "${jdToLocalTime(data.optDouble("yamaStart"))} – ${jdToLocalTime(data.optDouble("yamaEnd"))}")
                InfoRow("गुलिक काल (Gulika)", "${jdToLocalTime(data.optDouble("gulikaStart"))} – ${jdToLocalTime(data.optDouble("gulikaEnd"))}")
            }
        }
    }
}

@Composable
fun InfoRow(label: String, value: String) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(label, fontSize = 13.sp, color = MaterialTheme.colorScheme.onSurfaceVariant)
        Text(value, fontSize = 13.sp, fontWeight = FontWeight.SemiBold)
    }
}
