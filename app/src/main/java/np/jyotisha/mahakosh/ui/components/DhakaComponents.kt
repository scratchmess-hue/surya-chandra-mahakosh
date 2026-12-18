package np.jyotisha.mahakosh.ui.components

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
            drawCircle(color = gold.copy(alpha = 0.7f), radius = 2.2f, center = Offset(x + step / 2f, size.height / 2f))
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
    onPickLocation: () -> Unit,
    onCycleLanguage: () -> Unit,
    onToggleCalendarMode: () -> Unit,
    onToggleEphemMode: () -> Unit,
    onToggleDigits: () -> Unit
) {
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .background(HimalDhakaColors.DeepVermilion)
            .padding(horizontal = 12.dp, vertical = 8.dp)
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
                    text = location.name,
                    color = Color.White.copy(alpha = 0.88f),
                    fontSize = 11.sp,
                    modifier = Modifier.clickable { onPickLocation() }
                )
            }
            Surface(
                shape = RoundedCornerShape(16.dp),
                color = HimalDhakaColors.TempleBrassGold.copy(alpha = 0.22f),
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

        Spacer(Modifier.height(6.dp))

        Row(
            modifier = Modifier
                .fillMaxWidth()
                .horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            QuickChip(label = "📍 ${location.name.substringBefore(" ")}", onClick = onPickLocation)
            QuickChip(label = "🌐 ${language.displayName.substringBefore(" ")}", onClick = onCycleLanguage)
            QuickChip(
                label = if (isLunarPrimary) "🌙 चन्द्र (Lunar)" else "☀️ सौर्य (Solar)",
                onClick = onToggleCalendarMode
            )
            QuickChip(
                label = if (ephemMode == 0) "🔭 Drik Ganita" else "📜 Surya Siddhanta",
                onClick = onToggleEphemMode
            )
        }
    }
}

@Composable
private fun QuickChip(label: String, onClick: () -> Unit) {
    Surface(
        shape = RoundedCornerShape(14.dp),
        color = Color.Black.copy(alpha = 0.26f),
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
