# Multiplayer OpenGL Minecraft Clone

<img width="2549" height="1436" alt="Zrzut ekranu" src="https://github.com/user-attachments/assets/ae5afa28-01a3-44a0-8055-7567e21b5ddf" />

## Features
* **Multiplayer:** Real-time synchronization between players.
* **Procedural World:** Infinite terrain generation using noise functions.
* **Optimized Rendering:** Chunk management and greedy meshing/face culling.
* **Cross-platform:** Native support for Windows and macOS.

## Build

### Prerequisites
* **C++23 Compiler**
* **CMake 3.20+**

## Build using presets:

On Windows:

```Bash
# For Debug (with ImGui and Logging)
cmake --preset windows-debug
cmake --build build/windows-debug

# For Release
cmake --preset windows-release
cmake --build build/windows-release
```
On macOS:

```Bash
# For Debug (with ImGui and Logging)
cmake --preset macos-debug
cmake --build build/macos-debug

# For Release
cmake --preset macos-release
cmake --build build/macos-release
```
> \[!NOTE]
>
> * AIf you are using VS Code or CLion, the IDE should automatically detect these presets.
