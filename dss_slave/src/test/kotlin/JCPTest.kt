import pro.rnds.klyuchnik.KeyStoreProvider
import ru.CryptoPro.JCP.Util.JCPInit
import kotlin.test.Test

class JCPTest {
    @Test
    fun getKey() {
        JCPInit.initProviders(false)
        val keyStoreProvider = KeyStoreProvider()
        val store = keyStoreProvider.get("RutokenStore")
        val key = store.getKey("oleg-ru_light_3blue", "12345678".toCharArray())
    }
}