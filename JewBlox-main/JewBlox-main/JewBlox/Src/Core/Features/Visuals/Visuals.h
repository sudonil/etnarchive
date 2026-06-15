#pragma once
#include "../../../Game/W2S/W2S.h"
#include "../../../Core/Cache/Cache.h"
#include "../../../Core/Vars/Vars.h"
#include "../../../Render/ImGui/imgui.h"
#include <string>
#include <algorithm>
#include <cmath>

namespace Visuals {

    inline void DrawOutlinedText(ImDrawList* drawList, const ImVec2& pos, const std::string& text, ImU32 textColor) {
        drawList->AddText(pos, textColor, text.c_str());
    }

    inline void RenderESP(ImDrawList* drawList, const RBX::Mat4& viewMatrix) 
    {
        if(!Vars::ESP::enabled) return;

        std::lock_guard<std::mutex> lock(PlayerCache::playerMutex);
        
        int totalPlayers = 0;
        int validPlayers = 0;
        int hasCharacter = 0;
        int inRange = 0;
        int hasRootPart = 0;
        int rendered = 0;
        
        for(auto& plr : PlayerCache::players){
            totalPlayers++;
            
            if(!plr.isValid) continue;
            validPlayers++;
            
            if(plr.characterAddr == 0) continue;
            hasCharacter++;
            
            if(plr.distance > Vars::ESP::renderDistance) {
                continue;
            }
            inRange++;
            
            
            auto character = RBX::RbxInstance(plr.characterAddr);
            auto rootPart = character.FindChild("HumanoidRootPart");
            if(rootPart.Addr == 0) continue;
            hasRootPart++;

            RBX::Vec3 boundPoints[200];
            int boundPointCount = 0;

            std::vector<std::string> partNames = {
                "Head", "Torso", "UpperTorso", "LowerTorso", 
                "LeftUpperArm", "LeftLowerArm", "LeftHand",
                "RightUpperArm", "RightLowerArm", "RightHand",
                "LeftUpperLeg", "LeftLowerLeg", "LeftFoot",
                "RightUpperLeg", "RightLowerLeg", "RightFoot",
                "HumanoidRootPart"
            };

            for (const auto& partName : partNames) {
                auto part = character.FindChild(partName);
                if (part.Addr != 0 && boundPointCount < 190) {
                    auto partPos = part.GetPos();
                    
                    float sizeX = 1.0f, sizeY = 1.0f, sizeZ = 1.0f;
                    
                    if (partName == "Head") {
                        sizeX = sizeY = sizeZ = 1.0f;
                    } else if (partName.find("Torso") != std::string::npos) {
                        sizeX = 2.0f; sizeY = 2.0f; sizeZ = 1.0f;
                    } else if (partName.find("Arm") != std::string::npos || partName.find("Leg") != std::string::npos) {
                        sizeX = 1.0f; sizeY = 2.0f; sizeZ = 1.0f;
                    } else if (partName.find("Hand") != std::string::npos || partName.find("Foot") != std::string::npos) {
                        sizeX = sizeY = sizeZ = 1.0f;
                    } else if (partName == "HumanoidRootPart") {
                        sizeX = sizeY = sizeZ = 1.0f;
                    }

                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X - sizeX*0.5f, partPos.Y - sizeY*0.5f, partPos.Z - sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X + sizeX*0.5f, partPos.Y - sizeY*0.5f, partPos.Z - sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X - sizeX*0.5f, partPos.Y + sizeY*0.5f, partPos.Z - sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X + sizeX*0.5f, partPos.Y + sizeY*0.5f, partPos.Z - sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X - sizeX*0.5f, partPos.Y - sizeY*0.5f, partPos.Z + sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X + sizeX*0.5f, partPos.Y - sizeY*0.5f, partPos.Z + sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X - sizeX*0.5f, partPos.Y + sizeY*0.5f, partPos.Z + sizeZ*0.5f };
                    if (boundPointCount < 192) boundPoints[boundPointCount++] = { partPos.X + sizeX*0.5f, partPos.Y + sizeY*0.5f, partPos.Z + sizeZ*0.5f };
                }
            }

            float minX = 999999.0f, minY = 999999.0f;
            float maxX = -999999.0f, maxY = -999999.0f;
            int validPoints = 0;

            for (int i = 0; i < boundPointCount; i++) {
                RBX::Vec2 screenPos = W2S::WorldToScreen(boundPoints[i], viewMatrix);
                if (screenPos.X > -10000.0f && screenPos.X < 10000.0f && 
                    screenPos.Y > -10000.0f && screenPos.Y < 10000.0f) {
                    minX = min(minX, screenPos.X);
                    minY = min(minY, screenPos.Y);
                    maxX = max(maxX, screenPos.X);
                    maxY = max(maxY, screenPos.Y);
                    validPoints++;
                }
            }

            if (validPoints < 4) {
                static int debugFrame = 0;
                if (debugFrame % 60 == 0) {
                    std::cout << "Player " << plr.name << " bounding box failed: " << validPoints << "/" << boundPointCount << " valid points" << std::endl;

                    for (int i = 0; i < min(5, boundPointCount); i++) {
                        RBX::Vec2 samplePos = W2S::WorldToScreen(boundPoints[i], viewMatrix);
                        std::cout << "  Point " << i << ": (" << samplePos.X << ", " << samplePos.Y << ")" << std::endl;
                    }
                }
                continue;
            }

            if (Vars::ESP::boxes) {
                drawList->AddRect(
                    ImVec2(minX, minY),
                    ImVec2(maxX, maxY),
                    IM_COL32(255, 0, 128, 255),
                    0.0f, 0, 2.0f
                );
                rendered++;
            }
        }
        
        static int debugFrame = 0;
        if (debugFrame % 60 == 0) {
            std::cout << "Total: " << totalPlayers 
                      << " | Valid: " << validPlayers 
                      << " | HasChar: " << hasCharacter 
                      << " | InRange: " << inRange 
                      << " | HasRoot: " << hasRootPart 
                      << " | Rendered: " << rendered << std::endl;
        }
        debugFrame++;
    }
}
