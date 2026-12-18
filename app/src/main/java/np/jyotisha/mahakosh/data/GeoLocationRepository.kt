package np.jyotisha.mahakosh.data

import android.content.Context
import android.database.sqlite.SQLiteDatabase
import np.jyotisha.mahakosh.nativebridge.ObserverLocation
import java.io.File

object GeoLocationRepository {
    private const val DB_NAME = "nepal_world_cities.db"

    private fun ensureDb(context: Context): File {
        val out = File(context.filesDir, DB_NAME)
        if (!out.exists()) {
            context.assets.open("geo/$DB_NAME").use { input ->
                out.outputStream().use { output -> input.copyTo(output) }
            }
        }
        return out
    }

    fun getAllLocations(context: Context, query: String = ""): List<ObserverLocation> {
        val dbFile = ensureDb(context)
        val list = mutableListOf<ObserverLocation>()
        val db = SQLiteDatabase.openDatabase(dbFile.absolutePath, null, SQLiteDatabase.OPEN_READONLY)
        db.use {
            val sql = if (query.isBlank()) {
                "SELECT name, country, lat, lon, elev, tz_offset FROM cities ORDER BY id ASC LIMIT 100"
            } else {
                "SELECT name, country, lat, lon, elev, tz_offset FROM cities WHERE name LIKE ? OR country LIKE ? ORDER BY id ASC LIMIT 50"
            }
            val args = if (query.isBlank()) null else arrayOf("%$query%", "%$query%")
            it.rawQuery(sql, args).use { cur ->
                while (cur.moveToNext()) {
                    val label = "${cur.getString(0)} (${cur.getString(1)})"
                    list.add(
                        ObserverLocation(
                            name = label,
                            latitude = cur.getDouble(2),
                            longitude = cur.getDouble(3),
                            elevationM = cur.getDouble(4),
                            tzOffsetHours = cur.getDouble(5)
                        )
                    )
                }
            }
        }
        return list
    }
}
