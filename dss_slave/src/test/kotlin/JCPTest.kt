import pro.rnds.klyuchnik.KeyStoreProvider
import pro.rnds.klyuchnik.fromBase64
import pro.rnds.klyuchnik.getAgreeKey
import pro.rnds.klyuchnik.toBase64
import ru.CryptoPro.JCP.Util.JCPInit
import kotlin.test.Test
import kotlin.test.assertEquals

class JCPTest {
    @Test
    fun getKey() {
        JCPInit.initProviders(false)
        val keyStoreProvider = KeyStoreProvider()
        val store = keyStoreProvider.get("RutokenStore")
        val key = store.getKey("oleg-ru_light_3blue", "12345678".toCharArray())
    }

    @Test
    fun agreeKeyTest() {
        JCPInit.initProviders(false)

        val keyStoreProvider = KeyStoreProvider()

        val agreeKey = getAgreeKey(
            storeName = "HDImageStore",
            keyName = "oshlyk2025",
            password = "",
            ukm = "tweHcNqe1aw=".fromBase64(),
            mask = "jRgJc59B+WHnrK6rlWQ+BiwrDUbuwHtjInDnIlBiud0=".fromBase64(),
            publicKey = "b3YGEbnexsCi1JjyuwYKMWj+OCti0b5t+8q+wooL0vFs0opzwyY02IjHkU8642Pshcr/vmONSod4FbSnxcyEjQ==".fromBase64(),
            keyStoreProvider = keyStoreProvider,
        ).toBase64()

        assertEquals("rrNRq/6hVByb/o107dvRr8uB/5Mxt5TtYMFVYdPY9JA=", agreeKey)
    }
}