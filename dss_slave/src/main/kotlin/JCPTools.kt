@file:OptIn(ExperimentalUnsignedTypes::class)

package pro.rnds.klyuchnik

import org.slf4j.LoggerFactory
import ru.CryptoPro.JCP.JCP
import ru.CryptoPro.JCP.Key.AgreeKeySpec
import java.io.IOException
import java.security.KeyFactory
import java.security.KeyStore
import java.security.MessageDigest
import java.security.PublicKey
import java.security.spec.X509EncodedKeySpec
import javax.crypto.KeyAgreement
import javax.crypto.spec.IvParameterSpec

private val logger = LoggerFactory.getLogger("JCPTools")

class KeyStoreProvider {
    fun get(storeName: String): KeyStore = synchronized(map) {
        map.computeIfAbsent(storeName) {
            val store = KeyStore.getInstance(storeName)
            store.load(null, null)
            store
        }
    }

    private val map = mutableMapOf<String, KeyStore>()
}

fun calcKeysHash(keys: List<String>): String {
    val sortedAndJoinedKeys = keys.sorted().joinToString(",")
    val bytes = sortedAndJoinedKeys.encodeToByteArray()
    val hash = MessageDigest.getInstance("MD5").digest(bytes).toBase64()
    logger.debug("<4bd66400> Keys=${keys.size} ($sortedAndJoinedKeys), hash=\"$hash\"")
    return hash
}

fun findKeyStoreByKeysHash(keysHash: String, keyStoreProvider: KeyStoreProvider): String? {
    val services = JCP().services
    val keyStores = services.filter { it.type == "KeyStore" }
    logger.debug("<8027d8ea> Available services: {}, stores: {}", services, keyStores)
    keyStores.forEach { keyStore ->
        val store = keyStoreProvider.get(keyStore.algorithm)
        val keys = try {
            store.aliases().toList()
        } catch (e: ArrayIndexOutOfBoundsException) {
            logger.warn("<b9e35419> Cannot get keys from store ${keyStore.algorithm}", e)
            emptyList()
        }
        logger.debug("<01d701ca> findKeyStoreByKeysHash: Store: {}, keys: {}", keyStore.algorithm, keys)
        val hash = calcKeysHash(keys)
        if (keysHash == hash) {
            return keyStore.algorithm
        }
    }
    return null
}

fun findKeyStoreByKey(key: String, keyStoreProvider: KeyStoreProvider): String? {
    val services = JCP().services
    val keyStores = services.filter { it.type == "KeyStore" }
    keyStores.forEach { keyStore ->
        val store = keyStoreProvider.get(keyStore.algorithm)
        val keys = store.aliases()
        logger.debug("<c4227553> findKeyStoreByKey: Store: {}, keys: {}", keyStore.algorithm, keys)
        if (keys.asSequence().any { it == key }) {
            return keyStore.algorithm
        }
    }
    return null
}

data class StoreAndKey(val store: String, val key: String)

val nameRx = "([^\\\\]+)$".toRegex()

// \\.\Aktiv Rutoken ECP 01 00\ivan_ivanov_copy
// \\.\HDIMAGE\petr_petrov
fun detectStoreAndKeyName(fqcnKey: String, storeKeysHash: String?, keyStoreProvider: KeyStoreProvider): StoreAndKey? {
    val keyName = nameRx.find(fqcnKey, 0)?.let { it.groupValues[1] }
        ?: throw IllegalArgumentException("<012069e3> Invalid format FQCN key: $fqcnKey")

    val keyStoreName = (
            if (storeKeysHash != null)
                findKeyStoreByKeysHash(storeKeysHash, keyStoreProvider)
            else
                findKeyStoreByKey(keyName, keyStoreProvider)
            ) ?: return null

    return StoreAndKey(store = keyStoreName, key = keyName)
}

fun rawPublicKeyToX509EncodedKey(donor: PublicKey, rawPublicKey: ByteArray): ByteArray {
    // TODO: Сделать более нормально с кодировщиком ASN1
    return donor.encoded.sliceArray(0..39) + rawPublicKey
}

fun getAgreeKey(
    storeName: String,
    keyName: String,
    password: String,
    ukm: ByteArray,
    mask: ByteArray? = null,
    publicKey: ByteArray? = null,
    keyStoreProvider: KeyStoreProvider
): ByteArray {
    val store = keyStoreProvider.get(storeName)

    val key = execWithRetry(
        tag = "<4f758544>",
        retryCount = 3,
        delayMsec = 100,
        doContinue = { it is IOException }
    ) {
        try {
            store.getKey(keyName, password.toCharArray())
        } catch (e: java.security.UnrecoverableKeyException) {
            // Бывают ключи, у которых задан пароль 12345678, но КриптоПро CSP почему-то не требует пароль, а JCP требует.
            // Поэтому пробуем этот вариант
            store.getKey(keyName, "12345678".toCharArray())
        }
    }

    val ivSpec = IvParameterSpec(ukm)

    // Выработка ключа согласования
    val keyAgree = KeyAgreement.getInstance(JCP.GOST_DH_2012_256_NAME)
    keyAgree.init(key, ivSpec, null)

    val pubKey = if (publicKey != null) {
        val cert = store.getCertificate(keyName)
        val containerPubKey = cert.publicKey
        val pubKeyData = rawPublicKeyToX509EncodedKey(cert.publicKey, publicKey)

        val keyFactory = KeyFactory.getInstance(
            containerPubKey.algorithm, JCP.PROVIDER_NAME
        )

        val pubKeySpec = X509EncodedKeySpec(pubKeyData)
        keyFactory.generatePublic(pubKeySpec)
    } else {
        val cert = store.getCertificate(keyName)
        cert.publicKey
    }

    keyAgree.doPhase(pubKey, true)

    // Получение бинарного представления ключа
    val agreeKeyBytes = AgreeKeySpec.lastData.get()
    val digest = MessageDigest.getInstance(JCP.GOST_DIGEST_2012_256_NAME)
    digest.update(agreeKeyBytes)
    val resultKey = digest.digest()
    return if (mask != null)
        applyMask(resultKey.toUByteArray(), mask.toUByteArray()).toByteArray()
    else
        resultKey
}
