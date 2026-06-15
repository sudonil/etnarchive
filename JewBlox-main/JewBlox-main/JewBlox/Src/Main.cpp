#include "Memory/Communication.h"
#include "Game/Offsets/Offsets.h"
#include "Game/SDK/SDK.h"
#include "Render/Render.h"
#include "Core/Globals/Globals.h"
#include "Core/Cache/Cache.h"
#include "Core/Features/Visuals/Visuals.h"
#include "Core/Features/Aimbot/Aimbot.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <windows.h>
#include <atomic>
#include <mutex>

bool IsGameRunning(const wchar_t* windowTitle)
{
    HWND hwnd = FindWindowW(NULL, windowTitle);
    return hwnd != NULL;
}

std::atomic<bool> running(true);

std::mutex viewMutex;
RBX::Mat4 sharedViewMatrix;


void DataThread() {
    while (running) {
        PlayerCache::UpdatePlayers();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void AimThread() {
    while (running) {
        RBX::Mat4 viewMatrix;
        {
            std::lock_guard<std::mutex> lock(viewMutex);
            viewMatrix = sharedViewMatrix;
        }
        Aimbot::RunAimbot(viewMatrix);
    }
}


int main() {
    std::cout << "Searching for Roblox...\n";
    
    while (!Coms->Connect(L"RobloxPlayerBeta.exe")) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
    
    auto baseAddr = Coms->GetBase();
    std::cout << "Process ID: " << Coms->GetPID() << "\n";
    std::cout << "Base Address: 0x" << std::hex << baseAddr << std::dec << "\n";
    
    if (baseAddr == 0) {
        std::cout << "Base address is 0!\n";
        std::cout << "Press any key to exit...\n";
        std::cin.get();
        return -1;
    }
    
    auto fakeDataModelAddr = baseAddr + Offsets::FakeDataModel::Pointer;
    auto fakeDataModel = Coms->ReadMemory<uintptr_t>(fakeDataModelAddr);
    auto dataModelAddr = fakeDataModel + Offsets::FakeDataModel::RealDataModel;
    auto dataModelPtr = Coms->ReadMemory<uintptr_t>(dataModelAddr);

    std::cout << "FakeDataModel Addr: 0x" << std::hex << fakeDataModelAddr << std::dec << "\n";
    std::cout << "FakeDataModel Value: 0x" << std::hex << fakeDataModel << std::dec << "\n";
    std::cout << "DataModel Addr: 0x" << std::hex << dataModelAddr << std::dec << "\n";
    std::cout << "DataModel Ptr: 0x" << std::hex << dataModelPtr << std::dec << "\n";
    
    auto visualEngineAddr = baseAddr + Offsets::VisualEngine::Pointer;
    auto visualEngine = Coms->ReadMemory<uintptr_t>(visualEngineAddr);
    
    std::cout << "VisualEngine Addr: 0x" << std::hex << visualEngineAddr << std::dec << "\n";
    std::cout << "VisualEngine Value: 0x" << std::hex << visualEngine << std::dec << "\n";

    Globals::dataModel = RBX::RbxInstance(dataModelPtr);
    Globals::renderEngine = RBX::RenderEngine(visualEngine);

    
    Globals::workspace = Globals::dataModel.FindChildByClass("Workspace");
    Globals::players = Globals::dataModel.FindChildByClass("Players");
    Globals::camera = Globals::workspace.FindChildByClass("Camera");

    
    auto localPlayerAddr = Coms->ReadMemory<uintptr_t>(Globals::players.Addr + Offsets::Player::LocalPlayer);
    
    Globals::localPlayer = RBX::RbxInstance(localPlayerAddr);

    std::cout << "DataModel: 0x" << std::hex << dataModelPtr << std::dec << "\n";
    std::cout << "VisualEngine: 0x" << std::hex << visualEngine << std::dec << "\n";
    std::cout << "Workspace: 0x" << std::hex << Globals::workspace.Addr << std::dec << "\n";
    std::cout << "Players: 0x" << std::hex << Globals::players.Addr << std::dec << "\n";

    if (Globals::workspace.Addr == 0) {
        std::cout << "Workspace not found!" << std::endl;
    }
    if (Globals::players.Addr == 0) {
        std::cout << "Players service not found!" << std::endl;
    } else {
        auto initialPlayers = Globals::players.GetChildList();
        std::cout << "Initial player count: " << initialPlayers.size() << std::endl;
    }

    std::cout << "Camera: 0x" << std::hex << Globals::camera.Addr << std::dec << "\n";
    std::cout << "LocalPlayer: 0x" << std::hex << localPlayerAddr << std::dec << "\n\n";
    
    std::cout << "Initializing Discord Overlay Hijack...\n";

    OverlayWindow overlay;
    if (!overlay.Initialize()) {
        std::cout << "Failed to initialize overlay\n";
        std::cout << "Press any key to exit...\n";
        std::cin.get();
        return -1;
    }

    std::cout << "Overlay initialized successfully!\n";
    std::cout << "Drawing overlay...\n\n";

    std::thread dataThread(DataThread);
    std::thread aimThread(AimThread);

    while (Coms->IsConnected()) 
    {
        if (!IsGameRunning(L"Roblox")) 
        {
            break;
        }

        overlay.BeginFrame();
                   
        ImDrawList* drawList = ImGui::GetBackgroundDrawList();

        static auto lastTime = std::chrono::high_resolution_clock::now();
        static int frameCount = 0;
        static int fps = 0;

        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - lastTime).count();

        if (elapsed >= 1000) {
            fps = frameCount;
            frameCount = 0;
            lastTime = currentTime;
        }

        std::string watermark = "FPS: " + std::to_string(fps);
        ImVec2 textSize = ImGui::CalcTextSize(watermark.c_str());
        ImGuiIO& io = ImGui::GetIO();
        ImVec2 watermarkPos = ImVec2(io.DisplaySize.x - textSize.x - 10, 10);

        drawList->AddText(watermarkPos, IM_COL32(255, 255, 255, 255), watermark.c_str());

        if (Vars::Aimbot::enabled && Vars::Aimbot::showFOV) {
            ImGuiIO& io = ImGui::GetIO();
            ImVec2 center = ImVec2(io.DisplaySize.x / 2.0f, io.DisplaySize.y / 2.0f);
            drawList->AddCircle(center, Vars::Aimbot::fovRadius, IM_COL32(0, 0, 0, 255), 256, 2.0f);
            drawList->AddCircle(center, Vars::Aimbot::fovRadius, IM_COL32(255, 255, 255, 255), 256, 1.0f);
        }

        auto viewMatrix = Globals::renderEngine.GetViewMat();
        {
            std::lock_guard<std::mutex> lock(viewMutex);
            sharedViewMatrix = viewMatrix;
        }
        
        Visuals::RenderESP(drawList, viewMatrix);
        
        overlay.EndFrame();
    }
    
    running = false;
    dataThread.join();
    aimThread.join();

    overlay.Cleanup();
    
    return 0;
}
