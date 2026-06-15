#include "memory.h"
#include "game.h"
#include "overlay.h"
#include <windows.h>
#include <cstdio>
#include <Psapi.h>

struct FindWindowCtx {
    DWORD pid;
    HWND result = nullptr;
};

static BOOL CALLBACK enumWindowProc(HWND hwnd, LPARAM lp) {
    auto* ctx = reinterpret_cast<FindWindowCtx*>(lp);
    DWORD wp;
    GetWindowThreadProcessId(hwnd, &wp);
    if (wp == ctx->pid && IsWindowVisible(hwnd)) {
        RECT r;
        if (GetClientRect(hwnd, &r) && (r.right - r.left) > 100 && (r.bottom - r.top) > 100) {
            ctx->result = hwnd;
            return FALSE;
        }
    }
    return TRUE;
}

static HWND findGameWindow(DWORD pid) {
    FindWindowCtx ctx;
    ctx.pid = pid;
    EnumWindows(enumWindowProc, reinterpret_cast<LPARAM>(&ctx));
    return ctx.result;
}

static bool getClientRectScreen(HWND hwnd, int* x, int* y, int* w, int* h) {
    RECT r;
    if (!GetClientRect(hwnd, &r)) return false;
    POINT pt = { r.left, r.top };
    ClientToScreen(hwnd, &pt);
    *x = pt.x; *y = pt.y;
    *w = r.right - r.left; *h = r.bottom - r.top;
    return true;
}

int main() {
    printf("Sora RBX ESP (C++ / ImGui)\n");
    printf("Run as Administrator. Roblox must be running.\n");
    printf("Insert = toggle menu\n\n");

    Memory mem;
    if (!mem.attach("RobloxPlayerBeta.exe")) {
        printf("Failed to attach to Roblox. Is it running? Run as Admin?\n");
        getchar();
        return 1;
    }

    Game game(&mem);
    int vpw = 0, vph = 0;
    if (!game.getViewportSize(&vpw, &vph) || vpw < 100) {
        printf("Could not read viewport. Join a game first.\n");
        getchar();
        return 1;
    }

    const int OVERLAY_W = 1920;
    const int OVERLAY_H = 1080;

    Overlay overlay;
    if (!overlay.init(OVERLAY_W, OVERLAY_H)) {
        printf("Failed to create overlay.\n");
        getchar();
        return 1;
    }

    HWND gameHwnd = findGameWindow(mem.getPid());
    int gameX = 0, gameY = 0;
    if (gameHwnd) {
        int gw, gh;
        getClientRectScreen(gameHwnd, &gameX, &gameY, &gw, &gh);
    }
    overlay.setPosition(gameX, gameY);

    bool espEnabled = true;
    bool menuVisible = true;

    while (overlay.isRunning()) {
        overlay.beginFrame();
        if (!overlay.isRunning()) break;

        if (GetAsyncKeyState(VK_INSERT) & 1)
            menuVisible = !menuVisible;

        // Update overlay position if game window moved
        if (gameHwnd && IsWindow(gameHwnd)) {
            int nx, ny, nw, nh;
            if (getClientRectScreen(gameHwnd, &nx, &ny, &nw, &nh)) {
                overlay.setPosition(nx, ny);
            }
        } else {
            gameHwnd = findGameWindow(mem.getPid());
            if (gameHwnd) {
                int nx, ny, nw, nh;
                getClientRectScreen(gameHwnd, &nx, &ny, &nw, &nh);
                overlay.setPosition(nx, ny);
            }
        }

        int cvpw, cvph;
        if (game.getViewportSize(&cvpw, &cvph)) {
            overlay.drawESP(game, espEnabled);
        }

        if (menuVisible) {
            overlay.drawMenu(&espEnabled);
        }

        overlay.endFrame(menuVisible);
        Sleep(1);
    }

    overlay.shutdown();
    printf("Exiting.\n");
    return 0;
}
