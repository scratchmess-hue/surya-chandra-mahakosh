package np.jyotisha.mahakosh.ui.components

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import np.jyotisha.mahakosh.data.AppLanguage
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import np.jyotisha.mahakosh.ui.theme.HimalDhakaColors

@Composable
fun GlassCard(
    modifier: Modifier = Modifier,
    content: @Composable ColumnScope.() -> Unit
) {
    val isDark = MaterialTheme.colorScheme.background.red < 0.2f
    val bg = if (isDark) Color(0xCC141B29) else Color(0xD9FFFDF9)
    val borderBrush = Brush.linearGradient(
        listOf(
            HimalDhakaColors.TempleBrassGold.copy(alpha = if (isDark) 0.40f else 0.55f),
            HimalDhakaColors.SimrikCrimson.copy(alpha = if (isDark) 0.25f else 0.22f),
            HimalDhakaColors.TempleBrassGold.copy(alpha = 0.15f)
        )
    )
    Surface(
        modifier = modifier.fillMaxWidth(),
        shape = RoundedCornerShape(20.dp),
        color = bg,
        border = BorderStroke(1.dp, borderBrush),
        tonalElevation = 2.dp,
        shadowElevation = if (isDark) 4.dp else 2.dp
    ) {
        Column(
            modifier = Modifier.padding(15.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
            content = content
        )
    }
}

@Composable
fun MoonPhaseCanvas(
    illuminationPct: Double,
    isWaxing: Boolean,
    modifier: Modifier = Modifier
) {
    Canvas(modifier = modifier.size(38.dp)) {
        val r = size.minDimension / 2f - 2f
        val c = Offset(size.width / 2f, size.height / 2f)
        drawCircle(color = Color(0xFF1E293B), radius = r, center = c)
        val frac = (illuminationPct / 100.0).toFloat().coerceIn(0f, 1f)
        if (frac > 0.03f) {
            val litColor = Color(0xFFFDE68A)
            if (frac > 0.96f) {
                drawCircle(color = litColor, radius = r, center = c)
            } else {
                drawArc(
                    color = litColor,
                    startAngle = if (isWaxing) -90f else 90f,
                    sweepAngle = 180f,
                    useCenter = true
                )
            }
        }
        drawCircle(color = HimalDhakaColors.TempleBrassGold, radius = r, center = c, style = Stroke(1.5f))
    }
}

@Composable
fun PalpaliDhakaDivider(modifier: Modifier = Modifier) {
    val crimson = HimalDhakaColors.SimrikCrimson
    val gold = HimalDhakaColors.TempleBrassGold
    Canvas(
        modifier = modifier
            .fillMaxWidth()
            .height(10.dp)
    ) {
        val step = 20f
        var x = 0f
        while (x < size.width) {
            val path = Path().apply {
                moveTo(x + step / 2f, 1f)
                lineTo(x + step, size.height / 2f)
                lineTo(x + step / 2f, size.height - 1f)
                lineTo(x, size.height / 2f)
                close()
            }
            drawPath(path, color = crimson.copy(alpha = 0.28f), style = Stroke(width = 1.6f))
            drawCircle(color = gold.copy(alpha = 0.75f), radius = 2.2f, center = Offset(x + step / 2f, size.height / 2f))
            x += step
        }
    }
}

@Composable
fun MahakoshTopQuickBar(
    location: ObserverLocation,
    language: AppLanguage,
    isLunarPrimary: Boolean,
    ephemMode: Int,
    useNativeDigits: Boolean,
    darkTheme: Boolean,
    onPickLocation: () -> Unit,
    onCycleLanguage: () -> Unit,
    onToggleCalendarMode: () -> Unit,
    onToggleEphemMode: () -> Unit,
    onToggleDigits: () -> Unit,
    onToggleTheme: () -> Unit
) {
    val headerBrush = Brush.horizontalGradient(
        listOf(
            Color(0xFF6B0F0F),
            HimalDhakaColors.DeepVermilion,
            Color(0xFF9B1C1C)
        )
    )
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(headerBrush)
            .padding(horizontal = 14.dp, vertical = 10.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    text = "सूर्य-चन्द्र पञ्चाङ्ग महाकोश",
                    color = HimalDhakaColors.TempleBrassGold,
                    fontWeight = FontWeight.Bold,
                    fontSize = 16.sp
                )
                Text(
                    text = "📍 ${location.name}",
                    color = Color.White.copy(alpha = 0.88f),
                    fontSize = 11.sp,
                    modifier = Modifier.clickable { onPickLocation() }
                )
            }
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                Surface(
                    shape = RoundedCornerShape(16.dp),
                    color = Color.White.copy(alpha = 0.14f),
                    modifier = Modifier.clickable { onToggleTheme() }
                ) {
                    Text(
                        text = if (darkTheme) "☀️" else "🌙",
                        fontSize = 12.sp,
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 4.dp)
                    )
                }
                Surface(
                    shape = RoundedCornerShape(16.dp),
                    color = HimalDhakaColors.TempleBrassGold.copy(alpha = 0.24f),
                    modifier = Modifier.clickable { onToggleDigits() }
                ) {
                    Text(
                        text = if (useNativeDigits) "०-९" else "0-9",
                        color = HimalDhakaColors.TempleBrassGold,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.Bold,
                        modifier = Modifier.padding(horizontal = 8.dp, vertical = 4.dp)
                    )
                }
            }
        }

        Spacer(Modifier.height(8.dp))

        Row(
            modifier = Modifier
                .fillMaxWidth()
                .horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            QuickChip(label = "📍 ${location.name.substringBefore(" ")}", onClick = onPickLocation)
            QuickChip(label = "🌐 ${language.displayName}", onClick = onCycleLanguage)
            QuickChip(
                label = if (isLunarPrimary) "🌙 चन्द्र (Lunar)" else "☀️ सौर्य (Solar)",
                onClick = onToggleCalendarMode
            )
            QuickChip(
                label = if (ephemMode == 0) "🔭 Drik (SwissEph)" else "📜 Surya Siddhanta",
                onClick = onToggleEphemMode
            )
        }
    }
}

@Composable
private fun QuickChip(label: String, onClick: () -> Unit) {
    Surface(
        shape = RoundedCornerShape(14.dp),
        color = Color.Black.copy(alpha = 0.24f),
        border = BorderStroke(0.5.dp, Color.White.copy(alpha = 0.20f)),
        modifier = Modifier.clickable { onClick() }
    ) {
        Text(
            text = label,
            color = Color.White,
            fontSize = 11.sp,
            modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
        )
    }
}
