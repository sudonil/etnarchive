#include "overlay.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <dxgi.h>
#include <thread>
#include <atomic>
#include <cstdio>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

static std::atomic<bool> g_topmostStop{false};

static void topmostThread(HWND hwnd) {
    while (!g_topmostStop.load()) {
        if (hwnd && IsWindow(hwnd)) {
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
        Sleep(30);
    }
}

Overlay::~Overlay() {
    shutdown();
}

bool Overlay::init(int width, int height) {
    m_width = width;
    m_height = height;
    if (!createWindow(width, height)) return false;
    if (!createDevice()) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImFont* segoe = io.Fonts->AddFontFromFileTTF(
        "C:/Windows/Fonts/segoeui.ttf",
        18.0f
    );
    // optional: make it default
    if (segoe) io.FontDefault = segoe;

    ImGui_ImplWin32_Init(m_hwnd);
    ImGui_ImplDX11_Init(m_device, m_context);

    g_topmostStop = false;
    std::thread(topmostThread, m_hwnd).detach();

    return true;
}

void Overlay::shutdown() {
    g_topmostStop = true;
    Sleep(50);

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    cleanupDevice();
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    UnregisterClassW(m_wc.lpszClassName, m_wc.hInstance);
}

bool Overlay::createWindow(int width, int height) {
    m_wc = {};
    m_wc.cbSize = sizeof(m_wc);
    m_wc.style = CS_HREDRAW | CS_VREDRAW;
    m_wc.lpfnWndProc = wndProc;
    m_wc.hInstance = GetModuleHandle(nullptr);
    m_wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    m_wc.lpszClassName = L"SoraRBXESP_Overlay";

    if (!RegisterClassExW(&m_wc)) return false;

    m_hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
        m_wc.lpszClassName,
        L"Sora RBX ESP",
        WS_POPUP,
        0, 0, width, height,
        nullptr, nullptr, m_wc.hInstance, this
    );
    if (!m_hwnd) return false;

    SetLayeredWindowAttributes(m_hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
    return true;
}

bool Overlay::createDevice() {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = m_width;
    sd.BufferDesc.Height = m_height;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate = { 60, 1 };
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    UINT flags = 0;
    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        &fl, 1, D3D11_SDK_VERSION, &sd,
        &m_swapChain, &m_device, nullptr, &m_context
    );
    if (FAILED(hr)) return false;

    ID3D11Texture2D* backBuffer = nullptr;
    m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
    if (backBuffer) {
        m_device->CreateRenderTargetView(backBuffer, nullptr, &m_rtv);
        backBuffer->Release();
    }
    if (m_rtv) {
        m_context->OMSetRenderTargets(1, &m_rtv, nullptr);
    }
    return m_rtv != nullptr;
}

void Overlay::cleanupDevice() {
    if (m_rtv) { m_rtv->Release(); m_rtv = nullptr; }
    if (m_swapChain) { m_swapChain->Release(); m_swapChain = nullptr; }
    if (m_context) { m_context->Release(); m_context = nullptr; }
    if (m_device) { m_device->Release(); m_device = nullptr; }
}

