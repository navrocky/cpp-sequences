package pro.rnds.klyuchnik

import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable
import org.slf4j.LoggerFactory


@Serializable
class AgreeKeyCommandResult(val agreeKey: String, override val id: String?) : CommandResult

@Serializable
@SerialName("agreeKey")
class AgreeKeyCommand(
    val ukm: String,
    val publicKey: String,
    val mask: String,
    val key: String,
    val password: String?,
    val storeKeysHash: String?,
    override val id: String
) : Command

class AgreeKeyCommandProcessor : CommandProcessor {
    val logger = LoggerFactory.getLogger(AgreeKeyCommandProcessor::class.java)!!
    override fun process(command: Command): CommandProcessResult {
        val cmd = command as? AgreeKeyCommand ?: return CommandProcessResult.CannotProcess

        val keyStoreProvider = KeyStoreProvider()

        val storeAndKey = detectStoreAndKeyName(
            fqcnKey = cmd.key,
            storeKeysHash = cmd.storeKeysHash,
            keyStoreProvider = keyStoreProvider
        ) ?: throw IllegalStateException("<7a9813db> Keystore not found for key=${cmd.key}")

        logger.debug("<7599acfa> Detected store and key: {}", storeAndKey)

        val pubKey = cmd.publicKey.fromBase64()

        val agreeKey = getAgreeKey(
            storeName = storeAndKey.store,
            keyName = storeAndKey.key,
            password = cmd.password ?: "",
            ukm = cmd.ukm.fromBase64(),
            mask = cmd.mask.fromBase64(),
            publicKey = pubKey,
            keyStoreProvider = keyStoreProvider
        )
        return CommandProcessResult.Processed(AgreeKeyCommandResult(id = cmd.id, agreeKey = agreeKey.toBase64()))
    }
}