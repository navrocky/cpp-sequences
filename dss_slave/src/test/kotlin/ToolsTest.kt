import pro.rnds.klyuchnik.execWithRetry
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFails

class ToolsTest {
    @Test
    fun execRetryTest() {
        var execCount = 0
        assertFails {
            execWithRetry(
                tag = "<c6e9fd23>",
                retryCount = 3,
                delayMsec = 100,
                doContinue = { it is IllegalStateException },
            ) {
                execCount++
                throw IllegalStateException("<8cee867b> Illegal state")
            }
        }
        assertEquals(3, execCount)
    }
}