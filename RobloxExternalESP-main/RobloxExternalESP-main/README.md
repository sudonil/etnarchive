# Sora RBX ESP (C++ / ImGui)
<img width="1422" height="756" alt="image" src="https://github.com/user-attachments/assets/a8001c4c-1c63-4ad5-9c72-350225dc8fd9" />

C++ rewrite of the Roblox external ESP using ImGui for the overlay and menu.

## Requirements

- Windows 10/11
- CMake 3.16+
- Visual Studio 2019+ (or MSVC) or MinGW with C++17
- Roblox running (join a game first)
- **Run as Administrator**

## Build

```bash
cd cpp
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

Or open the folder in Visual Studio and use the CMake integration.

## Usage

1. Start Roblox and join any game.
2. Run `SoraRBXESP.exe` as Administrator.
3. **Insert** key toggles the menu visibility.
4. Use the menu checkbox to enable/disable ESP.

## Features

- ESP: boxes, names, health for other players
- ImGui menu with Enable ESP checkbox
- Transparent overlay (black = see-through)
- Topmost via background thread
- Click-through when not using menu

## Structure

- `src/main.cpp` - entry, game loop
- `src/memory.cpp/h` - process attach, read
- `src/game.cpp/h` - datamodel, players, view matrix
- `src/overlay.cpp/h` - DirectX 11 + ImGui
- `src/offsets.hpp` - Roblox offsets (update when client changes)

## Updating Offsets

When Roblox updates, get new offsets from [dumper.jonah.cool](https://dumper.jonah.cool/offsets.py) and update `src/offsets.hpp`.

