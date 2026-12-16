plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.airdefense.pvosim"
    compileSdk = 35
    defaultConfig {
        applicationId = "com.airdefense.pvosim"
        minSdk = 31
        targetSdk = 35
        versionCode = 1
        versionName = "1.0.0"
        ndk { abiFilters += listOf("arm64-v8a") }
        externalNativeBuild { cmake { cppFlags += listOf("-std=c++17", "-O3", "-Wall", "-Wextra") } }
    }
    signingConfigs {
        val uploadKey = System.getenv("PVO_KEYSTORE")
        if (!uploadKey.isNullOrBlank()) {
            create("upload") {
                storeFile = file(uploadKey)
                storePassword = System.getenv("PVO_STORE_PASSWORD")
                keyAlias = System.getenv("PVO_KEY_ALIAS")
                keyPassword = System.getenv("PVO_KEY_PASSWORD")
            }
        }
    }
    buildTypes {
        release {
            isMinifyEnabled = false
            // CI can use persistent repository secrets; otherwise produce an installable debug-signed APK.
            signingConfig = if (System.getenv("PVO_KEYSTORE").isNullOrBlank()) signingConfigs.getByName("debug") else signingConfigs.getByName("upload")
        }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.22.1" } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
}
