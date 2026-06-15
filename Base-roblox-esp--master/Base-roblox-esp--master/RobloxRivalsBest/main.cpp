#include <iostream>
#include <thread>
#include "memory.h"
#include "sdk.h"
#include "overlay.h"
#include "features.h"

int main() {
    SetConsoleTitleW(L"Serton External Loader");

    std::cout << "[+] Waiting for RobloxPlayerBeta.exe...\n";
    while (!mem.Init(L"RobloxPlayerBeta.exe")) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
    std::cout << "[+] Attached to Roblox! Base: 0x" << std::hex << mem.GetBase() << std::dec << "\n";

    std::cout << "[+] Initializing SDK...\n";
    if (!SDK::Init()) {
        std::cout << "[-] Failed to initialize SDK. Offsets might be outdated.\n";
        system("pause");
        return 1;
    }
    std::cout << "[+] SDK Initialized successfully.\n";

    std::cout << "[+] Validating Core Pointers...\n";
    if (!SDK::visualEngine.IsValid() || !SDK::workspace.IsValid() || !SDK::playersService.IsValid()) {
        std::cout << "[-] Core pointers invalid. Please check Offsets.Json and re-run update script.\n";
        system("pause");
        return 1;
    }

    std::cout << "[+] Starting feature threads...\n";
    std::thread(features::CacheThread).detach();

    std::cout << "[+] Initializing D3D11 Overlay & MinHook...\n";
    if (!overlay::Init()) {
        std::cout << "[-] Failed to initialize overlay.\n";
        system("pause");
        return 1;
    }

    return 0;
}
