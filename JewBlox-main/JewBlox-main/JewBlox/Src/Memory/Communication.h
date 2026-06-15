#pragma once
#include <windows.h>
#include <TlHelp32.h>
#include <Psapi.h>
#include <string>
#include <cstdint>
#include <memory>
#include <iostream>

#define PROCEXP152_DEVICE_NAME "\\\\.\\PROCEXP152"
#define PROCEXP152_IOCTL_DUPLICATE_HANDLE 0x83350014

typedef struct _DUPLICATE_HANDLE_INPUT {
    ULONG_PTR ProcessId;
    ULONG_PTR Reserved1;
    ULONG_PTR Reserved2;
    ULONG_PTR SourceHandle;
} DUPLICATE_HANDLE_INPUT, *PDUPLICATE_HANDLE_INPUT;

class ProcessCommunicator final {
private:
    HANDLE hProcess{};
    uint32_t dwProcessId{};
    uintptr_t uModuleBase{};
    
    // Kernel exploit handles
    HANDLE hDevice{};
    HANDLE hElevatedProcess{};
    bool bKernelMode{};

public:
    ProcessCommunicator() = default;
    ~ProcessCommunicator() {
        Disconnect();
    }

    bool InitializeKernelExploit() {
        hDevice = CreateFileA(PROCEXP152_DEVICE_NAME, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (hDevice == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            std::cout << "CreateFile failed for " << PROCEXP152_DEVICE_NAME << " with error: " << error << std::endl;
            switch (error) {
                case 2: std::cout << "    Error: File not found (device doesn't exist)" << std::endl; break;
                case 5: std::cout << "    Error: Access denied (insufficient privileges)" << std::endl; break;
                case 32: std::cout << "    Error: Sharing violation (device already in use)" << std::endl; break;
                case 123: std::cout << "    Error: Invalid name (device name format wrong)" << std::endl; break;
                default: std::cout << "    Error: Unknown error code" << std::endl; break;
            }
            return false;
        }
        return true;
    }

    HANDLE ElevateHandle(HANDLE hSourceHandle) {
        DUPLICATE_HANDLE_INPUT input = { };
        input.ProcessId = (ULONG_PTR)GetCurrentProcessId();
        input.Reserved1 = 0;
        input.Reserved2 = 0;
        input.SourceHandle = (ULONG_PTR)hSourceHandle;

        HANDLE hElevated = NULL;
        DWORD bytesReturned = 0;

        BOOL result = DeviceIoControl(
            hDevice,
            PROCEXP152_IOCTL_DUPLICATE_HANDLE,
            &input,
            sizeof(input),
            &hElevated,
            sizeof(hElevated),
            &bytesReturned,
            NULL
        );

        return (result && hElevated) ? hElevated : NULL;
    }
    
    ProcessCommunicator(const ProcessCommunicator&) = delete;
    ProcessCommunicator& operator=(const ProcessCommunicator&) = delete;
    

    uint32_t FindProcessByName(const std::wstring& targetName) {
        uint32_t foundPid = 0;
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE) return foundPid;
        
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(PROCESSENTRY32W);
        
        if (Process32FirstW(hSnap, &pe)) {
            do {
                if (_wcsicmp(targetName.c_str(), pe.szExeFile) == 0) {
                    foundPid = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(hSnap, &pe));
        }
        

        CloseHandle(hSnap);
        return foundPid;
    }
    
    uintptr_t FindModuleBase(const std::wstring& targetModule) {
        uintptr_t foundBase = 0;
        if (!IsConnected()) return foundBase;
        
        DWORD pid = GetProcessId(hProcess);
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (hSnap == INVALID_HANDLE_VALUE) return foundBase;

        
        MODULEENTRY32W me{};
        me.dwSize = sizeof(MODULEENTRY32W);
        
        if (Module32FirstW(hSnap, &me)) {
            do {
                if (_wcsicmp(targetModule.c_str(), me.szModule) == 0) {
                    foundBase = reinterpret_cast<uintptr_t>(me.modBaseAddr);
                    break;
                }
            } while (Module32NextW(hSnap, &me));
        }
        
        CloseHandle(hSnap);
        return foundBase;
    }
    
    bool Connect(const std::wstring& targetName) {
        auto pid = FindProcessByName(targetName);
        if (pid == 0) {
            std::cout << "Failed to find process: " << std::string(targetName.begin(), targetName.end()) << std::endl;
            return false;
        }

        if (!InitializeKernelExploit()) {
            std::cout << "Failed to initialize kernel exploit - PROCEXP152 driver not found or accessible" << std::endl;
            return false;
        }

        HANDLE hNormalTarget = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, pid);
        if (hNormalTarget == INVALID_HANDLE_VALUE || !hNormalTarget) {
            std::cout << "Failed to open target process handle" << std::endl;
            CloseHandle(hDevice);
            hDevice = INVALID_HANDLE_VALUE;
            return false;
        }

        HANDLE hElevatedTarget = ElevateHandle(hNormalTarget);
        CloseHandle(hNormalTarget);

        if (!hElevatedTarget) {
            std::cout << "Failed to elevate target process handle" << std::endl;
            CloseHandle(hDevice);
            hDevice = INVALID_HANDLE_VALUE;
            return false;
        }

        hProcess = hElevatedTarget;
        hElevatedProcess = hElevatedTarget;
        bKernelMode = true;

        dwProcessId = pid;
        uModuleBase = FindModuleBase(targetName);

        std::cout << "[+] Connected to " << std::string(targetName.begin(), targetName.end()) 
                  << " (PID: " << pid << ") using KERNEL MODE" << std::endl;
        
        return true;
    }
    
