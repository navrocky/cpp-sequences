@file:OptIn(ExperimentalUnsignedTypes::class)

package pro.rnds.klyuchnik

import org.slf4j.LoggerFactory
import java.util.*

private val logger = LoggerFactory.getLogger("Tools")

fun String.fromBase64(): ByteArray = Base64.getDecoder().decode(this)
fun ByteArray.toBase64(): String = Base64.getEncoder().encodeToString(this)

fun applyMask(ba1: UByteArray, ba2: UByteArray): UByteArray {
    if (ba1.size != ba2.size || ba1.size % 4 != 0)
        throw RuntimeException("<5b5395e0>")
    val res = ba1.copyOf()
    for (i in res.indices step 4) {
        val a =
            res[i].toUInt() + (res[i + 1].toUInt() shl 8) + (res[i + 2].toUInt() shl 16) + (res[i + 3].toUInt() shl 24)
        val b =
            ba2[i].toUInt() + (ba2[i + 1].toUInt() shl 8) + (ba2[i + 2].toUInt() shl 16) + (ba2[i + 3].toUInt() shl 24)
        val sum = a + b
        res[i] = (sum and 255u).toUByte()
        res[i + 1] = ((sum shr 8) and 255u).toUByte()
        res[i + 2] = ((sum shr 16) and 255u).toUByte()
        res[i + 3] = ((sum shr 24) and 255u).toUByte()
    }
    return res
}

fun <T> execWithRetry(
    tag: String,
    retryCount: Int,
    delayMsec: Int,
    doContinue: (e: Exception) -> Boolean,
    block: () -> T
): T {
    var retryNumber = 0
    while (true) {
        try {
            return block()
        } catch (e: Exception) {
            if (!doContinue(e)) throw e
            if (retryNumber >= retryCount - 1) {
                logger.error("$tag Operation completely failed (delay=$delayMsec, retries=$retryNumber, error=\"${e.message}\")")
                throw e
            }
            logger.warn("$tag Retry failed operation (delay=$delayMsec, retry=$retryNumber, error=\"${e.message}\")")
            retryNumber++
            Thread.sleep(delayMsec.toLong())
        }
    }
}