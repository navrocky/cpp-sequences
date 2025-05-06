plugins {
    application
    kotlin("jvm") version "2.1.10"
    kotlin("plugin.serialization") version "2.1.20"
    id("com.gradleup.shadow") version "8.3.6"
}

group = "pro.rnds.klyuchnik"
version = "1.0"

repositories {
    mavenCentral()
}

application {
    mainClass = "pro.rnds.klyuchnik.MainKt"
}

dependencies {
    implementation(fileTree("libs") { include("*.jar") })
    implementation("org.jetbrains.kotlinx:kotlinx-serialization-json:1.8.1")
    implementation("ch.qos.logback:logback-classic:1.4.14")
    // bridge Java Logging to Slf4j
    implementation("org.slf4j:jul-to-slf4j:1.7.36")
    testImplementation(kotlin("test"))
}

tasks.test {
    useJUnitPlatform()
}

kotlin {
    jvmToolchain(11)
}
