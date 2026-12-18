package np.jyotisha.mahakosh.nativebridge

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

    external fun nativeComputeDailyPanchanga(
        year: Int, month: Int, day: Int,
        lat: Double, lon: Double, elev: Double, tzHours: Double,
        ephemMode: Int, ayanamsaType: Int
    ): String

    external fun nativeComputeKundali(
        year: Int, month: Int, day: Int, localHour: Double,
        lat: Double, lon: Double, elev: Double, tzHours: Double,
        ephemMode: Int, ayanamsaType: Int, houseSys: Int
    ): String

    external fun nativeComputeAshtakoota(
        boyJdUt: Double, girlJdUt: Double,
        lat: Double, lon: Double
    ): String

    external fun nativeComputeVastuMagnetic(
        lat: Double, lon: Double, elev: Double, decYear: Double, rawAzimuth: Double
    ): String

    external fun nativeScanCheenaGrayscale(
        grayBytes: ByteArray, width: Int, height: Int, ocrHint: String
    ): String

    external fun nativeEncryptSpvault(
        plaintext: ByteArray, passphrase: String, salt16: ByteArray, nonce12: ByteArray
    ): ByteArray?

    external fun nativeDecryptSpvault(
        blobBytes: ByteArray, passphrase: String
    ): ByteArray?

    fun getDailyPanchanga(
        year: Int, month: Int, day: Int,
        loc: ObserverLocation,
        ephemMode: Int = 0,
        ayanamsaType: Int = 0
    ): JSONObject {
        val raw = nativeComputeDailyPanchanga(
            year, month, day,
            loc.latitude, loc.longitude, loc.elevationM, loc.tzOffsetHours,
            ephemMode, ayanamsaType
        )
        return JSONObject(raw)
    }

    fun getKundali(
        year: Int, month: Int, day: Int, localHour: Double,
        loc: ObserverLocation,
        ephemMode: Int = 0,
        ayanamsaType: Int = 0,
        houseSys: Int = 0
    ): JSONObject {
        val raw = nativeComputeKundali(
            year, month, day, localHour,
            loc.latitude, loc.longitude, loc.elevationM, loc.tzOffsetHours,
            ephemMode, ayanamsaType, houseSys
        )
        return JSONObject(raw)
    }
}
