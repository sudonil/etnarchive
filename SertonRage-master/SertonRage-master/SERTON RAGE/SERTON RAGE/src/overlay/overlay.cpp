#include "overlay.hpp"
#include "../menu/menu.hpp"
#include "../features/esp.hpp"
#include "../settings.hpp"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <iostream>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace overlay {
    HWND window = nullptr;
    ID3D11Device* d3d_device = nullptr;
    ID3D11DeviceContext* d3d_context = nullptr;
    IDXGISwapChain* swap_chain = nullptr;
    ID3D11RenderTargetView* render_target_view = nullptr;

    LRESULT CALLBACK window_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }

    bool init() {
        WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, window_proc, 0L, 0L, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, L"SertonOverlay", NULL };
        RegisterClassEx(&wc);
        window = CreateWindowEx(WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED, wc.lpszClassName, L"Serton Overlay", WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), NULL, NULL, wc.hInstance, NULL);

        SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
        SetLayeredWindowAttributes(window, RGB(0, 0, 0), 0, LWA_COLORKEY);

        DXGI_SWAP_CHAIN_DESC sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.BufferCount = 2;
        sd.BufferDesc.Width = 0;
        sd.BufferDesc.Height = 0;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = window;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        UINT createDeviceFlags = 0;
        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
        if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &swap_chain, &d3d_device, &featureLevel, &d3d_context) != S_OK)
            return false;

        ID3D11Texture2D* pBackBuffer;
        swap_chain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
        d3d_device->CreateRenderTargetView(pBackBuffer, NULL, &render_target_view);
        pBackBuffer->Release();

        ShowWindow(window, SW_SHOWDEFAULT);
        UpdateWindow(window);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(window);
        ImGui_ImplDX11_Init(d3d_device, d3d_context);

        return true;
    }

    void render_loop() {
        bool running = true;
        MSG msg;
        while (running) {
            while (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
                if (msg.message == WM_QUIT) running = false;
            }
            if (!running) break;

            if (GetAsyncKeyState(VK_INSERT) & 1) settings::menu::open = !settings::menu::open;

            long wl = GetWindowLong(window, GWL_EXSTYLE);
            if (settings::menu::open) {
                SetWindowLong(window, GWL_EXSTYLE, wl & ~WS_EX_TRANSPARENT);
            } else {
                SetWindowLong(window, GWL_EXSTYLE, wl | WS_EX_TRANSPARENT);
            }

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            menu::render();
            esp::render(ImGui::GetBackgroundDrawList());

            ImGui::Render();
            const float clear_color_with_alpha[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            d3d_context->OMSetRenderTargets(1, &render_target_view, NULL);
            d3d_context->ClearRenderTargetView(render_target_view, clear_color_with_alpha);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            swap_chain->Present(1, 0); // VSYNC
        }
    }

    void cleanup() {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        if (render_target_view) { render_target_view->Release(); render_target_view = NULL; }
        if (swap_chain) { swap_chain->Release(); swap_chain = NULL; }
        if (d3d_context) { d3d_context->Release(); d3d_context = NULL; }
        if (d3d_device) { d3d_device->Release(); d3d_device = NULL; }
        DestroyWindow(window);
        UnregisterClass(L"SertonOverlay", GetModuleHandle(NULL));
    }
}
