package np.jyotisha.mahakosh.security

import android.content.Context
import np.jyotisha.mahakosh.nativebridge.NativeAstroCore
import org.json.JSONArray
import org.json.JSONObject
import java.io.File

data class SavedCheenaProfile(
    val id: String,
    val fullName: String,
    val birthDateBs: String,
    val birthTimeLocal: String,
    val birthPlace: String,
    val lagnaRashi: Int,
    val nwaranSyllable: String,
    val notes: String
)

/**
 * Encrypted at-rest vault for family Janmapatrikas and scanned Cheenas.
 * Uses Android Keystore StrongBox/TEE AES-256-GCM at rest, plus C++20 Argon2id + AES-256-GCM
 * for portable offline .spvault backup/restore.
 */
object EncryptedVaultRepository {
    private const val VAULT_FILENAME = "cheena_vault.enc"

    fun loadAll(context: Context): List<SavedCheenaProfile> {
        val f = File(context.filesDir, VAULT_FILENAME)
        if (!f.exists()) return emptyList()
        return try {
            val pt = KeystoreCryptoManager.decryptBytes(context, f.readBytes())
            val arr = JSONArray(String(pt, Charsets.UTF_8))
            pt.fill(0)
            List(arr.length()) { i ->
                val o = arr.getJSONObject(i)
                SavedCheenaProfile(
                    id = o.getString("id"),
                    fullName = o.getString("fullName"),
                    birthDateBs = o.getString("birthDateBs"),
                    birthTimeLocal = o.getString("birthTimeLocal"),
                    birthPlace = o.getString("birthPlace"),
                    lagnaRashi = o.optInt("lagnaRashi", 0),
                    nwaranSyllable = o.optString("nwaranSyllable", ""),
                    notes = o.optString("notes", "")
                )
            }
        } catch (_: Exception) {
            emptyList()
        }
    }

    fun saveProfile(context: Context, profile: SavedCheenaProfile) {
        val list = loadAll(context).filterNot { it.id == profile.id }.toMutableList()
        list.add(0, profile)
        persistList(context, list)
    }

    fun deleteProfile(context: Context, id: String) {
        val list = loadAll(context).filterNot { it.id == id }
        persistList(context, list)
    }

    private fun persistList(context: Context, list: List<SavedCheenaProfile>) {
        val arr = JSONArray()
        for (p in list) {
            arr.put(JSONObject().apply {
                put("id", p.id)
                put("fullName", p.fullName)
                put("birthDateBs", p.birthDateBs)
                put("birthTimeLocal", p.birthTimeLocal)
                put("birthPlace", p.birthPlace)
                put("lagnaRashi", p.lagnaRashi)
                put("nwaranSyllable", p.nwaranSyllable)
                put("notes", p.notes)
            })
        }
        val pt = arr.toString().toByteArray(Charsets.UTF_8)
        val enc = KeystoreCryptoManager.encryptBytes(context, pt)
        pt.fill(0)
        File(context.filesDir, VAULT_FILENAME).writeBytes(enc)
    }

    fun exportSpvault(context: Context, passphrase: String): ByteArray? {
        val f = File(context.filesDir, VAULT_FILENAME)
        val pt = if (f.exists()) KeystoreCryptoManager.decryptBytes(context, f.readBytes()) else "[]".toByteArray()
        val salt = KeystoreCryptoManager.randomBytes(16)
        val nonce = KeystoreCryptoManager.randomBytes(12)
        val out = NativeAstroCore.nativeEncryptSpvault(pt, passphrase, salt, nonce)
        pt.fill(0)
        return out
    }

    fun importSpvault(context: Context, blob: ByteArray, passphrase: String): Boolean {
        val pt = NativeAstroCore.nativeDecryptSpvault(blob, passphrase) ?: return false
        return try {
            val arr = JSONArray(String(pt, Charsets.UTF_8))
            val enc = KeystoreCryptoManager.encryptBytes(context, pt)
            pt.fill(0)
            File(context.filesDir, VAULT_FILENAME).writeBytes(enc)
            arr.length() >= 0
        } catch (_: Exception) {
            false
        }
    }
}
