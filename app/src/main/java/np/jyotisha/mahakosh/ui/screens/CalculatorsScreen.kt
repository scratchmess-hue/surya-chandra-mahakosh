package np.jyotisha.mahakosh.ui.screens

import android.content.Context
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
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import org.json.JSONObject

@Composable
fun CalculatorsScreen(location: ObserverLocation) {
    val context = LocalContext.current
    var rawAzimuth by remember { mutableFloatStateOf(45f) }

    DisposableEffect(Unit) {
        val sm = context.getSystemService(Context.SENSOR_SERVICE) as SensorManager
        val rot = sm.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR)
        val listener = object : SensorEventListener {
            override fun onSensorChanged(event: SensorEvent) {
                val rMat = FloatArray(9)
                val orient = FloatArray(3)
                SensorManager.getRotationMatrixFromVector(rMat, event.values)
                SensorManager.getOrientation(rMat, orient)
                val deg = ((Math.toDegrees(orient[0].toDouble()) + 360.0) % 360.0).toFloat()
                rawAzimuth = deg
            }
            override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) {}
        }
        if (rot != null) sm.registerListener(listener, rot, SensorManager.SENSOR_DELAY_UI)
        onDispose { sm.unregisterListener(listener) }
    }

    val vastuJson = remember(location, rawAzimuth) {
        JSONObject(
            NativeAstroCore.nativeComputeVastuMagnetic(
                location.latitude, location.longitude, location.elevationM, 2026.96, rawAzimuth.toDouble()
            )
        )
    }

    val milanJson = remember(location) {
        // Sample Ashtakoota comparison
        JSONObject(
            NativeAstroCore.nativeComputeAshtakoota(
                2449852.5, 2450583.5, location.latitude, location.longitude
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
        // Offline WMM2025 Vastu Compass
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("🧭 Offline WMM2025 वास्तु कम्पास (Vastu Compass)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                HorizontalDivider()
                InfoRow("True Bearing (WMM Corrected)", String.format("%.1f°", vastuJson.optDouble("trueBearing")))
                InfoRow("Geomagnetic Declination", String.format("%+.2f°", vastuJson.optDouble("declination")))
                InfoRow("Total Field Intensity", String.format("%.0f nT", vastuJson.optDouble("totalNt")))
                InfoRow("Vastu Zone", vastuJson.optString("zone"))
            }
        }

        // Ashtakoota (36-point) Guna Milan
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("💞 अष्टकूट गुण मिलान (Ashtakoota 36-Point Milan)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                HorizontalDivider()
                InfoRow("Total Guna Score", "${milanJson.optDouble("total")} / 36.0")
                InfoRow("Varna / Vashya / Tara", "${milanJson.optDouble("varna")} / ${milanJson.optDouble("vashya")} / ${milanJson.optDouble("tara")}")
                InfoRow("Yoni / Maitri / Gana", "${milanJson.optDouble("yoni")} / ${milanJson.optDouble("maitri")} / ${milanJson.optDouble("gana")}")
                InfoRow("Bhakoot / Nadi", "${milanJson.optDouble("bhakoot")} / ${milanJson.optDouble("nadi")}")
                InfoRow("Manglik Status", "Boy=${milanJson.optBoolean("manglikBoy")} | Girl=${milanJson.optBoolean("manglikGirl")} | Cancelled=${milanJson.optBoolean("manglikCancelled")}")
            }
        }
    }
}
