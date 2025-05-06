@file:OptIn(ExperimentalSerializationApi::class)

package pro.rnds.klyuchnik

import kotlinx.serialization.ExperimentalSerializationApi
import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable
import kotlinx.serialization.json.ClassDiscriminatorMode
import kotlinx.serialization.json.Json
import org.slf4j.LoggerFactory
import java.util.*

@Serializable
sealed interface Notification {
    @Serializable
    @SerialName("serviceReady")
    class ServiceReady : Notification
}

@Serializable
sealed interface CommandResult {
    val id: String?
}

@Serializable
class ErrorCommandResult(val errorMessage: String, override val id: String?) : CommandResult

@Serializable
sealed interface Command {
    val id: String
}

private val logger = LoggerFactory.getLogger("CommandProcessor")


sealed interface CommandProcessResult {
    class Processed(val result: CommandResult) : CommandProcessResult
    data object CannotProcess : CommandProcessResult
}

interface CommandProcessor {
    fun process(command: Command): CommandProcessResult
}

private fun Notification.writeJson(serializer: Json) {
    println(serializer.encodeToString(this))
}

private fun CommandResult.writeJson(serializer: Json) {
    println(serializer.encodeToString(this))
}

private fun decodeCommand(line: String, commandDeserializer: Json, resultSerializer: Json): Command? {
    try {
        return commandDeserializer.decodeFromString<Command>(line)
    } catch (e: Exception) {
        logger.error("<6a58b88d> Command decoding error: ${e.message}")
        ErrorCommandResult(
            id = null,
            errorMessage = e.message ?: "Unknown error"
        ).writeJson(resultSerializer)
        return null
    }
}

private fun processCommand(command: Command, processors: List<CommandProcessor>, resultSerializer: Json) {
    try {
        for (processor in processors) {
            when (val processResult = processor.process(command)) {
                CommandProcessResult.CannotProcess -> {}
                is CommandProcessResult.Processed -> {
                    processResult.result.writeJson(resultSerializer)
                    return
                }
            }
        }
        throw RuntimeException("Command cannot be processed")
    } catch (e: Exception) {
        logger.error("<8d5a7c19> Command processing error: ${e.message}", e)
        ErrorCommandResult(
            id = command.id,
            errorMessage = e.message ?: "Unknown error"
        ).writeJson(resultSerializer)
    }
}

fun processCommands(processors: List<CommandProcessor>) {
    val scanner = Scanner(System.`in`)
    val commandSerializer = Json { classDiscriminator = "command" }
    val resultSerializer = Json { classDiscriminatorMode = ClassDiscriminatorMode.NONE }
    val notificationSerializer = Json { classDiscriminator = "notification" }
    Notification.ServiceReady().writeJson(notificationSerializer)
    while (scanner.hasNextLine()) {
        val line = scanner.nextLine()
        logger.debug("<a9fa36ad> Received command: $line")
        val command = decodeCommand(
            line = line,
            resultSerializer = resultSerializer,
            commandDeserializer = commandSerializer
        )
        if (command != null) {
            processCommand(
                command = command,
                processors = processors,
                resultSerializer = resultSerializer
            )
        }
    }
}