    void Disconnect() {
        if (hDevice && hDevice != INVALID_HANDLE_VALUE) {
            CloseHandle(hDevice);
            hDevice = nullptr;
        }
        
        if (hElevatedProcess && hElevatedProcess != INVALID_HANDLE_VALUE) {
            CloseHandle(hElevatedProcess);
            hElevatedProcess = nullptr;
        }
        
        if (hProcess && hProcess != INVALID_HANDLE_VALUE && hProcess != hElevatedProcess) {
            CloseHandle(hProcess);
            hProcess = nullptr;
        }
        
        dwProcessId = 0;
        uModuleBase = 0;
        bKernelMode = false;
    }
    

    template <typename T>
    inline T ReadMemory(uintptr_t address) noexcept {
        T buffer{};
        if (!IsConnected() || !bKernelMode || !hElevatedProcess) [[unlikely]] return buffer;
        
        ReadProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address), &buffer, sizeof(T), nullptr);
        return buffer;
    }
    
    template <typename T>
    inline void WriteMemory(uintptr_t address, T value) noexcept {
        if (!IsConnected() || !bKernelMode || !hElevatedProcess) [[unlikely]] return;

        WriteProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address), &value, sizeof(T), nullptr);
    }
    
    void ReadBuffer(uintptr_t address, void* buffer, size_t size) {
        if (!IsConnected() || !bKernelMode || !hElevatedProcess || !buffer || size == 0) return;
        
        ReadProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address), buffer, size, nullptr);
    }
    

    void WriteBuffer(uintptr_t address, const void* buffer, size_t size) {
        if (!IsConnected() || !bKernelMode || !hElevatedProcess || !buffer || size == 0) return;
        
        WriteProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address), buffer, size, nullptr);
    }
    
    std::string ReadGameString(uintptr_t address) {
        if (!IsConnected() || !bKernelMode || !hElevatedProcess) return "";
        
        std::string result;
        result.reserve(64);
        

        int32_t length = ReadMemory<int32_t>(address + 0x18);
        
        if (length >= 16) {
            address = ReadMemory<uintptr_t>(address);
            if (address == 0) return "";
        }
        
        if (length > 0 && length < 4096) {
            result.resize(length);
            ReadProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address), result.data(), length, nullptr);
            
            size_t nullPos = result.find('\0');

            if (nullPos != std::string::npos) {
                result.resize(nullPos);
            }
        } else {
            constexpr size_t CHUNK_SIZE = 64;
            char chunk[CHUNK_SIZE];
            size_t offset = 0;
            
            while (offset < 4096) {
                SIZE_T bytesRead = 0;
                if (!ReadProcessMemory(hElevatedProcess, reinterpret_cast<void*>(address + offset), 
                                      chunk, CHUNK_SIZE, &bytesRead) || bytesRead == 0) {
                    break;
                }
                

                for (size_t i = 0; i < bytesRead; ++i) {
                    if (chunk[i] == '\0') {
                        result.append(chunk, i);
                        return result;
                    }
                }
                
                result.append(chunk, bytesRead);
                offset += bytesRead;
                
                if (bytesRead < CHUNK_SIZE) break;
            }
        }
        
        return result;
    }
    

    inline bool IsConnected() const noexcept { 
        return hProcess != nullptr && hProcess != INVALID_HANDLE_VALUE; 
    }
    
    inline bool IsKernelMode() const noexcept {
        return bKernelMode;
    }
    
    inline uint32_t GetPID() const noexcept { return dwProcessId; }
    inline uintptr_t GetBase() const noexcept { return uModuleBase; }

    inline HANDLE GetHandle() const noexcept { return hProcess; }
    
    inline void SetPID(uint32_t pid) noexcept { dwProcessId = pid; }
    inline void SetBase(uintptr_t base) noexcept { uModuleBase = base; }
};


inline std::unique_ptr<ProcessCommunicator> Coms = std::make_unique<ProcessCommunicator>();
