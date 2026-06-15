#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

extern "C" void Luck_ReadVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, ULONG NumberOfBytesToRead, PULONG NumberOfBytesRead);
extern "C" void Luck_WriteVirtualMemory(HANDLE ProcessHandle, PVOID BaseAddress, PVOID Buffer, ULONG NumberOfBytesToWrite, PULONG NumberOfBytesWritten);

namespace memory {
    inline HANDLE process_handle = nullptr;

    template <typename T>
    inline T read(uint64_t address) {
        T buffer{};
        if (!process_handle || address == 0) return buffer;
        Luck_ReadVirtualMemory(process_handle, reinterpret_cast<void*>(address), &buffer, static_cast<ULONG>(sizeof(T)), nullptr);
        return buffer;
    }

    template <typename T>
    inline void write(uint64_t address, T value) {
        if (!process_handle || address == 0) return;
        Luck_WriteVirtualMemory(process_handle, reinterpret_cast<void*>(address), &value, static_cast<ULONG>(sizeof(T)), nullptr);
    }

    inline std::string read_string(uint64_t address) {
        if (!address) return "Unknown";
        int32_t length = read<int32_t>(address + 0x10);
        
        if (length <= 0 || length > 255) return "Unknown";

        uint64_t str_addr = (length >= 16) ? read<uint64_t>(address) : address;

        char buffer[256] = {};
        Luck_ReadVirtualMemory(process_handle, reinterpret_cast<void*>(str_addr), buffer, static_cast<ULONG>(length), nullptr);
        buffer[length] = '\0';

        // Use strlen to get actual string length (strips trailing garbage)
        size_t real_len = strnlen(buffer, length);
        
        // Also trim trailing whitespace
        while (real_len > 0 && (buffer[real_len - 1] == ' ' || buffer[real_len - 1] == '\0')) {
            real_len--;
        }
        
        if (real_len == 0) return "Unknown";
        return std::string(buffer, real_len);
    }
}
