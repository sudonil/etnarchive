#pragma once
#include "../../../Game/W2S/W2S.h"
#include "../../../Core/Cache/Cache.h"
#include "../../../Core/Vars/Vars.h"
#include "../../../Game/SDK/SDK.h"
#include "../../../Render/ImGui/imgui.h"
#include <windows.h>
#include <cmath>

namespace Aimbot {

    inline uintptr_t lockedPlayerAddr = 0;

    inline void MoveMouse(float x, float y) 
    {
        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        input.mi.dx = static_cast<LONG>(x);
        input.mi.dy = static_cast<LONG>(y);
        SendInput(1, &input, sizeof(INPUT));
    }



    inline float GetDistance2D(RBX::Vec2 a, RBX::Vec2 b) {
        float dx = a.X - b.X;
        float dy = a.Y - b.Y;
        return sqrtf(dx * dx + dy * dy);
    }


    inline void RunAimbot(const RBX::Mat4& viewMatrix) {
        if (!Vars::Aimbot::enabled) return;

        bool shouldAim = Vars::Aimbot::alwaysAim;
        if (!shouldAim) {
            bool keyPressed = false;
            if (Vars::Aimbot::aimbotKey == 1) keyPressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 2) keyPressed = (GetAsyncKeyState(VK_RBUTTON) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 4) keyPressed = (GetAsyncKeyState(VK_MBUTTON) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 5) keyPressed = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 6) keyPressed = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 16) keyPressed = (GetAsyncKeyState(VK_SHIFT) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 17) keyPressed = (GetAsyncKeyState(VK_CONTROL) & 0x8000);
            else if (Vars::Aimbot::aimbotKey == 18) keyPressed = (GetAsyncKeyState(VK_MENU) & 0x8000);
            else if (Vars::Aimbot::aimbotKey > 0) keyPressed = (GetAsyncKeyState(Vars::Aimbot::aimbotKey) & 0x8000);
            shouldAim = keyPressed;
        }

        if (!shouldAim) 
        {
            if (!Vars::Aimbot::stickyAim) {
                lockedPlayerAddr = 0;
            }
            return;
        }

        ImGuiIO& io = ImGui::GetIO();
        float screenW = io.DisplaySize.x;
        float screenH = io.DisplaySize.y;
        
        RBX::Vec2 aimCenter = { screenW / 2.0f, screenH / 2.0f };

        float closestDist = 999999.0f;
        uintptr_t closestPlayerAddr = 0;
        RBX::Vec2 closestTargetPos = {0, 0};

        for(auto& plr : PlayerCache::players){
            if(!plr.isValid) continue;
            if(plr.characterAddr == 0) continue;

            auto character = RBX::RbxInstance(plr.characterAddr);
            RBX::RbxInstance targetPart = RBX::RbxInstance(0);

            if (Vars::Aimbot::aimTarget == 0) {
                targetPart = character.FindChild("Head");
                if (targetPart.Addr == 0) {
                    std::cout << "Player " << plr.name << " - NO HEAD FOUND" << std::endl;
                }
            } else {
                targetPart = RBX::RbxInstance(plr.rootPartAddr);
                if (targetPart.Addr == 0) {
                    std::cout << "Player " << plr.name << " - NO ROOT PART" << std::endl;
                }
            }

            if (targetPart.Addr == 0) continue;

            RBX::Vec3 targetPos = targetPart.GetPos();
            RBX::Vec2 screenPos = W2S::WorldToScreen(targetPos, viewMatrix);

            if (screenPos.X < -9000.0f || screenPos.Y < -9000.0f) continue;
            if (screenPos.X < 0 || screenPos.Y < 0 || screenPos.X > screenW || screenPos.Y > screenH) continue;

            float dist = GetDistance2D(aimCenter, screenPos);

            if (dist < Vars::Aimbot::fovRadius && dist < closestDist) {
                closestDist = dist;
                closestTargetPos = screenPos;
                closestPlayerAddr = plr.playerAddr;
            }
        }

        if (Vars::Aimbot::stickyAim && lockedPlayerAddr != 0) {
            bool lockedPlayerValid = false;
            float lockedPlayerDist = 999999.0f;
            RBX::Vec2 lockedTargetPos = {0, 0};

            for(auto& plr : PlayerCache::players){
                if(!plr.isValid) continue;
                if(plr.playerAddr != lockedPlayerAddr) continue;

                auto character = RBX::RbxInstance(plr.characterAddr);
                RBX::RbxInstance targetPart = RBX::RbxInstance(0);

                if (Vars::Aimbot::aimTarget == 0) {
                    targetPart = character.FindChild("Head");
                } else {
                    targetPart = RBX::RbxInstance(plr.rootPartAddr);
                }

                if (targetPart.Addr == 0) break;

                RBX::Vec3 targetPos = targetPart.GetPos();
                RBX::Vec2 screenPos = W2S::WorldToScreen(targetPos, viewMatrix);

                if (screenPos.X < -9000.0f || screenPos.Y < -9000.0f) break;
                if (screenPos.X < 0 || screenPos.Y < 0 || screenPos.X > screenW || screenPos.Y > screenH) break;

                float dist = GetDistance2D(aimCenter, screenPos);
                if (dist < Vars::Aimbot::fovRadius) {
                    lockedPlayerValid = true;
                    lockedPlayerDist = dist;
                    lockedTargetPos = screenPos;
                }
                break;
            }

            if (lockedPlayerValid && lockedPlayerDist <= closestDist * 1.5f) {
                closestPlayerAddr = lockedPlayerAddr;
                closestTargetPos = lockedTargetPos;
            }
        }

        if (closestPlayerAddr != 0) {
            lockedPlayerAddr = closestPlayerAddr;
        } else {
            lockedPlayerAddr = 0;
            return;
        }

        float dx = closestTargetPos.X - aimCenter.X;
        float dy = closestTargetPos.Y - aimCenter.Y;

        float smoothFactor = 1.0f / Vars::Aimbot::smoothing;
        
        MoveMouse(dx * smoothFactor, dy * smoothFactor);
        
        Sleep(1);
    }
}
