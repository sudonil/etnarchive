#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <windows.h>

class Memory {
public:
    Memory() = default;
    ~Memory();

    bool attach(const char* processName);
    void close();

    uint64_t getBase() const { return m_base; }
    uint32_t getPid() const { return m_pid; }
    HANDLE getHandle() const { return m_handle; }

    template<typename T>
    T read(uint64_t address) {
        T buf{};
        if (!address || address < 0x10000) return buf;
        ReadProcessMemory(m_handle, reinterpret_cast<LPCVOID>(address), &buf, sizeof(T), nullptr);
        return buf;
    }

    bool readBytes(uint64_t address, void* buf, size_t size);
    uint64_t readPointer(uint64_t address);
    float readFloat(uint64_t address);
    int32_t readInt32(uint64_t address);
    bool readVector3(uint64_t address, float* x, float* y, float* z);

    std::string readRobloxString(uint64_t address, int maxLen = 255);
    std::string readWideString(uint64_t address, int maxLen = 64);

private:
    uint64_t findModuleBase(const char* moduleName);

    uint32_t m_pid = 0;
    uint64_t m_base = 0;
    HANDLE m_handle = nullptr;
};
