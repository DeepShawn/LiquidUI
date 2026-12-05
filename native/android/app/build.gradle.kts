plugins {
    id("com.android.application")
}

val notices = tasks.register<Copy>("copyLiquidUINotices") {
    from("../../../LICENSE", "../../assets/fonts/OFL.txt")
    into(layout.buildDirectory.dir("liquidui-notices"))
}

android {
    namespace = "io.github.deepshawn.liquidui"
    compileSdk = 36
    ndkVersion = "29.0.14206865"
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    defaultConfig {
        applicationId = "io.github.deepshawn.liquidui"
        minSdk = 24
        targetSdk = 35
        versionCode = 2
        versionName = "0.1.0"
        ndk { abiFilters += listOf("arm64-v8a", "armeabi-v7a", "x86_64") }
        externalNativeBuild {
            cmake { arguments += "-DLIQUIDUI_BUILD_TESTS=OFF" }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.22.1"
        }
    }

    sourceSets["main"].assets.srcDir(notices)
}
