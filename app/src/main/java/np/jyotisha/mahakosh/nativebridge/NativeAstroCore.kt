package np.jyotisha.mahakosh.nativebridge

import org.json.JSONArray
import org.json.JSONObject

data class ObserverLocation(
    val name: String = "Kathmandu Metropolitan",
    val latitude: Double = 27.7172,
    val longitude: Double = 85.3240,
    val elevationM: Double = 1350.0,
    val tzOffsetHours: Double = 5.75
)

object NativeAstroCore {
    init {
        System.loadLibrary("suryachandra")
    }

    external fun nativePanchangaForDate(
        y: Int, m: Int, d: Int,
        lat: Double, lon: Double, elev: Double, tz: Double,
        engine: Int, ayanamsa: Int
    ): String

    external fun nativeBsToGregorian(
        bsY: Int, bsM: Int, bsD: Int, tz: Double, engine: Int, ayanamsa: Int
    ): String

    external fun nativeLocalEclipses(
        y: Int, m: Int, d: Int, lat: Double, lon: Double, elev: Double, count: Int
    ): String

    external fun nativeComputeKundali(
        y: Int, m: Int, d: Int, localHour: Double,
        lat: Double, lon: Double, elev: Double, tz: Double,
        engine: Int, ayanamsa: Int, houseSys: Int
    ): String

    external fun nativeAshtakoota(
        by: Int, bm: Int, bd: Int, bHr: Double, bLat: Double, bLon: Double, bTz: Double,
        gy: Int, gm: Int, gd: Int, gHr: Double, gLat: Double, gLon: Double, gTz: Double,
        engine: Int, ayanamsa: Int
    ): String

    external fun nativeTransitsAndReturns(
        by: Int, bm: Int, bd: Int, bHr: Double,
        lat: Double, lon: Double, elev: Double, tz: Double,
        age: Int, engine: Int, ayanamsa: Int
    ): String

    external fun nativeProcessCheenaImage(
        grayBytes: ByteArray, w: Int, h: Int
    ): String

    external fun nativeInverseSearch(
        rashis: IntArray, y0: Int, y1: Int, lat: Double, lon: Double, tz: Double
    ): String

    external fun nativeEncryptSpvault(
        plaintext: ByteArray, passphrase: String, salt16: ByteArray, nonce12: ByteArray
    ): ByteArray?

    external fun nativeDecryptSpvault(
        blobBytes: ByteArray, passphrase: String
    ): ByteArray?

    external fun nativeDashaSubPeriods(
        lord: Int, startJd: Double, endJd: Double, yogini: Boolean
    ): String

    external fun nativeFindShraddhaDate(
        gregYear: Int, amantaMonth: Int, paksha: Int, tithi15: Int,
        lat: Double, lon: Double, elev: Double, tz: Double
    ): String

    fun getDailyPanchanga(
        y: Int, m: Int, d: Int, loc: ObserverLocation, engine: Int = 0, ayanamsa: Int = 0
    ): JSONObject = JSONObject(
        nativePanchangaForDate(y, m, d, loc.latitude, loc.longitude, loc.elevationM, loc.tzOffsetHours, engine, ayanamsa)
    )

    fun bsToGregorian(
        bsY: Int, bsM: Int, bsD: Int, tz: Double = 5.75, engine: Int = 0, ayanamsa: Int = 0
    ): JSONObject = JSONObject(nativeBsToGregorian(bsY, bsM, bsD, tz, engine, ayanamsa))

    fun getLocalEclipses(
        y: Int, m: Int, d: Int, loc: ObserverLocation, count: Int = 4
    ): JSONArray = JSONArray(
        nativeLocalEclipses(y, m, d, loc.latitude, loc.longitude, loc.elevationM, count)
    )

    fun getKundali(
        y: Int, m: Int, d: Int, localHour: Double,
        loc: ObserverLocation, engine: Int = 0, ayanamsa: Int = 0, houseSys: Int = 0
    ): JSONObject = JSONObject(
        nativeComputeKundali(y, m, d, localHour, loc.latitude, loc.longitude, loc.elevationM, loc.tzOffsetHours, engine, ayanamsa, houseSys)
    )
}
