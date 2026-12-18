package np.jyotisha.mahakosh.ui.screens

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
import np.jyotisha.mahakosh.security.EncryptedVaultRepository
import org.json.JSONObject

@Composable
fun ScannerScreen() {
    val context = LocalContext.current
    var ocrHint by remember { mutableStateOf("BS:2052-02-01 Lagna:Vrishabha") }
    var scanResult by remember { mutableStateOf<JSONObject?>(null) }
    var passphrase by remember { mutableStateOf("") }
    var vaultStatus by remember { mutableStateOf("") }
    var profiles by remember { mutableStateOf(EncryptedVaultRepository.loadAll(context)) }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Card(shape = RoundedCornerShape(16.dp)) {
            Column(modifier = Modifier.padding(14.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("📷 Offline चिना स्क्यानर तथा परीक्षक (Cheena OCR & Audit)", fontWeight = FontWeight.Bold, fontSize = 16.sp)
                Text(
                    "Runs C++20 Sauvola adaptive binarization & Diamond Kundali grid parser completely offline. Zero scan images leave private encrypted storage.",
                    fontSize = 12.sp,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
                OutlinedTextField(
                    value = ocrHint,
                    onValueChange = { ocrHint = it },
                    label = { Text("Extracted / Manual Cheena Text") },
                    modifier = Modifier.fillMaxWidth()
                )
                Button(
                    onClick = {
                        // Synthetic 64x64 diamond pattern buffer to exercise C++ Sauvola & diagonal detector
                        val w = 64
                        val h = 64
                        val buf = ByteArray(w * h) { idx ->
                            val x = idx % w
                            val y = idx / w
                            if (x == y || x + y == w - 1 || x == 0 || y == 0 || x == w - 1 || y == h - 1) 20 else 240.toByte()
                        }
                        val res = NativeAstroCore.nativeScanCheenaGrayscale(buf, w, h, ocrHint)
                        buf.fill(0) // Zeroize temporary capture buffer immediately
                        scanResult = JSONObject(res)
                    },
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Text("Run C++20 Cheena Grid Parser & Audit")
                }

                scanResult?.let { r ->
                    HorizontalDivider()
                    InfoRow("Diamond Grid Detected", if (r.optBoolean("gridDetected")) "Yes" else "No")
                    InfoRow("Confidence", String.format("%.0f%%", r.optDouble("confidence") * 100.0))
                    InfoRow("Parsed BS Date", "${r.optInt("bsYear")}-${r.optInt("bsMonth")}-${r.optInt("bsDay")}")
                    Text(r.optString("notes"), fontSize = 11.sp, color = MaterialTheme.colorScheme.onSurfaceVariant)
                }
            }
        }

        // Encrypted Family Cheena Vault + .spvault Argon2id Export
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
                            }
                        }
                    }
                }
                HorizontalDivider()
                OutlinedTextField(
                    value = passphrase,
                    onValueChange = { passphrase = it },
                    label = { Text(".spvault Backup Passphrase (Argon2id + AES-256-GCM)") },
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
                ) {
                    Text("Export Offline .spvault Backup")
                }
                if (vaultStatus.isNotEmpty()) {
                    Text(vaultStatus, fontSize = 12.sp, color = MaterialTheme.colorScheme.primary)
                }
            }
        }
    }
}
