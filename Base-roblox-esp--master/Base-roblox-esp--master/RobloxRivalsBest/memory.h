#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <vector>
#include <string>
#include <iostream>

class Memory {
private:
    HANDLE process_handle = nullptr;
    DWORD process_id = 0;
    uintptr_t module_base = 0;

public:
    Memory() = default;
    ~Memory() {
        if (process_handle) {
            CloseHandle(process_handle);
        }
    }

    bool Init(const wchar_t* process_name) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(pe);

        if (Process32FirstW(snap, &pe)) {
            do {
                if (!_wcsicmp(pe.szExeFile, process_name)) {
                    process_id = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);

        if (!process_id) return false;

        process_handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, process_id);
        if (!process_handle) return false;

        snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, process_id);
        if (snap != INVALID_HANDLE_VALUE) {
            MODULEENTRY32W me;
            me.dwSize = sizeof(me);
            if (Module32FirstW(snap, &me)) {
                module_base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
            }
            CloseHandle(snap);
        }

        return module_base != 0;
    }

    uintptr_t GetBase() const { return module_base; }

    template <typename T>
    T Read(uintptr_t address) {
        T buffer{};
        ReadProcessMemory(process_handle, reinterpret_cast<LPCVOID>(address), &buffer, sizeof(T), nullptr);
        return buffer;
    }

    template <typename T>
    void Write(uintptr_t address, const T& value) {
        WriteProcessMemory(process_handle, reinterpret_cast<LPVOID>(address), &value, sizeof(T), nullptr);
    }

    std::string ReadString(uintptr_t address) {
        int32_t len = Read<int32_t>(address + 0x10);
        uintptr_t str_addr = (len >= 16) ? Read<uintptr_t>(address) : address;

        if (len <= 0 || len > 255) return "";

        std::vector<char> buffer(len + 1, 0);
        ReadProcessMemory(process_handle, reinterpret_cast<LPCVOID>(str_addr), buffer.data(), len, nullptr);
        
        // Trim trailing whitespace/null — Roblox string length can include trailing garbage
        std::string result(buffer.data());
        while (!result.empty() && (result.back() == ' ' || result.back() == '\0' || result.back() == '\t' || result.back() == '\n'))
            result.pop_back();
        return result;
    }
};

inline Memory mem;
