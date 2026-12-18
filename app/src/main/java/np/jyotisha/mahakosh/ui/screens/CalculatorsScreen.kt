package np.jyotisha.mahakosh.ui.screens

import android.content.Context
import android.hardware.GeomagneticField
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import np.jyotisha.mahakosh.ui.components.GlassCard
import org.json.JSONObject
import java.util.Calendar

@Composable
fun CalculatorsScreen(location: ObserverLocation) {
    val context = LocalContext.current
    var rawAzimuth by remember { mutableFloatStateOf(0f) }

    // Boy & Girl Birth Inputs for Ashtakoota Milan
    var boyY by remember { mutableStateOf("1995") }
    var boyM by remember { mutableStateOf("5") }
    var boyD by remember { mutableStateOf("15") }
    var boyH by remember { mutableStateOf("6.25") }

    var girlY by remember { mutableStateOf("1997") }
    var girlM by remember { mutableStateOf("8") }
    var girlD by remember { mutableStateOf("22") }
    var girlH by remember { mutableStateOf("14.5") }

    var targetAge by remember { mutableStateOf("31") }

    // Tarabala & Chandrabala (Janma Nakshatra 1..27, Janma Rashi 1..12)
    var janmaNak by remember { mutableStateOf("1") }
    var janmaRashi by remember { mutableStateOf("1") }

    // Shraddha Tithi Finder
    var shYear by remember { mutableStateOf("2026") }
    var shMonth by remember { mutableStateOf("7") } // 1=Chaitra..7=Ashwin
    var shPaksha by remember { mutableIntStateOf(1) } // 1=Krishna (Pitru Paksha)
    var shTithi by remember { mutableStateOf("15") }
    var shResult by remember { mutableStateOf<JSONObject?>(null) }

    DisposableEffect(Unit) {
        val sm = context.getSystemService(Context.SENSOR_SERVICE) as SensorManager
        val rot = sm.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR)
        val listener = object : SensorEventListener {
            override fun onSensorChanged(event: SensorEvent) {
                val rMat = FloatArray(9)
                val orient = FloatArray(3)
                SensorManager.getRotationMatrixFromVector(rMat, event.values)
                SensorManager.getOrientation(rMat, orient)
                rawAzimuth = ((Math.toDegrees(orient[0].toDouble()) + 360.0) % 360.0).toFloat()
            }
            override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) {}
        }
        if (rot != null) sm.registerListener(listener, rot, SensorManager.SENSOR_DELAY_UI)
        onDispose { sm.unregisterListener(listener) }
    }

    val geoField = remember(location) {
        GeomagneticField(
            location.latitude.toFloat(),
            location.longitude.toFloat(),
            location.elevationM.toFloat(),
            System.currentTimeMillis()
        )
    }
    val trueBearing = ((rawAzimuth + geoField.declination + 360f) % 360f)
    val vastuZones = listOf(
        "North (Kuber - Wealth)", "North-East (Ishan - Puja)", "East (Indra - Sunrise)",
        "South-East (Agni - Kitchen)", "South (Yama - Rest)", "South-West (Nairutya - Master)",
        "West (Varuna - Dining)", "North-West (Vayu - Guest)"
    )
    val vastuZone = vastuZones[((trueBearing + 22.5f) / 45f).toInt() % 8]

    val cal = remember { Calendar.getInstance() }
    val todayPan = remember(location) {
        NativeAstroCore.getDailyPanchanga(
            cal.get(Calendar.YEAR), cal.get(Calendar.MONTH) + 1, cal.get(Calendar.DAY_OF_MONTH),
            location, 0, 0
        )
    }

    val by = boyY.toIntOrNull()?.coerceIn(1800, 2200) ?: 1995
    val bm = boyM.toIntOrNull()?.coerceIn(1, 12) ?: 5
    val bd = boyD.toIntOrNull()?.coerceIn(1, 31) ?: 15
    val bh = boyH.toDoubleOrNull()?.coerceIn(0.0, 23.99) ?: 6.25

    val gy = girlY.toIntOrNull()?.coerceIn(1800, 2200) ?: 1997
    val gm = girlM.toIntOrNull()?.coerceIn(1, 12) ?: 8
    val gd = girlD.toIntOrNull()?.coerceIn(1, 31) ?: 22
    val gh = girlH.toDoubleOrNull()?.coerceIn(0.0, 23.99) ?: 14.5

    val milan = remember(by, bm, bd, bh, gy, gm, gd, gh, location) {
        JSONObject(
            NativeAstroCore.nativeAshtakoota(
                by, bm, bd, bh, location.latitude, location.longitude, location.tzOffsetHours,
                gy, gm, gd, gh, location.latitude, location.longitude, location.tzOffsetHours,
                0, 0
            )
        )
    }

    val age = targetAge.toIntOrNull()?.coerceIn(0, 120) ?: 31
    val transitJson = remember(by, bm, bd, bh, age, location) {
        JSONObject(
            NativeAstroCore.nativeTransitsAndReturns(
                by, bm, bd, bh,
                location.latitude, location.longitude, location.elevationM, location.tzOffsetHours,
                age, 0, 0
            )
        )
    }

    // Tarabala & Chandrabala computation
    val jNak0 = ((janmaNak.toIntOrNull() ?: 1) - 1).coerceIn(0, 26)
    val tNak0 = todayPan.optInt("nakIdx", 0).coerceIn(0, 26)
    val taraNum = ((tNak0 - jNak0 + 27) % 27) % 9 + 1
    val taraNames = listOf("Janma (Neutral)", "Sampat (Good)", "Vipat (Caution)", "Kshema (Good)", "Pratyari (Caution)", "Sadhaka (Very Good)", "Vadha (Avoid)", "Mitra (Good)", "Ati-Mitra (Best)")
    val jRashi0 = ((janmaRashi.toIntOrNull() ?: 1) - 1).coerceIn(0, 11)
    val tRashi0 = todayPan.optInt("moonRashi", 0).coerceIn(0, 11)
    val chandraHouse = ((tRashi0 - jRashi0 + 12) % 12) + 1
    val chandraOk = chandraHouse in listOf(1, 3, 6, 7, 10, 11)

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Daily Tarabala & Chandrabala
        GlassCard {
            Text("✨ Daily Tarabala & Chandrabala", fontWeight = FontWeight.Bold, fontSize = 16.sp)
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                OutlinedTextField(value = janmaNak, onValueChange = { janmaNak = it }, label = { Text("Janma Nak (1-27)") }, modifier = Modifier.weight(1f))
                OutlinedTextField(value = janmaRashi, onValueChange = { janmaRashi = it }, label = { Text("Janma Rashi (1-12)") }, modifier = Modifier.weight(1f))
            }
            HorizontalDivider()
            InfoRow("Today Moon Nak / Rashi", "${LocalizationManager.NAKSHATRA_EN[tNak0]} / ${LocalizationManager.RASHI_EN[tRashi0].substringBefore(" ")}")
            InfoRow("Tarabala (#$taraNum)", taraNames[taraNum - 1])
            InfoRow("Chandrabala (House $chandraHouse)", if (chandraOk) "Shubha (Auspicious)" else "Ghataka / Caution")
        }

        // Shraddha Tithi Finder
        GlassCard {
            Text("🪔 Shraddha Tithi Finder (Swiss Ephemeris)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                OutlinedTextField(value = shYear, onValueChange = { shYear = it }, label = { Text("AD Yr") }, modifier = Modifier.weight(1f))
                OutlinedTextField(value = shMonth, onValueChange = { shMonth = it }, label = { Text("Amanta 1-12") }, modifier = Modifier.weight(1f))
                OutlinedTextField(value = shTithi, onValueChange = { shTithi = it }, label = { Text("Tithi 1-15") }, modifier = Modifier.weight(1f))
            }
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                FilterChip(selected = shPaksha == 0, onClick = { shPaksha = 0 }, label = { Text("Shukla") })
                FilterChip(selected = shPaksha == 1, onClick = { shPaksha = 1 }, label = { Text("Krishna") })
            }
            Button(
                onClick = {
                    val yr = shYear.toIntOrNull() ?: 2026
                    val mo = (shMonth.toIntOrNull() ?: 7).coerceIn(1, 12)
                    val ti = (shTithi.toIntOrNull() ?: 15).coerceIn(1, 15)
                    shResult = JSONObject(
                        NativeAstroCore.nativeFindShraddhaDate(
                            yr, mo, shPaksha, ti,
                            location.latitude, location.longitude, location.elevationM, location.tzOffsetHours
                        )
                    )
                },
                modifier = Modifier.fillMaxWidth()
            ) { Text("Find Shraddha Date") }
            shResult?.let { r ->
                if (r.optBoolean("found")) {
                    InfoRow("Gregorian AD", "${r.getInt("gy")}-${"%02d".format(r.getInt("gm"))}-${"%02d".format(r.getInt("gd"))}")
                    InfoRow("Bikram Sambat BS", "${r.getInt("bsY")}-${r.getInt("bsM")}-${r.getInt("bsD")}")
                } else {
                    Text("Not found in this year.", fontSize = 12.sp)
                }
            }
        }

        // Ashtakoota 36-point Milan
        GlassCard {
            Text("💞 अष्टकूट गुण मिलान (Ashtakoota 36-Pt Milan)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
            Text("Boy Birth (AD):", fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                OutlinedTextField(value = boyY, onValueChange = { boyY = it }, label = { Text("Yr") }, modifier = Modifier.weight(1f))
                OutlinedTextField(value = boyM, onValueChange = { boyM = it }, label = { Text("Mo") }, modifier = Modifier.weight(0.7f))
                OutlinedTextField(value = boyD, onValueChange = { boyD = it }, label = { Text("Day") }, modifier = Modifier.weight(0.7f))
                OutlinedTextField(value = boyH, onValueChange = { boyH = it }, label = { Text("Hr") }, modifier = Modifier.weight(0.8f))
            }
            Text("Girl Birth (AD):", fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                OutlinedTextField(value = girlY, onValueChange = { girlY = it }, label = { Text("Yr") }, modifier = Modifier.weight(1f))
                OutlinedTextField(value = girlM, onValueChange = { girlM = it }, label = { Text("Mo") }, modifier = Modifier.weight(0.7f))
                OutlinedTextField(value = girlD, onValueChange = { girlD = it }, label = { Text("Day") }, modifier = Modifier.weight(0.7f))
                OutlinedTextField(value = girlH, onValueChange = { girlH = it }, label = { Text("Hr") }, modifier = Modifier.weight(0.8f))
            }
            HorizontalDivider()
            InfoRow("Total Guna Score", "${milan.optDouble("total")} / 36.0")
            InfoRow("Varna / Vashya / Tara", "${milan.optDouble("varna")} / ${milan.optDouble("vashya")} / ${milan.optDouble("tara")}")
            InfoRow("Yoni / Maitri / Gana", "${milan.optDouble("yoni")} / ${milan.optDouble("maitri")} / ${milan.optDouble("gana")}")
            InfoRow("Bhakoot / Nadi", "${milan.optDouble("bhakoot")} (Parihara=${milan.optBoolean("bhakootParihara")}) / ${milan.optDouble("nadi")} (Parihara=${milan.optBoolean("nadiParihara")})")
            InfoRow("Manglik Balance", "Boy=${milan.optBoolean("boyManglik")} | Girl=${milan.optBoolean("girlManglik")} | Balanced=${milan.optBoolean("manglikBalanced")}")
        }

        // Gochar, Sade Sati, Varshaphal & Tithi Pravesha
        GlassCard {
            Text("🪐 Gochar, Sade Sati, Varshaphal & Tithi Pravesha", fontWeight = FontWeight.Bold, fontSize = 16.sp)
            OutlinedTextField(value = targetAge, onValueChange = { targetAge = it }, label = { Text("Target Age (Years)") }, modifier = Modifier.fillMaxWidth())
            HorizontalDivider()
            val ss = transitJson.optInt("sadeSati", 0)
            val ssText = when (ss) { 1 -> "Rising (12th)"; 2 -> "Peak (1st)"; 3 -> "Setting (2nd)"; else -> "None" }
            InfoRow("Saturn Sade Sati / Dhaiya", "$ssText / ${if (transitJson.optInt("dhaiya") > 0) "House ${transitJson.optInt("dhaiya")}" else "None"}")
            InfoRow("Varshaphal (Solar Return JD)", String.format("%.4f", transitJson.optDouble("varshaphalJd")))
            InfoRow("Tithi Pravesha (Lunar Return JD)", String.format("%.4f", transitJson.optDouble("tithiPraveshaJd")))
            val hl = transitJson.optInt("tpHoraLord", 0).coerceIn(0, 6)
            InfoRow("Tithi Pravesha Hora Lord", LocalizationManager.PLANET_NAMES_EN[hl])
        }

        // Real Hardware Sensor + Android GeomagneticField WMM Vastu Compass
        GlassCard {
            Text("🧭 True-North WMM वास्तु कम्पास (Vastu Compass)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
            HorizontalDivider()
            InfoRow("True Bearing (WMM Corrected)", String.format("%.1f°", trueBearing))
            InfoRow("WMM Declination", String.format("%+.2f°", geoField.declination))
            InfoRow("Total Intensity", String.format("%.0f nT", geoField.fieldStrength))
            InfoRow("Vastu Zone", vastuZone)
        }
    }
}
