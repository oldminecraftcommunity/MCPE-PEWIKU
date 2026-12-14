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
- Polish Android building  

**Recent updates:**
- Play on linux / windows  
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


# Building

### Build all
useful for dev  
build both client and server: `make build-all`  
### Standalone server
build: `make build-server`  
build & run: `make run-server`  

The server needs `data/lang` next to it. On the first start it writes `server.properties` with its settings:
the language, the name, the port, the game type and so on. `pewiku_server --help` lists them.  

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
### Linux (Debian)
Install all dependencies, see them: **`make deps`**  
build: `make build-client`  
build & run: `make run-client`  
  
build in debug mode: `make run-client DEBUG=1 LOCAL=1`  
### Android
No Android build at the moment; a new one is planned.  
