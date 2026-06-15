#pragma once
#include <Windows.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <iostream>
#include <thread>
#include <chrono>
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_win32.h"
#include "ImGui/imgui_impl_dx11.h"
#include "../Core/Vars/Vars.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Discord Overlay Hijack - DX11 Implementation
class OverlayWindow {
private:
    HWND discordOverlay;
    
    ID3D11Device* d3dDevice;
    ID3D11DeviceContext* d3dContext;
    IDXGISwapChain* swapChain;
    ID3D11RenderTargetView* renderTarget;
    
    UINT resizeWidth;
    UINT resizeHeight;

    void CreateRenderTarget() {
        ID3D11Texture2D* backBuffer = nullptr;
        swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
        if (backBuffer) {
            d3dDevice->CreateRenderTargetView(backBuffer, nullptr, &renderTarget);
            backBuffer->Release();
        }
    }

    void CleanupRenderTarget() {
        if (renderTarget) {
            renderTarget->Release();
            renderTarget = nullptr;
        }
    }

    void CleanupDeviceD3D11() {
        CleanupRenderTarget();
        if (swapChain) { swapChain->Release(); swapChain = nullptr; }
        if (d3dContext) { d3dContext->Release(); d3dContext = nullptr; }
        if (d3dDevice) { d3dDevice->Release(); d3dDevice = nullptr; }
    }

    bool CreateDeviceD3D11(HWND hwnd) {
        DXGI_SWAP_CHAIN_DESC sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.BufferCount = 2;
        sd.BufferDesc.Width = 0;
        sd.BufferDesc.Height = 0;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 0;
        sd.BufferDesc.RefreshRate.Denominator = 0;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

        D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
        D3D_FEATURE_LEVEL obtainedLevel;

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            0,
            featureLevels,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &swapChain,
            &d3dDevice,
            &obtainedLevel,
            &d3dContext
        );

        if (FAILED(hr)) {
            // Fallback to WARP if hardware fails
            hr = D3D11CreateDeviceAndSwapChain(
                nullptr,
                D3D_DRIVER_TYPE_WARP,
                nullptr,
                0,
                featureLevels,
                2,
                D3D11_SDK_VERSION,
                &sd,
                &swapChain,
                &d3dDevice,
                &obtainedLevel,
                &d3dContext
            );
            
            if (FAILED(hr))
                return false;
        }

        CreateRenderTarget();
        return true;
    }

public:
    OverlayWindow() 
        : discordOverlay(nullptr), d3dDevice(nullptr), d3dContext(nullptr),
          swapChain(nullptr), renderTarget(nullptr), resizeWidth(0), resizeHeight(0) {
    }

    bool Initialize() {
        // Find Discord overlay window
        std::cout << "[*] Searching for Discord Overlay...\n";
        
        discordOverlay = FindWindowA("Chrome_WidgetWin_1", "Discord Overlay");
        int attempts = 0;
        
        while (!discordOverlay && attempts < 30) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            discordOverlay = FindWindowA("Chrome_WidgetWin_1", "Discord Overlay");
            attempts++;
            
            if (attempts % 5 == 0) {
                std::cout << "[*] Still waiting for Discord Overlay... (Make sure Discord overlay is enabled)\n";
            }
        }

        if (!discordOverlay) {
            std::cout << "[!] Discord Overlay not found! Make sure:\n";
            std::cout << "    1. Discord is running\n";
            std::cout << "    2. Discord overlay is enabled in settings\n";
            std::cout << "    3. You've opened the overlay at least once (Shift+`)\n";
            return false;
        }

        std::cout << "[+] Discord Overlay found!\n";

        // Create D3D11 device
        if (!CreateDeviceD3D11(discordOverlay)) {
            std::cout << "[!] Failed to create D3D11 device\n";
            CleanupDeviceD3D11();
            return false;
        }

        std::cout << "[+] D3D11 device created\n";

        // Initialize ImGui
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();
        ImGui_ImplWin32_Init(discordOverlay);
        ImGui_ImplDX11_Init(d3dDevice, d3dContext);

        std::cout << "[+] ImGui initialized\n";
        return true;
    }

    void BeginFrame() {
        // Process Discord overlay messages
        MSG msg;
        while (PeekMessage(&msg, discordOverlay, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // Handle window resize
        if (resizeWidth != 0 && resizeHeight != 0) {
            CleanupRenderTarget();
            swapChain->ResizeBuffers(0, resizeWidth, resizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            resizeWidth = resizeHeight = 0;
            CreateRenderTarget();
        }

        // Start ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
    }

    void RenderMenu() {
        // Menu removed - use Config namespace in Vars.h to change settings
    }

    void EndFrame() {
        ImGui::Render();

        // Clear and render
        float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        d3dContext->OMSetRenderTargets(1, &renderTarget, nullptr);
        d3dContext->ClearRenderTargetView(renderTarget, clearColor);

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        
        // Present with no vsync for maximum performance
        swapChain->Present(0, 0);
    }

    void Cleanup() {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        CleanupDeviceD3D11();
        
        std::cout << "[+] Overlay cleaned up\n";
    }

    HWND GetWindowHandle() const { return discordOverlay; }
    
    void SetResizeSize(UINT width, UINT height) {
        resizeWidth = width;
        resizeHeight = height;
    }
};
