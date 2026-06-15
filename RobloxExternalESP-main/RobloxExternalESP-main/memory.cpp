#include "memory.h"
#include <TlHelp32.h>
#include <Psapi.h>
#include <cstring>

#pragma comment(lib, "psapi.lib")

Memory::~Memory() {
    close();
}

void Memory::close() {
    if (m_handle) {
        CloseHandle(m_handle);
        m_handle = nullptr;
    }
    m_pid = 0;
    m_base = 0;
}

bool Memory::attach(const char* processName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            char exeFile[MAX_PATH]{};
            WideCharToMultiByte(CP_UTF8, 0, pe.szExeFile, -1, exeFile, sizeof(exeFile), nullptr, nullptr);
            if (_stricmp(exeFile, processName) == 0) {
                m_pid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    if (!m_pid) return false;

    m_handle = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, m_pid);
    if (!m_handle) return false;

    m_base = findModuleBase(processName);
    return m_base != 0;
}

uint64_t Memory::findModuleBase(const char* moduleName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_pid);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    uint64_t base = 0;
    if (Module32FirstW(snap, &me)) {
        do {
            char modName[MAX_PATH]{};
            WideCharToMultiByte(CP_UTF8, 0, me.szModule, -1, modName, sizeof(modName), nullptr, nullptr);
            if (_stricmp(modName, moduleName) == 0) {
                base = reinterpret_cast<uint64_t>(me.modBaseAddr);
                break;
            }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return base;
}

bool Memory::readBytes(uint64_t address, void* buf, size_t size) {
    if (!address || address < 0x10000 || !buf) return false;
    return ReadProcessMemory(m_handle, reinterpret_cast<LPCVOID>(address), buf, size, nullptr) != 0;
}

uint64_t Memory::readPointer(uint64_t address) {
    return read<uint64_t>(address);
}

float Memory::readFloat(uint64_t address) {
    return read<float>(address);
}

int32_t Memory::readInt32(uint64_t address) {
    return read<int32_t>(address);
}

bool Memory::readVector3(uint64_t address, float* x, float* y, float* z) {
    if (!x || !y || !z) return false;
    float data[3];
    if (!readBytes(address, data, 12)) return false;
    *x = data[0]; *y = data[1]; *z = data[2];
    return true;
}

std::string Memory::readRobloxString(uint64_t address, int maxLen) {
    if (!address || address < 0x10000) return "";
    int32_t len = readInt32(address + 0x10);
    if (len <= 0 || len > maxLen) return "";
    uint64_t dataAddr = (len >= 16) ? readPointer(address) : address;
    if (!dataAddr) return "";
    std::string out(len + 1, '\0');
    if (!readBytes(dataAddr, out.data(), len + 1)) return "";
    out.resize(len);
    return out;
}

std::string Memory::readWideString(uint64_t address, int maxLen) {
    if (!address) return "";
    std::vector<wchar_t> buf(maxLen + 1, 0);
    if (!readBytes(address, buf.data(), (maxLen + 1) * sizeof(wchar_t))) return "";
    size_t len = 0;
    while (len < static_cast<size_t>(maxLen) && buf[len]) ++len;
    if (len == 0) return "";
    int outLen = WideCharToMultiByte(CP_UTF8, 0, buf.data(), static_cast<int>(len), nullptr, 0, nullptr, nullptr);
    if (outLen <= 0) return "";
    std::string out(outLen, '\0');
    WideCharToMultiByte(CP_UTF8, 0, buf.data(), static_cast<int>(len), out.data(), outLen, nullptr, nullptr);
    return out;
}
