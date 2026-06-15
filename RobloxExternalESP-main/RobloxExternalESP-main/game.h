#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "memory.h"
#include "offsets.hpp"

struct PlayerInfo {
    uint64_t address = 0;
    std::string name;
    float pos[3] = {0, 0, 0};
    bool hasPos = false;
    float health = 0;
    float maxHealth = 0;
    bool isLocal = false;
};

class Game {
public:
    explicit Game(Memory* mem) : m_mem(mem) {}

    uint64_t getVisualEngine() const;
    uint64_t getDataModel() const;
    uint64_t getWorkspace() const;
    uint64_t getPlayers() const;
    uint64_t getLocalPlayer() const;
    uint64_t getCamera() const;

    bool getViewMatrix(float mat[4][4]) const;
    bool getViewportSize(int* w, int* h) const;

    std::vector<PlayerInfo> getPlayerList() const;

private:
    uint64_t iterChild(uint64_t parent, int index) const;
    std::string getInstanceName(uint64_t address) const;
    std::string getInstanceClassName(uint64_t address) const;
    uint64_t findFirstChildByClass(uint64_t parent, const char* targetClass) const;
    uint64_t findFirstChildByName(uint64_t parent, const char* targetName) const;
    bool getCharacterPosition(uint64_t character, float* x, float* y, float* z) const;
    uint64_t getCharacterHumanoid(uint64_t character) const;

    Memory* m_mem = nullptr;
};
