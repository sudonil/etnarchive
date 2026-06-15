#include "game.h"
#include <cstring>
#include <algorithm>
#include <cctype>

uint64_t Game::getVisualEngine() const {
    uint64_t addr = m_mem->getBase() + Offsets::VisualEngine::Pointer;
    return m_mem->readPointer(addr);
}

uint64_t Game::getDataModel() const {
    uint64_t ve = getVisualEngine();
    if (!ve) return 0;
    uint64_t fakeDm = m_mem->readPointer(ve + Offsets::VisualEngine::FakeDataModel);
    if (!fakeDm) return 0;
    return m_mem->readPointer(fakeDm + Offsets::FakeDataModel::RealDataModel);
}

uint64_t Game::getWorkspace() const {
    uint64_t dm = getDataModel();
    if (!dm) return 0;
    return m_mem->readPointer(dm + Offsets::DataModel::Workspace);
}

uint64_t Game::getPlayers() const {
    uint64_t dm = getDataModel();
    if (!dm) return 0;
    uint64_t p = findFirstChildByClass(dm, "Players");
    if (p) return p;
    return findFirstChildByName(dm, "Players");
}

uint64_t Game::getLocalPlayer() const {
    uint64_t players = getPlayers();
    if (!players) return 0;
    return m_mem->readPointer(players + Offsets::Players::LocalPlayer);
}

uint64_t Game::getCamera() const {
    uint64_t ws = getWorkspace();
    if (!ws) return 0;
    return m_mem->readPointer(ws + Offsets::Workspace::CurrentCamera);
}

uint64_t Game::iterChild(uint64_t parent, int index) const {
    uint64_t container = m_mem->readPointer(parent + Offsets::Instance::ChildrenStart);
    if (!container || container < 0x10000) return 0;
    uint64_t begin = m_mem->readPointer(container);
    uint64_t end = m_mem->readPointer(container + Offsets::Instance::ChildrenEnd);
    if (!begin || !end) return 0;
    uint64_t slot = begin + static_cast<uint64_t>(index) * 8;
    if (slot >= end || index >= 128) return 0;
    uint64_t child = m_mem->readPointer(slot);
    return (child && child >= 0x10000) ? child : 0;
}

std::string Game::getInstanceName(uint64_t address) const {
    uint64_t ptr = m_mem->readPointer(address + Offsets::Instance::Name);
    if (!ptr) return "";
    std::string s = m_mem->readRobloxString(ptr);
    if (!s.empty()) return s;
    return m_mem->readWideString(ptr);
}

std::string Game::getInstanceClassName(uint64_t address) const {
    uint64_t desc = m_mem->readPointer(address + Offsets::Instance::ClassDescriptor);
    if (!desc) return "";
    uint64_t cnPtr = m_mem->readPointer(desc + Offsets::Instance::ClassName);
    if (!cnPtr) return "";
    std::string s = m_mem->readRobloxString(cnPtr);
    if (!s.empty()) return s;
    return m_mem->readWideString(cnPtr);
}

static void strLower(std::string& s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

uint64_t Game::findFirstChildByClass(uint64_t parent, const char* targetClass) const {
    std::string target(targetClass);
    strLower(target);
    for (int i = 0; i < 128; ++i) {
        uint64_t child = iterChild(parent, i);
        if (!child) break;
        std::string cls = getInstanceClassName(child);
        strLower(cls);
        if (cls == target) return child;
    }
    return 0;
}

uint64_t Game::findFirstChildByName(uint64_t parent, const char* targetName) const {
    std::string target(targetName);
    strLower(target);
    for (int i = 0; i < 128; ++i) {
        uint64_t child = iterChild(parent, i);
        if (!child) break;
        std::string name = getInstanceName(child);
        strLower(name);
        if (name == target) return child;
    }
    return 0;
}

bool Game::getCharacterPosition(uint64_t character, float* x, float* y, float* z) const {
    if (!character || !x || !y || !z) return false;
    for (int i = 0; i < 32; ++i) {
        uint64_t child = iterChild(character, i);
        if (!child) break;
        uint64_t prim = m_mem->readPointer(child + Offsets::BasePart::Primitive);
        if (prim && m_mem->readVector3(prim + Offsets::Primitive::Position, x, y, z))
            return true;
    }
    return false;
}

uint64_t Game::getCharacterHumanoid(uint64_t character) const {
    if (!character) return 0;
    uint64_t h = findFirstChildByClass(character, "Humanoid");
    if (h) return h;
    for (int i = 0; i < 32; ++i) {
        uint64_t child = iterChild(character, i);
        if (!child) break;
        float hp = m_mem->readFloat(child + Offsets::Humanoid::Health);
        if (hp >= 0 && hp <= 1e6f) {
            float mh = m_mem->readFloat(child + Offsets::Humanoid::MaxHealth);
            if (mh > 0) return child;
        }
    }
    return 0;
}

bool Game::getViewMatrix(float mat[4][4]) const {
    uint64_t ve = getVisualEngine();
    if (!ve) return false;
    float raw[16];
    if (!m_mem->readBytes(ve + Offsets::VisualEngine::ViewMatrix, raw, 16 * 4)) return false;
    // Matrix is stored column-major in memory, transpose to row-major
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            mat[i][j] = raw[j * 4 + i];
        }
    }
    return true;
}

bool Game::getViewportSize(int* w, int* h) const {
    uint64_t cam = getCamera();
    if (!cam || !w || !h) return false;
    float data[2];
    if (!m_mem->readBytes(cam + Offsets::Camera::ViewportSize, data, 8)) return false;
    *w = static_cast<int>(data[0]);
    *h = static_cast<int>(data[1]);
    return *w > 0 && *h > 0;
}

std::vector<PlayerInfo> Game::getPlayerList() const {
    std::vector<PlayerInfo> out;
    uint64_t players = getPlayers();
    uint64_t local = getLocalPlayer();
    if (!players) return out;

    for (int i = 0; i < 64; ++i) {
        uint64_t child = iterChild(players, i);
        if (!child) break;

        std::string cls = getInstanceClassName(child);
        strLower(cls);
        if (cls != "player") continue;

        PlayerInfo pinfo;
        pinfo.address = child;
        pinfo.isLocal = (child == local);

        pinfo.name = getInstanceName(child);
        if (pinfo.name.empty()) {
            uint64_t dn = m_mem->readPointer(child + Offsets::Player::DisplayName);
            pinfo.name = m_mem->readRobloxString(dn);
            if (pinfo.name.empty()) pinfo.name = m_mem->readWideString(dn);
        }
        if (pinfo.name.empty()) pinfo.name = "?";

        uint64_t chr = m_mem->readPointer(child + Offsets::Player::Character);
        pinfo.hasPos = chr && getCharacterPosition(chr, &pinfo.pos[0], &pinfo.pos[1], &pinfo.pos[2]);

        if (chr) {
            uint64_t hum = getCharacterHumanoid(chr);
            if (hum) {
                pinfo.health = m_mem->readFloat(hum + Offsets::Humanoid::Health);
                pinfo.maxHealth = m_mem->readFloat(hum + Offsets::Humanoid::MaxHealth);
            }
        }

        out.push_back(pinfo);
    }
    return out;
}
