package np.jyotisha.mahakosh.ui.screens

import android.graphics.Bitmap
import android.graphics.BitmapFactory
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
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
import np.jyotisha.mahakosh.security.EncryptedVaultRepository
import np.jyotisha.mahakosh.security.KeystoreCryptoManager
import org.json.JSONArray
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.util.UUID

@Composable
fun ScannerScreen(location: ObserverLocation) {
    val context = LocalContext.current
    var scanResult by remember { mutableStateOf<JSONObject?>(null) }
    var passphrase by remember { mutableStateOf("") }
    var vaultStatus by remember { mutableStateOf("") }
    var profiles by remember { mutableStateOf(EncryptedVaultRepository.loadAll(context)) }

    // Inverse Ephemeris Search inputs (Rashi 1..12 or 0 if unknown)
    var invStartYr by remember { mutableStateOf("1994") }
    var invEndYr by remember { mutableStateOf("1996") }
    var invSunR by remember { mutableStateOf("2") } // 1..12 (e.g. 2=Vrishabha)
    var invJupR by remember { mutableStateOf("8") }
    var invSatR by remember { mutableStateOf("11") }
    var invHits by remember { mutableStateOf<JSONArray?>(null) }

    fun processBitmap(bmp: Bitmap) {
        val scaled = Bitmap.createScaledBitmap(bmp, 320, 320, true)
        val pixels = IntArray(320 * 320)
        scaled.getPixels(pixels, 0, 320, 0, 0, 320, 320)
        val gray = ByteArray(320 * 320) { i ->
            val c = pixels[i]
            val r = (c shr 16) and 0xFF
            val g = (c shr 8) and 0xFF
            val b = c and 0xFF
            ((r * 77 + g * 150 + b * 29) shr 8).toByte()
        }
        val res = JSONObject(NativeAstroCore.nativeProcessCheenaImage(gray, 320, 320))
        gray.fill(0)
        pixels.fill(0)

        // Save encrypted private scan copy (never in Gallery/DCIM)
        val baos = ByteArrayOutputStream()
        scaled.compress(Bitmap.CompressFormat.JPEG, 85, baos)
        val jpgBytes = baos.toByteArray()
        KeystoreCryptoManager.savePrivateEncryptedScan(context, UUID.randomUUID().toString(), jpgBytes)
        jpgBytes.fill(0)
        scanResult = res
    }

    val cameraLauncher = rememberLauncherForActivityResult(ActivityResultContracts.TakePicturePreview()) { bmp ->
        if (bmp != null) processBitmap(bmp)
    }

    val galleryLauncher = rememberLauncherForActivityResult(ActivityResultContracts.GetContent()) { uri ->
        if (uri != null) {
            context.contentResolver.openInputStream(uri)?.use { stream ->
                BitmapFactory.decodeStream(stream)?.let { processBitmap(it) }
            }
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Real Camera / Gallery Cheena Image Processor
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("📷 Cheena Optical Scanner (Sauvola + Grid Detector)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                Text(
                    "Capture or pick a real Janmapatrika/Cheena photo. Runs C++20 integral-image Sauvola binarisation & Diamond/Square chart detection, storing scans strictly in StrongBox-encrypted private storage.",
                    fontSize = 12.sp,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(onClick = { cameraLauncher.launch(null) }, modifier = Modifier.weight(1f)) {
                        Text("📷 Camera")
                    }
                    OutlinedButton(onClick = { galleryLauncher.launch("image/*") }, modifier = Modifier.weight(1f)) {
                        Text("🖼️ Pick Image")
                    }
                }
                scanResult?.let { r ->
                    HorizontalDivider()
                    val tStr = when (r.optInt("type")) {
                        1 -> "North-Indian / Nepali Diamond"
                        2 -> "South-Indian Square"
                        else -> "None"
                    }
                    InfoRow("Chart Grid Detected", if (r.optBoolean("found")) "Yes ($tStr)" else "No")
                    InfoRow("Confidence", String.format("%.0f%%", r.optDouble("confidence") * 100.0))
                    InfoRow("Bounding Box", "(${r.optInt("x0")},${r.optInt("y0")})–(${r.optInt("x1")},${r.optInt("y1")})")
                }
            }
        }

        // Real Inverse Ephemeris Search
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("🔍 Inverse Ephemeris Search (Chart → Birth Date)", fontWeight = FontWeight.Bold, fontSize = 15.sp)
                Text("Enter 1–12 Rashi numbers from a paper Cheena (0 = unknown) to find matching dates in Swiss Ephemeris:", fontSize = 12.sp)
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedTextField(value = invStartYr, onValueChange = { invStartYr = it }, label = { Text("From Yr") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = invEndYr, onValueChange = { invEndYr = it }, label = { Text("To Yr") }, modifier = Modifier.weight(1f))
                }
                Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    OutlinedTextField(value = invSunR, onValueChange = { invSunR = it }, label = { Text("Sun R") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = invJupR, onValueChange = { invJupR = it }, label = { Text("Jup R") }, modifier = Modifier.weight(1f))
                    OutlinedTextField(value = invSatR, onValueChange = { invSatR = it }, label = { Text("Sat R") }, modifier = Modifier.weight(1f))
                }
                Button(
                    onClick = {
                        val arr = IntArray(10) { -1 }
                        (invSunR.toIntOrNull() ?: 0).let { if (it in 1..12) arr[0] = it - 1 }
                        (invJupR.toIntOrNull() ?: 0).let { if (it in 1..12) arr[4] = it - 1 }
                        (invSatR.toIntOrNull() ?: 0).let { if (it in 1..12) arr[6] = it - 1 }
                        val y0 = invStartYr.toIntOrNull() ?: 1994
                        val y1 = invEndYr.toIntOrNull() ?: 1996
                        invHits = JSONArray(NativeAstroCore.nativeInverseSearch(arr, y0, y1, location.latitude, location.longitude, location.tzOffsetHours))
                    },
                    modifier = Modifier.fillMaxWidth()
                ) { Text("Search Swiss Ephemeris") }

                invHits?.let { hits ->
                    if (hits.length() == 0) {
                        Text("No matching dates in range.", fontSize = 12.sp)
                    } else {
                        for (i in 0 until hits.length()) {
                            val h = hits.getJSONObject(i)
                            InfoRow("Match #${i + 1}", "${h.getInt("gy")}-${"%02d".format(h.getInt("gm"))}-${"%02d".format(h.getInt("gd"))} (${h.getInt("matched")} planets)")
                        }
                    }
                }
            }
        }

        // Encrypted Family Cheena Vault + RFC 9106 Argon2id .spvault Export
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
                    Text("🔐 Encrypted Family Vault (${profiles.size})", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                    TextButton(onClick = { profiles = EncryptedVaultRepository.loadAll(context) }) { Text("Refresh") }
                }
                if (profiles.isEmpty()) {
                    Text("No saved Cheenas yet. Save one from the कुण्डली tab.", fontSize = 12.sp)
                } else {
                    profiles.forEach { p ->
                        Surface(
                            shape = RoundedCornerShape(10.dp),
                            color = MaterialTheme.colorScheme.surfaceVariant,
                            modifier = Modifier.fillMaxWidth()
                        ) {
                            Column(modifier = Modifier.padding(10.dp)) {
                                Text(p.fullName, fontWeight = FontWeight.Bold, fontSize = 14.sp)
                                Text("${p.birthDateBs} | ${p.birthPlace} | Nwaran: ${p.nwaranSyllable}", fontSize = 12.sp)
                                Text("Lagna: ${LocalizationManager.RASHI_EN[p.lagnaRashi.coerceIn(0, 11)]}", fontSize = 11.sp)
                            }
                        }
                    }
                }
                HorizontalDivider()
                OutlinedTextField(
                    value = passphrase,
                    onValueChange = { passphrase = it },
                    label = { Text(".spvault Passphrase (RFC 9106 Argon2id + AES-256-GCM)") },
                    modifier = Modifier.fillMaxWidth()
                )
                Button(
                    onClick = {
                        if (passphrase.length < 8) {
                            vaultStatus = "Passphrase must be at least 8 characters."
                        } else {
                            val blob = EncryptedVaultRepository.exportSpvault(context, passphrase)
                            vaultStatus = if (blob != null) "Encrypted .spvault created (${blob.size} bytes, Argon2id+AES-256-GCM)." else "Export failed."
                        }
                    },
                    modifier = Modifier.fillMaxWidth()
                ) { Text("Export Offline .spvault Backup") }
                if (vaultStatus.isNotEmpty()) Text(vaultStatus, fontSize = 12.sp, color = MaterialTheme.colorScheme.primary)
            }
        }
    }
}
