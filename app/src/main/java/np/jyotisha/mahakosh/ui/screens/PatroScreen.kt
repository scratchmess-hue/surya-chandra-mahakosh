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

    // Bidirectional BS -> AD converter state
    var bsConvY by remember { mutableStateOf("2083") }
    var bsConvM by remember { mutableStateOf("1") }
    var bsConvD by remember { mutableStateOf("1") }
    var convStatus by remember { mutableStateOf("") }

    val data = remember(gYear, gMonth, gDay, location, ephemMode) {
        NativeAstroCore.getDailyPanchanga(gYear, gMonth, gDay, location, ephemMode, 0)
    }
    val eclipses = remember(gYear, gMonth, gDay, location) {
        NativeAstroCore.getLocalEclipses(gYear, gMonth, gDay, location, 3)
    }

    val deva = LocalizationManager.isDeva(language)
    val fmt = { s: String -> LocalizationManager.formatNumber(s, useNativeDigits, language) }

    fun jdToLocalTime(jdUt: Double): String {
        if (jdUt <= 0.0) return "—"
        val local = jdUt + 0.5 + location.tzOffsetHours / 24.0
        val frac = local - floor(local)
        val totalMin = (frac * 1440.0).toInt().coerceIn(0, 1439)
        return fmt(String.format("%02d:%02d", totalMin / 60, totalMin % 60))
    }

    val bsY = data.optInt("bsY", 2083)
    val bsM = (data.optInt("bsM", 1) - 1).coerceIn(0, 11)
    val bsD = data.optInt("bsD", 1)
    val nsY = data.optInt("nsY", 1147)
    val nsM = (data.optInt("nsM", 1) - 1).coerceIn(0, 11)
    val pak = data.optInt("paksha", 0)
    val tithiNum = data.optInt("tithiNum", 1)
    val tithiIdx = data.optInt("tithiIdx", 0).coerceIn(0, 29)
    val nakIdx = data.optInt("nakIdx", 0).coerceIn(0, 26)
    val vaaraIdx = data.optInt("vaara", 0).coerceIn(0, 6)
    val shakaM = ((if (purnimantaMode) data.optInt("purnimanta", 1) else data.optInt("amanta", 1)) - 1).coerceIn(0, 11)

    val bsMonthName = if (deva) LocalizationManager.BS_MONTHS_NE[bsM] else LocalizationManager.BS_MONTHS_EN[bsM]
    val nsMonthName = when (language) {
        AppLanguage.NEWARI_NEWA -> LocalizationManager.NS_MONTHS_NEWA[nsM]
        AppLanguage.ENGLISH, AppLanguage.GERMAN -> LocalizationManager.NS_MONTHS_EN[nsM]
        else -> LocalizationManager.NS_MONTHS_NE[nsM]
    }
    val vaaraName = when (language) {
        AppLanguage.GERMAN -> LocalizationManager.VAARA_DE[vaaraIdx]
        AppLanguage.ENGLISH -> LocalizationManager.VAARA_EN[vaaraIdx]
        else -> LocalizationManager.VAARA_NE[vaaraIdx]
    }
    val tithiName = if (deva) LocalizationManager.TITHI_NAMES_NE[tithiIdx] else LocalizationManager.TITHI_NAMES_EN[tithiIdx]
    val nakName = if (deva) LocalizationManager.NAKSHATRA_NE[nakIdx] else LocalizationManager.NAKSHATRA_EN[nakIdx]

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Date Navigation & Solar/Lunar Summary Card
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
                    }) { Text(if (deva) "◀ अघिल्लो" else "◀ Prev") }

                    Text(
                        text = fmt("$gYear-${"%02d".format(gMonth)}-${"%02d".format(gDay)}"),
                        fontWeight = FontWeight.Bold,
                        fontSize = 15.sp,
                        color = HimalDhakaColors.SimrikCrimson
                    )

                    OutlinedButton(onClick = {
                        val c = Calendar.getInstance().apply { set(gYear, gMonth - 1, gDay); add(Calendar.DAY_OF_MONTH, 1) }
                        gYear = c.get(Calendar.YEAR); gMonth = c.get(Calendar.MONTH) + 1; gDay = c.get(Calendar.DAY_OF_MONTH)
                    }) { Text(if (deva) "अर्को ▶" else "Next ▶") }
                }

                Spacer(Modifier.height(10.dp))
                PalpaliDhakaDivider()
                Spacer(Modifier.height(10.dp))

                if (!isLunarPrimary) {
                    Text(
                        text = "☀️ ${if (deva) "वि.सं." else "BS"} ${fmt("$bsY")} $bsMonthName ${fmt("$bsD")} ($vaaraName)",
                        fontWeight = FontWeight.Bold,
                        fontSize = 19.sp,
                        color = MaterialTheme.colorScheme.primary
                    )
                    Text(
                        text = "🌙 ${if (deva) "ने.सं." else "NS"} ${fmt("$nsY")} $nsMonthName ${if (pak == 0) (if (deva) "थ्वः" else "Thwa") else (if (deva) "गाः" else "Ga")} ${fmt("$tithiNum")} | ${if (deva) "शक" else "Shaka"} ${fmt("${data.optInt("shakaY")}")} ${if (deva) LocalizationManager.SHAKA_MONTHS_NE[shakaM] else LocalizationManager.SHAKA_MONTHS_EN[shakaM]}",
                        fontSize = 13.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                } else {
                    Text(
                        text = "🌙 ${if (deva) "ने.सं." else "NS"} ${fmt("$nsY")} $nsMonthName ${if (pak == 0) (if (deva) "थ्वः" else "Thwa") else (if (deva) "गाः" else "Ga")} ${fmt("$tithiNum")}",
                        fontWeight = FontWeight.Bold,
                        fontSize = 19.sp,
                        color = MaterialTheme.colorScheme.primary
                    )
                    Text(
                        text = "☀️ ${if (deva) "वि.सं." else "BS"} ${fmt("$bsY")} $bsMonthName ${fmt("$bsD")} ($vaaraName) | Kali ${fmt("${data.optInt("kaliY")}")}",
                        fontSize = 13.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }

                val fests = data.optJSONArray("festivals")
                if (fests != null && fests.length() > 0) {
                    Spacer(Modifier.height(6.dp))
                    val fNames = (0 until fests.length()).mapNotNull { idx ->
                        val code = fests.optInt(idx, -1)
                        if (code in LocalizationManager.FESTIVALS_NE.indices) {
                            if (deva) LocalizationManager.FESTIVALS_NE[code] else LocalizationManager.FESTIVALS_EN[code]
                        } else null
                    }
                    if (fNames.isNotEmpty()) {
                        Surface(
                            shape = RoundedCornerShape(10.dp),
                            color = MaterialTheme.colorScheme.secondaryContainer
                        ) {
                            Text(
                                text = "🎉 ${fNames.joinToString(" • ")}",
                                fontSize = 12.sp,
                                fontWeight = FontWeight.SemiBold,
                                modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp)
                            )
                        }
                    }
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
                    Text(if (deva) "पञ्चाङ्ग (Swiss Eph)" else "Panchanga (Swiss Eph)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                    TextButton(onClick = { purnimantaMode = !purnimantaMode }) {
                        Text(if (purnimantaMode) "Purnimanta" else "Amanta", fontSize = 12.sp)
                    }
                }
                HorizontalDivider()
                InfoRow(if (deva) "तिथि (Tithi)" else "Tithi", "$tithiName (${jdToLocalTime(data.optDouble("tithiEnd"))})")
                InfoRow(if (deva) "नक्षत्र (Nakshatra)" else "Nakshatra", "$nakName (${jdToLocalTime(data.optDouble("nakEnd"))})")
                InfoRow(if (deva) "चन्द्र प्रकाश" else "Moon Illum.", "${fmt(String.format("%.1f%%", data.optDouble("moonIllum")))} | ${if (data.optBoolean("adhika")) "Adhika Masa" else "Shuddha"}")
                InfoRow(if (deva) "सूर्योदय / सूर्यास्त" else "Sunrise / Sunset", "${jdToLocalTime(data.optDouble("sunrise"))} / ${jdToLocalTime(data.optDouble("sunset"))}")
                InfoRow(if (deva) "चन्द्रोदय / चन्द्रास्त" else "Moonrise / Moonset", "${jdToLocalTime(data.optDouble("moonrise"))} / ${jdToLocalTime(data.optDouble("moonset"))}")
                InfoRow(if (deva) "सूर्य / चन्द्र राशि" else "Sun / Moon Rashi", "${LocalizationManager.RASHI_NE[data.optInt("sunRashi", 0).coerceIn(0,11)]} / ${LocalizationManager.RASHI_NE[data.optInt("moonRashi", 0).coerceIn(0,11)]}")
            }
        }

        // Dinamana Muhurtas
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(if (deva) "मुहूर्त तथा अशुभ काल" else "Muhurta & Inauspicious Times", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                HorizontalDivider()
                InfoRow("Brahma Muhurta", "${jdToLocalTime(data.optDouble("brahmaStart"))} – ${jdToLocalTime(data.optDouble("brahmaEnd"))}")
                InfoRow("Abhijit Muhurta", "${jdToLocalTime(data.optDouble("abhijitStart"))} – ${jdToLocalTime(data.optDouble("abhijitEnd"))}")
                InfoRow("Rahu Kalam", "${jdToLocalTime(data.optDouble("rahuStart"))} – ${jdToLocalTime(data.optDouble("rahuEnd"))}")
                InfoRow("Yamaganda", "${jdToLocalTime(data.optDouble("yamaStart"))} – ${jdToLocalTime(data.optDouble("yamaEnd"))}")
                InfoRow("Gulika Kalam", "${jdToLocalTime(data.optDouble("gulikaStart"))} – ${jdToLocalTime(data.optDouble("gulikaEnd"))}")
            }
        }

        // BS <-> AD Calendar Converter
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text(if (deva) "📅 वि.सं. ↔ ई.सं. मिति रूपान्तरक" else "📅 BS ↔ AD Date Converter", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedTextField(value = bsConvY, onValueChange = { bsConvY = it }, label = { Text("BS Yr") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = bsConvM, onValueChange = { bsConvM = it }, label = { Text("Mo") }, modifier = Modifier.weight(0.7f))
                    OutlinedTextField(value = bsConvD, onValueChange = { bsConvD = it }, label = { Text("Day") }, modifier = Modifier.weight(0.7f))
                }
                Button(
                    onClick = {
                        val y = bsConvY.toIntOrNull() ?: 2083
                        val m = bsConvM.toIntOrNull() ?: 1
                        val d = bsConvD.toIntOrNull() ?: 1
                        val r = NativeAstroCore.bsToGregorian(y, m, d, location.tzOffsetHours, ephemMode, 0)
                        if (r.optBoolean("valid")) {
                            gYear = r.getInt("gy"); gMonth = r.getInt("gm"); gDay = r.getInt("gd")
                            convStatus = "Converted to $gYear-${"%02d".format(gMonth)}-${"%02d".format(gDay)} AD (month length: ${r.getInt("monthLen")}d)"
                        } else {
                            convStatus = "Invalid BS date for this year/month."
                        }
                    },
                    modifier = Modifier.fillMaxWidth()
                ) { Text("Jump Patro to BS Date") }
                if (convStatus.isNotEmpty()) Text(convStatus, fontSize = 12.sp, color = MaterialTheme.colorScheme.primary)
            }
        }

        // Upcoming Local Solar & Lunar Eclipses (Swiss Ephemeris)
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text(if (deva) "🌑 आगामी ग्रहण (Local Eclipses)" else "🌑 Upcoming Local Eclipses", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                HorizontalDivider()
                for (i in 0 until eclipses.length()) {
                    val e = eclipses.getJSONObject(i)
                    val kind = when (e.optInt("kind")) {
                        2 -> "Total"; 1 -> "Annular"; 3 -> "Penumbral"; else -> "Partial"
                    }
                    val title = if (e.optBoolean("solar")) "☀️ Surya Grahan ($kind)" else "🌙 Chandra Grahan ($kind)"
                    InfoRow(title, "Mag ${String.format("%.2f", e.optDouble("magnitude"))} | Peak ${jdToLocalTime(e.optDouble("maxJd"))}")
                }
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
