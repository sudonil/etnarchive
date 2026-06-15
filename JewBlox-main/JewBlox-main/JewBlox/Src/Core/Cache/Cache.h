#pragma once
#include "../../Game/SDK/SDK.h"
#include "../Globals/Globals.h"
#include <vector>
#include <string>
#include <unordered_map>
#include <mutex>

namespace PlayerCache {

    struct CachedPlayer {
        uintptr_t playerAddr;
        uintptr_t characterAddr;
        uintptr_t humanoidAddr;
        uintptr_t rootPartAddr;

        std::string name;
        RBX::Vec3 position;
        int health;
        int maxHealth;
        float distance;

        bool isValid;
    };

    inline std::vector<CachedPlayer> players;
    inline RBX::Vec3 localPlayerPos;
    inline std::mutex playerMutex;

    inline void UpdatePlayers() {
        std::lock_guard<std::mutex> lock(playerMutex);
        auto playerList = Globals::players.GetChildList();

        static int debugCount = 0;
        if (debugCount % 60 == 0) {
            std::cout << "[CACHE] Found " << playerList.size() << " players in player list" << std::endl;
            std::cout << "[CACHE] Local pos: (" << localPlayerPos.X << ", " << localPlayerPos.Y << ", " << localPlayerPos.Z << ")" << std::endl;
        }
        debugCount++;

        auto localChar = Globals::workspace.FindChild(Globals::localPlayer.GetName());
        if (localChar.Addr == 0) {
            localChar = RBX::RbxInstance(Coms->ReadMemory<uintptr_t>(Globals::localPlayer.Addr + Offsets::Player::ModelInstance));
            if (localChar.Addr == 0) return;
        }

        auto localRoot = localChar.FindChild("HumanoidRootPart");
        if (localRoot.Addr == 0) return;
        
        localPlayerPos = localRoot.GetPos();

        for(auto& cached : players){
            cached.isValid = false;
        }

        for(auto& plr : playerList){
            if(plr.Addr == Globals::localPlayer.Addr) continue;

            CachedPlayer* existingPlayer = nullptr;
            for(auto& cached : players){
                if(cached.playerAddr == plr.Addr){
                    existingPlayer = &cached;
                    break;
                }
            }

            if(existingPlayer == nullptr){
                CachedPlayer newPlayer;
                newPlayer.playerAddr = plr.Addr;
                newPlayer.name = plr.GetName();
                players.push_back(newPlayer);
                existingPlayer = &players.back();
            }

            auto character = Globals::workspace.FindChild(plr.GetName());
            if(character.Addr == 0) {
                character = RBX::RbxInstance(Coms->ReadMemory<uintptr_t>(plr.Addr + Offsets::Player::ModelInstance));
            }
            
            existingPlayer->characterAddr = character.Addr;

            if(character.Addr != 0) {
                auto humanoid = character.FindChildByClass("Humanoid");
                existingPlayer->humanoidAddr = humanoid.Addr;

                auto rootPart = character.FindChild("HumanoidRootPart");
                existingPlayer->rootPartAddr = rootPart.Addr;

                if (rootPart.Addr != 0) {
                    existingPlayer->position = rootPart.GetPos();
                    existingPlayer->distance = rootPart.CalcDistance(localPlayerPos);
                }

                if (humanoid.Addr != 0) {
                    existingPlayer->health = Coms->ReadMemory<int>(humanoid.Addr + Offsets::Humanoid::Health);
                    existingPlayer->maxHealth = Coms->ReadMemory<int>(humanoid.Addr + Offsets::Humanoid::MaxHealth);
                }
            }

            existingPlayer->isValid = true;
        }

        players.erase(
            std::remove_if(players.begin(), players.end(),
                [](const CachedPlayer& p) { return !p.isValid; }),
            players.end()
        );





    }
}
