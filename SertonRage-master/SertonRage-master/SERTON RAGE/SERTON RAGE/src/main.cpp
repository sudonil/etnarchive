#include <iostream>
#include <thread>
#include <windows.h>
#include <TlHelp32.h>
#include "memory/memory.hpp"
#include "cache/cache.hpp"
#include "features/aimbot.hpp"
#include "features/misc.hpp"
#include "overlay/overlay.hpp"
#include "../Latest Offsets/offsets.hpp"

DWORD GetProcessIdByName(const std::wstring& processName) {
    PROCESSENTRY32 processEntry;
    processEntry.dwSize = sizeof(PROCESSENTRY32);
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (Process32First(snapshot, &processEntry)) {
        do {
            if (!_wcsicmp(processEntry.szExeFile, processName.c_str())) {
                CloseHandle(snapshot);
                return processEntry.th32ProcessID;
            }
        } while (Process32Next(snapshot, &processEntry));
    }
    CloseHandle(snapshot);
    return 0;
}

uint64_t GetModuleBaseAddress(DWORD procId, const std::wstring& modName) {
    uint64_t modBaseAddr = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, procId);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);
        if (Module32First(hSnap, &modEntry)) {
            do {
                if (!_wcsicmp(modEntry.szModule, modName.c_str())) {
                    modBaseAddr = (uint64_t)modEntry.modBaseAddr;
                    break;
                }
            } while (Module32Next(hSnap, &modEntry));
        }
    }
    CloseHandle(hSnap);
    return modBaseAddr;
}

int main() {
    // Keep console visible for debugging
    SetConsoleTitleA("Serton Debug Console");
    std::cout << "========================================\n";
    std::cout << "   SERTON COMMAND - Debug Console\n";
    std::cout << "   Offsets: " << Offsets::ClientVersion << "\n";
    std::cout << "========================================\n\n";

    std::cout << "[+] Waiting for RobloxPlayerBeta.exe...\n";

    DWORD pid = 0;
    while (!(pid = GetProcessIdByName(L"RobloxPlayerBeta.exe"))) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    std::cout << "[+] Found Roblox PID: " << pid << "\n";
    memory::process_handle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    
    if (!memory::process_handle) {
        std::cout << "[!] Failed to open process. Are you running as Admin?\n";
        system("pause");
        return 1;
    }

    uint64_t base_address = GetModuleBaseAddress(pid, L"RobloxPlayerBeta.exe");
    std::cout << "[+] Module Base: 0x" << std::hex << base_address << std::dec << "\n";

    // --- Resolve FakeDataModel -> RealDataModel ---
    std::cout << "[+] FakeDataModel offset: 0x" << std::hex << Offsets::FakeDataModel::Pointer << std::dec << "\n";
    uint64_t fake_datamodel = memory::read<uint64_t>(base_address + Offsets::FakeDataModel::Pointer);
    std::cout << "[+] FakeDataModel ptr: 0x" << std::hex << fake_datamodel << std::dec << "\n";

    uint64_t datamodel = memory::read<uint64_t>(fake_datamodel + Offsets::FakeDataModel::RealDataModel);
    std::cout << "[+] RealDataModel ptr: 0x" << std::hex << datamodel << std::dec << "\n";

    if (!datamodel) {
        std::cout << "[!] FAILED: DataModel resolved to NULL. Offsets may be stale.\n";
        system("pause");
        return 1;
    }

    // --- Resolve VisualEngine ---
    uint64_t visual_engine = memory::read<uint64_t>(base_address + Offsets::VisualEngine::Pointer);
    std::cout << "[+] VisualEngine ptr: 0x" << std::hex << visual_engine << std::dec << "\n";

    if (!visual_engine) {
        std::cout << "[!] WARNING: VisualEngine resolved to NULL. ESP will not function.\n";
    }

    // --- Store into game state ---
    cache::game_state.datamodel = datamodel;
    cache::game_state.visual_engine = visual_engine;

    // --- Quick validation: read screen dims ---
    if (visual_engine) {
        Vector2 dims = memory::read<Vector2>(visual_engine + Offsets::VisualEngine::Dimensions);
        std::cout << "[+] Screen Dims: " << dims.x << " x " << dims.y << "\n";
    }

    // --- Quick validation: try to find Players service ---
    std::cout << "[+] Scanning DataModel children for services...\n";
    auto dm_children = cache::get_children(datamodel);
    std::cout << "[+] DataModel has " << dm_children.size() << " children\n";
    
    int printed = 0;
    for (uint64_t child : dm_children) {
        if (!child) continue;
        // Try pointer-to-string
        uint64_t name_ptr = memory::read<uint64_t>(child + Offsets::Instance::Name);
        std::string name_v1 = "?";
        if (name_ptr > 0x10000 && name_ptr < 0x7FFFFFFFFFFF)
            name_v1 = memory::read_string(name_ptr);
        // Try direct
        std::string name_v2 = memory::read_string(child + Offsets::Instance::Name);
        
        std::string name = (name_v1 != "Unknown" && name_v1 != "?") ? name_v1 : name_v2;
        
        if (printed < 30) {
            std::cout << "    [" << printed << "] 0x" << std::hex << child << std::dec
                      << "  ptr=\"" << name_v1 << "\"  direct=\"" << name_v2 << "\"\n";
            printed++;
        }
        
        if (name == "Players") {
            cache::game_state.players_service = child;
            std::cout << "    >>> FOUND Players @ 0x" << std::hex << child << std::dec << "\n";
        }
    }

    if (!cache::game_state.players_service) {
        std::cout << "[!] WARNING: Players service not found in DataModel children!\n";
    }

    std::cout << "\n[+] Starting Feature Threads...\n";
    std::thread(cache::update_loop).detach();
    std::thread(aimbot::run_loop).detach();
    std::thread(misc::run_loop).detach();

    std::cout << "[+] Initializing D3D11 Overlay...\n";
    if (!overlay::init()) {
        std::cout << "[!] Failed to initialize overlay.\n";
        system("pause");
        return 1;
    }

    std::cout << "[+] Serton Command ACTIVE. Press INSERT to toggle menu.\n";
    std::cout << "[+] Console stays open for debugging. Close it to exit.\n\n";

    // DO NOT hide console - keep it for debug output
    // ShowWindow(GetConsoleWindow(), SW_HIDE);

    overlay::render_loop();
    overlay::cleanup();

    return 0;
}
