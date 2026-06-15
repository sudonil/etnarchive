# SERTON RAGE

A C++ application utilizing DirectX 11 and the Dear ImGui library for rendering user interfaces.

## Project Structure

- **src/**: Core source files of the application.
  - **cache/**: Local data caching utilities.
  - **features/**: Main application logic and feature modules.
  - **memory/**: Utilities for low-level memory operations.
  - **menu/**: ImGui-based user interface components.
  - **overlay/**: DirectX 11 rendering and window hook setup.
- **minhook-master/**: MinHook library integration for function hooking.

## Prerequisites

To compile and run this project, you will need:
- Windows 10 or 11
- Visual Studio 2022 (with the **Desktop development with C++** workload installed)
- Windows SDK

## Compilation Instructions

1. Open `SERTON RAGE.sln` in Visual Studio 2022.
2. Select the desired configuration (e.g., `Release`) and platform (`x64`).
3. Build the solution (Ctrl + Shift + B).
4. The output binary will be located in the corresponding output directory (e.g., `x64/Release/`).
