package np.jyotisha.mahakosh

import android.app.Application
import np.jyotisha.mahakosh.data.CheenaPdfExporter
import np.jyotisha.mahakosh.security.KeystoreCryptoManager

class MahakoshApp : Application() {
    override fun onCreate() {
        super.onCreate()
        // Initialize StrongBox/TEE master key & purge stale temporary PDF exports
        KeystoreCryptoManager.ensureMasterKey(this)
        CheenaPdfExporter.purgeExports(this)
    }
}
