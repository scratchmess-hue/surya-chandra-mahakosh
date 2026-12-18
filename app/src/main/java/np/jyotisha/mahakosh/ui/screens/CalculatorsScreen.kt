package np.jyotisha.mahakosh.ui.screens

import android.content.Context
import android.hardware.GeomagneticField
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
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
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import org.json.JSONObject

@Composable
fun CalculatorsScreen(location: ObserverLocation) {
    val context = LocalContext.current
    var rawAzimuth by remember { mutableFloatStateOf(0f) }

    // Boy & Girl Birth Inputs for real Ashtakoota Milan
    var boyY by remember { mutableStateOf("1995") }
    var boyM by remember { mutableStateOf("5") }
    var boyD by remember { mutableStateOf("15") }
    var boyH by remember { mutableStateOf("6.25") }

    var girlY by remember { mutableStateOf("1997") }
    var girlM by remember { mutableStateOf("8") }
    var girlD by remember { mutableStateOf("22") }
    var girlH by remember { mutableStateOf("14.5") }

    var targetAge by remember { mutableStateOf("31") }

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

    // Real Android GeomagneticField (WMM) declination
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

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Real Ashtakoota 36-point Milan
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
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
        }

        // Gochar, Sade Sati, Varshaphal & Tithi Pravesha
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("🪐 Gochar, Sade Sati, Varshaphal & Tithi Pravesha", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                OutlinedTextField(value = targetAge, onValueChange = { targetAge = it }, label = { Text("Target Age (Years) for Solar/Lunar Return") }, modifier = Modifier.fillMaxWidth())
                HorizontalDivider()
                val ss = transitJson.optInt("sadeSati", 0)
                val ssText = when (ss) { 1 -> "Rising (12th)"; 2 -> "Peak (1st)"; 3 -> "Setting (2nd)"; else -> "None" }
                InfoRow("Saturn Sade Sati / Dhaiya", "$ssText / ${if (transitJson.optInt("dhaiya") > 0) "House ${transitJson.optInt("dhaiya")}" else "None"}")
                InfoRow("Varshaphal (Solar Return JD)", String.format("%.4f", transitJson.optDouble("varshaphalJd")))
                InfoRow("Tithi Pravesha (Lunar Return JD)", String.format("%.4f", transitJson.optDouble("tithiPraveshaJd")))
                val hl = transitJson.optInt("tpHoraLord", 0).coerceIn(0, 6)
                InfoRow("Tithi Pravesha Hora Lord", LocalizationManager.PLANET_NAMES_EN[hl])
            }
        }

        // Real Hardware Sensor + Android GeomagneticField WMM Vastu Compass
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("🧭 True-North WMM वास्तु कम्पास (Vastu Compass)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                HorizontalDivider()
                InfoRow("True Bearing (WMM Corrected)", String.format("%.1f°", trueBearing))
                InfoRow("WMM Declination", String.format("%+.2f°", geoField.declination))
                InfoRow("Total Intensity", String.format("%.0f nT", geoField.fieldStrength))
                InfoRow("Vastu Zone", vastuZone)
            }
        }
    }
}
