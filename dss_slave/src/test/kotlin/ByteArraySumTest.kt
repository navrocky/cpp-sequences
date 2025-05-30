@file:OptIn(ExperimentalUnsignedTypes::class, ExperimentalStdlibApi::class, ExperimentalStdlibApi::class)

import pro.rnds.klyuchnik.applyMask
import pro.rnds.klyuchnik.fromBase64
import kotlin.test.Test
import kotlin.test.assertEquals

@OptIn(ExperimentalUnsignedTypes::class)
fun UByteArray.toS() = this.joinToString(",") { it.toString() }

fun getResourceAsText(path: String): String? =
    object {}.javaClass.getResource(path)?.readText()

class ByteArraySumTest {
    private val originalAgreeKey = "d84b4b5e38a0edd5caef4984f96490a1b55d020827335550a239fd10571523e3".hexToUByteArray()

    @Test
    fun processTestFile() {
        val pairs = (getResourceAsText("test_agree_keys.txt") ?: throw RuntimeException("<f6b50c81>")).split("\n")
            .mapNotNull { line ->
                line.split(":").let {
                    if (it.size == 2)
                        it[0].trim().fromBase64().toUByteArray() to it[1].trim().fromBase64().toUByteArray()
                    else null
                }
            }
        pairs.forEachIndexed { i, pair ->
            val mask = pair.first
            val expectedKey = pair.second.toS()
            val computedKey = applyMask(originalAgreeKey, mask).toS()
            assertEquals(expectedKey, computedKey)
        }
    }
}