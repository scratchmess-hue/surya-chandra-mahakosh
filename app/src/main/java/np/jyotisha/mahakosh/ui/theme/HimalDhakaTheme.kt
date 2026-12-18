package np.jyotisha.mahakosh.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

object HimalDhakaColors {
    val SimrikCrimson = Color(0xFF9B1C1C)
    val DeepVermilion = Color(0xFF7F1D1D)
    val TempleBrassGold = Color(0xFFD4AF37)
    val WarmMarigold = Color(0xFFE09F3E)
    val LoktaPaper = Color(0xFFFAF7F2)
    val CreamCard = Color(0xFFFFFDF9)
    val HimalayanNight = Color(0xFF0E121B)
    val SlateCard = Color(0xFF171D2B)
    val InkCharcoal = Color(0xFF1F1A17)
    val InkIvory = Color(0xFFF7F2E8)
    val ForestTeal = Color(0xFF0F766E)
}

private val LightColors = lightColorScheme(
    primary = HimalDhakaColors.SimrikCrimson,
    onPrimary = Color.White,
    primaryContainer = Color(0xFFFEE2E2),
    onPrimaryContainer = HimalDhakaColors.DeepVermilion,
    secondary = HimalDhakaColors.TempleBrassGold,
    onSecondary = Color(0xFF2B1D00),
    secondaryContainer = Color(0xFFFEF3C7),
    onSecondaryContainer = Color(0xFF451A03),
    background = HimalDhakaColors.LoktaPaper,
    onBackground = HimalDhakaColors.InkCharcoal,
    surface = HimalDhakaColors.CreamCard,
    onSurface = HimalDhakaColors.InkCharcoal,
    surfaceVariant = Color(0xFFF3ECE1),
    onSurfaceVariant = Color(0xFF574D45),
    outline = Color(0xFFD6C7B2)
)

private val DarkColors = darkColorScheme(
    primary = Color(0xFFEF4444),
    onPrimary = Color(0xFF450A0A),
    primaryContainer = HimalDhakaColors.DeepVermilion,
    onPrimaryContainer = Color(0xFFFEE2E2),
    secondary = HimalDhakaColors.TempleBrassGold,
    onSecondary = Color(0xFF2B1D00),
    secondaryContainer = Color(0xFF42320A),
    onSecondaryContainer = Color(0xFFFEF3C7),
    background = HimalDhakaColors.HimalayanNight,
    onBackground = HimalDhakaColors.InkIvory,
    surface = HimalDhakaColors.SlateCard,
    onSurface = HimalDhakaColors.InkIvory,
    surfaceVariant = Color(0xFF22293B),
    onSurfaceVariant = Color(0xFFC8BFB2),
    outline = Color(0xFF3E475E)
)

@Composable
fun HimalDhakaTheme(
    darkTheme: Boolean = isSystemInDarkTheme(),
    content: @Composable () -> Unit
) {
    MaterialTheme(
        colorScheme = if (darkTheme) DarkColors else LightColors,
        content = content
    )
}
