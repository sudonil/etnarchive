#pragma once

#include <cstdint>
#include <windows.h>
#include <d3d11.h>
#include <string>
#include "game.h"

struct PlayerInfo;

class Overlay {
public:
    Overlay() = default;
    ~Overlay();

    bool init(int width, int height);
    void shutdown();
    bool isRunning() const { return m_running; }

    void beginFrame();
    void endFrame(bool menuVisible = false);

    void setPosition(int x, int y);
    void resize(int width, int height);
    void bringToTop();

    // World to screen (column-major 4x4 matrix)
    bool worldToScreen(const float mat[4][4], int vpw, int vph,
                      float x, float y, float z, float* outX, float* outY);

    void drawMenu(bool* espEnabled);
    void drawESP(const Game& game, bool enabled);

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }

private:
    bool createWindow(int width, int height);
    bool createDevice();
    void cleanupDevice();

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HWND m_hwnd = nullptr;
    WNDCLASSEXW m_wc = {};
    int m_width = 0;
    int m_height = 0;
    bool m_running = true;

    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    IDXGISwapChain* m_swapChain = nullptr;
    ID3D11RenderTargetView* m_rtv = nullptr;
};
