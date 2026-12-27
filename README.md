# Pewiku
**Whats it?**  
Implementation of a block-based game inspired by Minecraft.  
Right now this project corresponds to Minecraft Pocket Edition v0.6.2-pre0.7  

Discord: [https://discord.gg/e5pHK5u2UD](https://discord.gg/e5pHK5u2UD)  

**Goals:**  
- Full compliance with MCPE 0.7 & 0.8  
- Saving MCPE experience from gameplay  
> Release updates according to the MCPE versions. Version 0.8 is not a goal, but an intermediate stage. The target is version 1.0-1.2

**Tasks:**  
- Porting 0.8 features (GUI, level, renderer, network):  
  - wip: gui (is right now)  
- Fixing bugs  
- Test the Android client on more devices

**Recent updates:**
- Play on Linux, Windows and Android
- PC controls  
- New sounds  
- New chest model  

**Features:**  
- Basic blocks  
- World generation like MC beta  
- Crafting system  
- Creative/Survival game modes  
- Multiplayer & Server core includes  


# Assets
You should take the assets from the original MCPE or use your custom assets.   
`data/lang` and `data/images/pewiku` are our own and come with the repository.  
The sun and the moon are from MCPE 0.11: `sun.png` and `moon_phases.png` of `images/environment`.  


# Building

### Build all
useful for dev  
build both client and server: `make build-all`  
### Standalone server
build: `make build-server`  
build & run: `make run-server`  

The server needs `data/lang` next to it. On the first start it writes `server.properties` with its settings:
the language, the name, the port, the game type and so on. `pewiku_server --help` lists them.  

More files appear next to it. Each begins with a comment about its lines, and the server takes the changes while it runs:
- `gamerules.properties`: the rules of the world, the password of the server and the password of the operators;
- `operators.txt`: the players who may change the world from the game;
- `bans.txt`: who may not enter;
- `passwords.txt`: filled by the server itself, no password can be read from it.

The rule `playerPasswords` is on for a new server: a player name that has a password cannot be taken by anyone else.
MCPE 0.8.1 cannot ask for passwords. It enters under a free name, and never when `serverPassword` is on.  

### Windows
Open the repository folder in Visual Studio 2026 with the C++ workload: it builds from `CMakePresets.json`
(below) and takes the libraries from vcpkg.  
### CMake presets
`CMakePresets.json` lists the builds: `windows-msvc-debug`, `windows-msvc-release` (x64, libraries from vcpkg),
`linux-gcc-debug`, `linux-gcc-release` and `linux-clang-debug`. Visual Studio, VS Code (CMake Tools) and CLion
offer them when you open the folder. From a terminal (on Windows, a Developer PowerShell for VS):  
```
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
```
The build goes to `build/<preset>`, along with `compile_commands.json` for clangd and other tools.  
`windows-msvc-asan` and `linux-clang-asan` are Debug builds with sanitizers. The program stops with a report on
an out-of-bounds access or a use of freed memory; on Linux it also reports leaks and undefined behaviour. Other
presets take them as options, `-DPEWIKU_ASAN=ON` and `-DPEWIKU_UBSAN=ON` (GCC and Clang): see
`cmake/Sanitizers.cmake`.  
`-DPEWIKU_TRACY=ON` measures the game with the Tracy profiler: see `cmake/Tracy.cmake`.  
### Linux (Debian)
Install all dependencies, see them: **`make deps`**  
build: `make build-client`  
build & run: `make run-client`  
  
build in debug mode: `make run-client DEBUG=1 LOCAL=1`  
### Android
Open `android/` in Android Studio and install SDK 36, NDK 28.2.13676358 and CMake 3.31.6 with its
SDK Manager. Or build from a console in `android/`, with `JAVA_HOME` set to the JBR of Android Studio
and `ANDROID_HOME` to the SDK (`./gradlew` on Linux):
```
.\gradlew.bat :app:installDebug
```
- The game needs Android 8.0 (API 26). The first build downloads the Android libraries and libpng.
- Gradle packs the images and languages of `handheld/data` into the APK, so put the textures there first.
- The APK is for `arm64-v8a`. Add `"-Ppewiku.abis=arm64-v8a,x86_64"` for an emulator.
- `:app:assembleRelease "-Ppewiku.abis=armeabi-v7a,arm64-v8a" "-Ppewiku.splitAbis=true"` makes an unsigned
  APK for each processor. Sign them with [apksigner](https://developer.android.com/tools/apksigner) and keep
  the keystore out of the repository.
- Worlds and settings are in the private files of the app and are removed together with it.
- The `Pewiku` tag of Logcat has the log of the game.

The code is in `handheld/src/platform/android`: [GameActivity](https://developer.android.com/games/agdk/game-activity)
passes the window and the input to it, [Oboe](https://developer.android.com/games/sdk/oboe) plays the sounds.
`client/renderer/FixedFunction.cpp` draws the OpenGL 1 calls of the game with the shaders of OpenGL ES.
