#pragma once
#include <windows.h>
#include <d3d11.h>

namespace overlay {
    extern HWND window;
    extern ID3D11Device* d3d_device;
    extern ID3D11DeviceContext* d3d_context;
    extern IDXGISwapChain* swap_chain;
    extern ID3D11RenderTargetView* render_target_view;

    bool init();
    void render_loop();
    void cleanup();
}