LRESULT Overlay::wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return true;

    Overlay* self = reinterpret_cast<Overlay*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(
                reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams));
            break;
        case WM_DESTROY:
            if (self) self->m_running = false;
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (self && wp != SIZE_MINIMIZED && self->m_rtv) {
                self->m_rtv->Release();
                self->m_rtv = nullptr;
                self->m_swapChain->ResizeBuffers(0, LOWORD(lp), HIWORD(lp),
                    DXGI_FORMAT_UNKNOWN, DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH);
                ID3D11Texture2D* bb = nullptr;
                self->m_swapChain->GetBuffer(0, IID_PPV_ARGS(&bb));
                if (bb) {
                    self->m_device->CreateRenderTargetView(bb, nullptr, &self->m_rtv);
                    bb->Release();
                }
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void Overlay::beginFrame() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        if (msg.message == WM_QUIT) m_running = false;
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Overlay::endFrame(bool menuVisible) {
    ImGui::Render();
    // Allow clicks when menu is visible; click-through when menu is hidden
    if (m_hwnd) {
        LONG_PTR ex = GetWindowLongPtrW(m_hwnd, GWL_EXSTYLE);
        bool shouldTransparent = !menuVisible;
        bool isTransparent = (ex & WS_EX_TRANSPARENT) != 0;
        if (shouldTransparent && !isTransparent) {
            SetWindowLongPtrW(m_hwnd, GWL_EXSTYLE, ex | WS_EX_TRANSPARENT);
        } else if (!shouldTransparent && isTransparent) {
            SetWindowLongPtrW(m_hwnd, GWL_EXSTYLE, ex & ~WS_EX_TRANSPARENT);
        }
    }
    const float clear[4] = { 0, 0, 0, 1 };
    m_context->OMSetRenderTargets(1, &m_rtv, nullptr);
    m_context->ClearRenderTargetView(m_rtv, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    m_swapChain->Present(1, 0);
}

void Overlay::setPosition(int x, int y) {
    if (m_hwnd)
        SetWindowPos(m_hwnd, HWND_TOPMOST, x, y, m_width, m_height, SWP_NOACTIVATE);
}

void Overlay::resize(int width, int height) {
    m_width = width;
    m_height = height;
    if (m_hwnd)
        SetWindowPos(m_hwnd, 0, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Overlay::bringToTop() {
    if (m_hwnd)
        SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

bool Overlay::worldToScreen(const float mat[4][4], int vpw, int vph,
                            float x, float y, float z, float* outX, float* outY) {
    float w = mat[0][3]*x + mat[1][3]*y + mat[2][3]*z + mat[3][3];
    if (w < 0.01f) return false;
    float clipX = mat[0][0]*x + mat[1][0]*y + mat[2][0]*z + mat[3][0];
    float clipY = mat[0][1]*x + mat[1][1]*y + mat[2][1]*z + mat[3][1];
    *outX = (clipX / w + 1.0f) * 0.5f * vpw;
    *outY = (1.0f - clipY / w) * 0.5f * vph;
    return true;
}

void Overlay::drawMenu(bool* espEnabled) {
    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(250, 120), ImGuiCond_FirstUseEver);
    ImGui::Begin("Sora RBX ESP", nullptr, ImGuiWindowFlags_NoCollapse);

    ImGui::Checkbox("Enable ESP", espEnabled);
    ImGui::Separator();
    ImGui::TextWrapped("Test.");
    ImGui::Text("Insert to toggle menu");

    ImGui::End();
}

void Overlay::drawESP(const Game& game, bool enabled) {
    if (!enabled) return;

    ImFont* font = ImGui::GetFont();
    float nameSize = 18.0f;   // bigger name
    float hpSize   = 18.0f;   // bigger HP


    
    float mat[4][4];
    int vpw, vph;
    if (!game.getViewMatrix(mat) || !game.getViewportSize(&vpw, &vph)) return;

    // Scale factor: overlay is 1920x1080, but game viewport might be different
    float scaleX = static_cast<float>(m_width) / static_cast<float>(vpw);
    float scaleY = static_cast<float>(m_height) / static_cast<float>(vph);

    auto players = game.getPlayerList();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    // Debug: print player info every ~1 second
    static int debugFrame = 0;
    debugFrame++;

    // 3D bounding box: feet to head, ~1 stud wide in X and Z
    const float halfW = 0.5f;
    const float height = 3.5f;
    int drawnCount = 0;
    std::vector<std::pair<std::string, std::string>> debugStatus;
    for (const auto& p : players) {
        const char* skipReason = nullptr;
        if (p.isLocal) skipReason = "local";
        else if (!p.hasPos) skipReason = "no pos";

        float x = p.pos[0], y = p.pos[1], z = p.pos[2];
        float corners[8][3] = {
            { x - halfW, y,         z - halfW }, { x + halfW, y,         z - halfW },
            { x - halfW, y,         z + halfW }, { x + halfW, y,         z + halfW },
            { x - halfW, y + height, z - halfW }, { x + halfW, y + height, z - halfW },
            { x - halfW, y + height, z + halfW }, { x + halfW, y + height, z + halfW },
        };

        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        int validCount = 0;
        if (!skipReason) {
            for (int i = 0; i < 8; i++) {
                float sx, sy;
                if (!worldToScreen(mat, vpw, vph, corners[i][0], corners[i][1], corners[i][2], &sx, &sy))
                    continue;
                sx *= scaleX;
                sy *= scaleY;
                if (sx < minX) minX = sx;
                if (sx > maxX) maxX = sx;
                if (sy < minY) minY = sy;
                if (sy > maxY) maxY = sy;
                validCount++;
            }
            if (validCount < 2) skipReason = "behind camera";
        }
        if (skipReason) {
            debugStatus.push_back({p.name, std::string("SKIP: ") + skipReason});
            continue;
        }
        debugStatus.push_back({p.name, "DREW"});
        drawnCount++;

        float left = minX - 4;
        float right = maxX + 4;
        float top = minY - 4;
        float bottom = maxY + 4;
        if (right - left < 20) { float cx = (left + right) * 0.5f; left = cx - 10; right = cx + 10; }
        if (bottom - top < 24) { float cy = (top + bottom) * 0.5f; top = cy - 12; bottom = cy + 12; }

        ImU32 colBox = IM_COL32(0, 255, 0, 255);
        ImU32 colText = IM_COL32(255, 255, 255, 255);
        dl->AddRect(ImVec2(left, top), ImVec2(right, bottom), colBox, 0, 0, 2.0f);

        std::string name = p.name.length() > 20 ? p.name.substr(0, 20) + "..." : p.name;
        // Shadow
        // dl->AddText(font, nameSize, ImVec2(left + 1, top - 15), IM_COL32(0, 0, 0, 200), name.c_str());
        // Main text
        dl->AddText(font, nameSize, ImVec2(left, top - 16), IM_COL32(255, 255, 255, 255), name.c_str());

        if (p.maxHealth > 0) {
            char hp[32];
            snprintf(hp, sizeof(hp), "%.0f/%.0f", p.health, p.maxHealth);
        
            // Shadow
            // dl->AddText(font, hpSize, ImVec2(left + 1, bottom + 3), IM_COL32(0, 0, 0, 200), hp);
            // Main HP text
            dl->AddText(font, hpSize, ImVec2(left, bottom + 2), IM_COL32(255, 0, 100, 255), hp);
        }
    }

    if (debugFrame >= 60) {
        debugFrame = 0;
        // printf("\x1B[H");
        printf("\n[ESP] Players: %zu | Drew: %d\n", players.size(), drawnCount);
        for (size_t i = 0; i < players.size(); i++) {
            const auto& p = players[i];
            const char* status = "?";
            for (const auto& s : debugStatus) {
                if (s.first == p.name) { status = s.second.c_str(); break; }
            }
            printf("  [%zu] %s | isLocal=%d hasPos=%d | pos=(%.1f,%.1f,%.1f) hp=%.0f/%.0f | %s\n",
                i, p.name.c_str(), (int)p.isLocal, (int)p.hasPos,
                p.pos[0], p.pos[1], p.pos[2], p.health, p.maxHealth, status);
        }
        fflush(stdout);
    }
}
