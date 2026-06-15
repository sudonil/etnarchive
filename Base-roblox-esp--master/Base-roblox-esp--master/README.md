# Roblox Rivals Base External ESP

A high-performance C++ external ESP/cheat skeleton for **Roblox Rivals** designed for Windows 11. It utilizes direct memory manipulation, offsets dynamic caching, and a hardware-accelerated DirectX 11 overlay for butter-smooth visual drawing.

---

## ⚡ Features

- **Direct Memory Access**: Bypasses detection vectors by operating completely externally via a custom memory manager.
- **Direct3D 11 Overlay**: Fully hardware-accelerated drawing wrapper using ImGui for modern, flicker-free rendering.
- **Dynamic Caching System**: Offloads intensive memory traversal to dedicated background threads, ensuring 0% game-rendering lag.
- **SDK & Math Utilities**: Complete 3D-to-2D World-To-Screen projection, instance tree traversal, and dynamic offset resolution.

---

## 🛠️ How to Compile & Run

### Prerequisites
1. **Windows 11** (x64 Architecture)
2. **Visual Studio 2022** (with *Desktop Development with C++* workload installed)
3. **Roblox Player** running the desktop 64-bit client (`RobloxPlayerBeta.exe`)

---

### Step-by-Step Compilation & Setup

1. **Clone the Repository**
   ```bash
   git clone https://github.com/luuk112288-jpg/Base-roblox-esp-.git
   cd Base-roblox-esp-
   ```

2. **Open the Project**
   - Double-click `RobloxRivalsBest.sln` to load the project inside Visual Studio 2022.

3. **Configure Build Settings**
   - Set the build configuration to **Release** and architecture to **x64** in the top toolbar:
     - `Release` | `x64`

4. **Verify SDK Configuration & Offsets**
   - Ensure the files inside the `SDK` folder match the latest Roblox engine updates.
   - If offsets have updated, run the Python offset updater tool in the directory to pull the latest memory addresses:
     ```bash
     python update_offsets.py
     ```

5. **Build the Binary**
   - Press `Ctrl + Shift + B` (or right-click the project in the Solution Explorer and select **Build**).
   - The compiled executable will be generated at:
     `x64/Release/RobloxRivalsBest.exe`

---

### How to Run the Cheat

1. **Launch Roblox**
   - Start Roblox and join a game of **Roblox Rivals**. Make sure it runs as `RobloxPlayerBeta.exe` (64-bit).

2. **Run as Administrator**
   - Navigate to the compiled build directory: `x64/Release/`
   - Right-click `RobloxRivalsBest.exe` and select **Run as administrator**.
   - *Note: Administrator privileges are required to open a handle to Roblox's process memory (`OpenProcess`).*

3. **Overlay & Control**
   - Once attached, the console will print `[+] Attached to Roblox!`.
   - The DirectX 11 ImGui overlay will initialize and hook over your game view.
   - Press **INSERT** on your keyboard to toggle the visual settings menu overlay.
