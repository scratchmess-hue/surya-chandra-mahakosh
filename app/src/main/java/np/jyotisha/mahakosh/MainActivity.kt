package np.jyotisha.mahakosh

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.clickable
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.fragment.app.FragmentActivity
import np.jyotisha.mahakosh.data.AppLanguage
import np.jyotisha.mahakosh.data.CheenaPdfExporter
import np.jyotisha.mahakosh.data.GeoLocationRepository
import np.jyotisha.mahakosh.data.LocalizationManager
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import np.jyotisha.mahakosh.security.BiometricGate
import np.jyotisha.mahakosh.ui.components.MahakoshTopQuickBar
import np.jyotisha.mahakosh.ui.screens.*
import np.jyotisha.mahakosh.ui.theme.GlassBackdrop
import np.jyotisha.mahakosh.ui.theme.HimalDhakaTheme

class MainActivity : FragmentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        BiometricGate.setScreenSecure(this, true)

        setContent {
            val sysDark = isSystemInDarkTheme()
            var darkTheme by remember { mutableStateOf(sysDark) }
            HimalDhakaTheme(darkTheme = darkTheme) {
                GlassBackdrop(darkTheme = darkTheme) {
                    MahakoshRootScreen(
                        darkTheme = darkTheme,
                        onToggleTheme = { darkTheme = !darkTheme }
                    )
                }
            }
        }
    }

    override fun onDestroy() {
        CheenaPdfExporter.purgeExports(this)
        super.onDestroy()
    }
}

@Composable
fun MahakoshRootScreen(
    darkTheme: Boolean,
    onToggleTheme: () -> Unit
) {
    val context = LocalContext.current
    var selectedTab by remember { mutableIntStateOf(0) }
    var location by remember { mutableStateOf(ObserverLocation()) }
    var language by remember { mutableStateOf(AppLanguage.NEPALI) }
    var isLunarPrimary by remember { mutableStateOf(false) }
    var ephemMode by remember { mutableIntStateOf(0) } // 0=Drik, 1=Surya Siddhanta
    var useNativeDigits by remember { mutableStateOf(true) }
    var showLocationDialog by remember { mutableStateOf(false) }

    val navLabels = LocalizationManager.navLabels(language)
    val navIcons = listOf("☀️", "🔯", "🧭", "📷", "🧮")

    Scaffold(
        containerColor = androidx.compose.ui.graphics.Color.Transparent,
        topBar = {
            MahakoshTopQuickBar(
                location = location,
                language = language,
                isLunarPrimary = isLunarPrimary,
                ephemMode = ephemMode,
                useNativeDigits = useNativeDigits,
                darkTheme = darkTheme,
                onPickLocation = { showLocationDialog = true },
                onCycleLanguage = {
                    val vals = AppLanguage.entries
                    language = vals[(language.ordinal + 1) % vals.size]
                },
                onToggleCalendarMode = { isLunarPrimary = !isLunarPrimary },
                onToggleEphemMode = { ephemMode = if (ephemMode == 0) 1 else 0 },
                onToggleDigits = { useNativeDigits = !useNativeDigits },
                onToggleTheme = onToggleTheme
            )
        },
        bottomBar = {
            NavigationBar {
                navLabels.forEachIndexed { idx, label ->
                    NavigationBarItem(
                        selected = selectedTab == idx,
                        onClick = { selectedTab = idx },
                        icon = { Text(navIcons[idx], fontSize = 18.sp) },
                        label = { Text(label, fontSize = 10.sp, maxLines = 1) }
                    )
                }
            }
        }
    ) { padding ->
        Box(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
        ) {
            when (selectedTab) {
                0 -> PatroScreen(location, language, isLunarPrimary, ephemMode, useNativeDigits)
                1 -> KundaliScreen(location, language, ephemMode, useNativeDigits)
                2 -> CalculatorsScreen(location)
                3 -> ScannerScreen(location)
                4 -> VedicMathScreen()
            }
        }
    }

    if (showLocationDialog) {
        var query by remember { mutableStateOf("") }
        val cities = remember(query) { GeoLocationRepository.getAllLocations(context, query) }
        AlertDialog(
            onDismissRequest = { showLocationDialog = false },
            title = { Text("स्थान छान्नुहोस् (Select Location)") },
            text = {
                Column(modifier = Modifier.height(340.dp)) {
                    OutlinedTextField(
                        value = query,
                        onValueChange = { query = it },
                        label = { Text("Search Nepal Palika / City") },
                        modifier = Modifier.fillMaxWidth()
                    )
                    Spacer(Modifier.height(8.dp))
                    LazyColumn {
                        items(cities) { city ->
                            Text(
                                text = "${city.name} (UTC${if (city.tzOffsetHours >= 0) "+" else ""}${city.tzOffsetHours})",
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable {
                                        location = city
                                        showLocationDialog = false
                                    }
                                    .padding(vertical = 8.dp),
                                fontSize = 13.sp
                            )
                            HorizontalDivider()
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = { showLocationDialog = false }) { Text("Close") }
            }
        )
    }
}
