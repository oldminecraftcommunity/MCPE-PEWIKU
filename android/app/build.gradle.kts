plugins {
    id("com.android.application") version "9.4.1"
}

val architectures = providers.gradleProperty("pewiku.abis").orElse("arm64-v8a,x86_64").get().split(',')
val separateApks = providers.gradleProperty("pewiku.splitAbis").orNull.toBoolean()

android {
    namespace = "org.pewiku.game"
    compileSdk = 36
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "org.pewiku.game"
        minSdk = 26
        targetSdk = 36
        versionCode = 20100
        versionName = "R2.1"
        ndk {
            if (!separateApks) abiFilters += architectures
        }
        externalNativeBuild {
            cmake {
                arguments += listOf("-DANDROID_STL=c++_shared", "-DPEWIKU_TESTS=OFF", "-DPEWIKU_UNITY_BUILD=ON")
                targets += "pewiku"
            }
        }
    }

    splits {
        abi {
            isEnable = separateApks
            reset()
            include(*architectures.toTypedArray())
            isUniversalApk = false
        }
    }
    buildFeatures { prefab = true }
    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.31.6"
        }
    }
    sourceSets["main"].assets.directories += "../../handheld/data"
    androidResources {
        // The native sound bank is compiled into the client. Skip archives, source art and other platforms.
        ignoreAssetsPattern = "!.svn:!.git:.*:!CVS:!thumbs.db:!picasa.ini:!*~:*.zip:*.clip:*.bak.png:*.before-mob-ai:info.txt:sound:app:fonts"
    }
}

dependencies {
    implementation("androidx.games:games-activity:4.4.2")
    implementation("androidx.appcompat:appcompat:1.7.0")
    implementation("com.google.oboe:oboe:1.11.2")
}
