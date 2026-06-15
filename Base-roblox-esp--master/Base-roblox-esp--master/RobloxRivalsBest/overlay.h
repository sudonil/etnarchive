#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dwmapi.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "settings.h"
#include "ImAdd.h"
#include "features.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace overlay {
    inline HWND hwnd = nullptr;
    inline ID3D11Device* pDevice = nullptr;
    inline ID3D11DeviceContext* pContext = nullptr;
    inline IDXGISwapChain* pSwapChain = nullptr;
    inline ID3D11RenderTargetView* pRenderTargetView = nullptr;

    inline void SetupImGuiStyle() {
        ImGuiStyle& style = ImGui::GetStyle();
        
        style.WindowRounding = 0;
        style.ChildRounding = 0;
        style.FrameRounding = 0;
        style.WindowBorderSize = 1;
        style.FrameBorderSize = 1;

        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.11f, 0.11f, 1.0f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.11f, 0.11f, 0.11f, 1.0f);
        style.Colors[ImGuiCol_Border] = ImVec4(0, 0, 0, 1.0f);
        style.Colors[ImGuiCol_Text] = ImVec4(1, 1, 1, 1.0f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.33f, 0.27f, 0.39f, 1.0f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.40f, 0.345f, 0.46f, 1.0f);
        style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.235f, 0.176f, 0.286f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.137f, 0.137f, 0.137f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.33f, 0.27f, 0.39f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.235f, 0.176f, 0.286f, 1.0f);
        style.Colors[ImGuiCol_FrameBg] = style.Colors[ImGuiCol_Button];
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.20f, 1.0f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.25f, 0.25f, 0.25f, 1.0f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.33f, 0.27f, 0.39f, 1.0f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.40f, 0.345f, 0.46f, 1.0f);
        style.Colors[ImGuiCol_CheckMark] = ImVec4(0.0f, 1.0f, 0.5f, 1.0f);
    }

    inline void DrawMenu() {
        if (!settings::menu::open) return;

        ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Serton External", &settings::menu::open, ImGuiWindowFlags_NoCollapse)) {
            static int tab = 0;
            if (ImGui::Button("Visuals", ImVec2(100, 30))) tab = 0; ImGui::SameLine();
            if (ImGui::Button("Settings", ImVec2(100, 30))) tab = 1;

            ImGui::Separator();

            if (tab == 0) {
                ImAdd::CheckBox("Enable Visuals", &settings::visuals::enabled);
                
                ImAdd::CheckBox("Box", &settings::visuals::box);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImAdd::GetColorPickerWidth());
                ImAdd::ColorEdit4("##box_col", settings::visuals::box_color);

                ImAdd::CheckBox("Name", &settings::visuals::name);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImAdd::GetColorPickerWidth());
                ImAdd::ColorEdit4("##name_col", settings::visuals::name_color);

                ImAdd::CheckBox("Health", &settings::visuals::health);
                
                ImAdd::CheckBox("Distance", &settings::visuals::distance);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImAdd::GetColorPickerWidth());
                ImAdd::ColorEdit4("##dist_col", settings::visuals::distance_color);

                ImAdd::CheckBox("Tracers", &settings::visuals::tracers);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImAdd::GetColorPickerWidth());
                ImAdd::ColorEdit4("##tracer_col", settings::visuals::tracers_color);

                ImAdd::CheckBox("Chams (Fill)", &settings::visuals::chams);
                ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImAdd::GetColorPickerWidth());
                ImAdd::ColorEdit4("##chams_col", settings::visuals::chams_color);
            }
            if (tab == 1) {
                ImGui::Text("Menu Key: Insert");
            }
        }
        ImGui::End();
    }

    inline void Render() {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Toggle menu with Insert
        if (GetAsyncKeyState(settings::menu::keybind) & 1) {
            settings::menu::open = !settings::menu::open;
            long exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
            if (settings::menu::open) {
                exStyle &= ~WS_EX_TRANSPARENT;
                SetForegroundWindow(hwnd);
            } else {
                exStyle |= WS_EX_TRANSPARENT;
            }
            SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
        }

        features::RenderVisuals();
        DrawMenu();

        ImGui::Render();
        pContext->OMSetRenderTargets(1, &pRenderTargetView, nullptr);
        float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        pContext->ClearRenderTargetView(pRenderTargetView, clearColor);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        pSwapChain->Present(1, 0);
    }

    inline LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }

    inline bool Init() {
        WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"SertonOverlay", nullptr };
        ::RegisterClassEx(&wc);

        hwnd = ::CreateWindowEx(
            WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED,
            wc.lpszClassName, L"Serton Overlay", WS_POPUP,
            0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
            nullptr, nullptr, wc.hInstance, nullptr
        );

        if (!hwnd) return false;

        SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

        MARGINS margins = { -1 };
        DwmExtendFrameIntoClientArea(hwnd, &margins);

        DXGI_SWAP_CHAIN_DESC sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.BufferCount = 2;
        sd.BufferDesc.Width = GetSystemMetrics(SM_CXSCREEN);
        sd.BufferDesc.Height = GetSystemMetrics(SM_CYSCREEN);
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 0;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            featureLevelArray, 2, D3D11_SDK_VERSION,
            &sd, &pSwapChain, &pDevice, &featureLevel, &pContext
        );
        if (hr != S_OK) return false;

        // Create render target from back buffer
        ID3D11Texture2D* pBackBuffer = nullptr;
        pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
        if (!pBackBuffer) return false;
        pDevice->CreateRenderTargetView(pBackBuffer, nullptr, &pRenderTargetView);
        pBackBuffer->Release();

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.IniFilename = nullptr;

        SetupImGuiStyle();

        ImGui_ImplWin32_Init(hwnd);
        ImGui_ImplDX11_Init(pDevice, pContext);

        ShowWindow(hwnd, SW_SHOWDEFAULT);
        UpdateWindow(hwnd);

        // Direct render loop — no hooks needed for external overlay
        MSG msg;
        ZeroMemory(&msg, sizeof(msg));
        while (msg.message != WM_QUIT) {
            if (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
                ::TranslateMessage(&msg);
                ::DispatchMessage(&msg);
                continue;
            }
            Render();
        }

        // Cleanup
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        if (pRenderTargetView) pRenderTargetView->Release();
        if (pSwapChain) pSwapChain->Release();
        if (pContext) pContext->Release();
        if (pDevice) pDevice->Release();
        ::DestroyWindow(hwnd);
        ::UnregisterClass(wc.lpszClassName, wc.hInstance);

        return true;
    }
}
