#include "ipc_client.hpp"
#include <TlHelp32.h>
#include <filesystem>
#include <string>

namespace ipc_client {

std::vector<DWORD> FindAllRobloxPids() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;

    PROCESSENTRY32W pe{ sizeof(pe) };
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"RobloxPlayerBeta.exe") == 0 ||
                _wcsicmp(pe.szExeFile, L"Windows10Universal.exe") == 0 ||
                _wcsicmp(pe.szExeFile, L"RobloxPlayer.exe") == 0) {
                pids.push_back(pe.th32ProcessID);
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pids;
}

std::wstring GetTrackerDllPath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir.resize(pos + 1);
    return dir + L"tracker.dll";
}

bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    if (!std::filesystem::exists(dllPath)) return false;

    HANDLE hProcess = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!hProcess) return false;

    size_t bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(hProcess, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        CloseHandle(hProcess);
        return false;
    }

    if (!WriteProcessMemory(hProcess, remote, dllPath.c_str(), bytes, nullptr)) {
        VirtualFreeEx(hProcess, remote, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
    if (!loadLib) {
        VirtualFreeEx(hProcess, remote, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    HANDLE hThread = CreateRemoteThread(hProcess, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!hThread) {
        VirtualFreeEx(hProcess, remote, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return false;
    }

    WaitForSingleObject(hThread, 12000);
    DWORD exitCode = 0;
    GetExitCodeThread(hThread, &exitCode);

    CloseHandle(hThread);
    VirtualFreeEx(hProcess, remote, 0, MEM_RELEASE);
    CloseHandle(hProcess);

    return exitCode != 0;
}

static HANDLE OpenPipeForPid(DWORD pid) {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    std::wstring marker = std::wstring(temp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";

    for (int i = 0; i < 60; ++i) {
        HANDLE hFile = CreateFileW(marker.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                   nullptr, OPEN_EXISTING, 0, nullptr);
        if (hFile != INVALID_HANDLE_VALUE) {
            wchar_t pipeName[512]{};
            DWORD read = 0;
            ReadFile(hFile, pipeName, sizeof(pipeName) - 2, &read, nullptr);
            CloseHandle(hFile);

            if (read >= 2) {
                HANDLE hPipe = CreateFileW(pipeName, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
                if (hPipe != INVALID_HANDLE_VALUE) return hPipe;
            }
        }
        Sleep(100);
    }
    return INVALID_HANDLE_VALUE;
}

bool SendScript(DWORD pid, const std::string& script) {
    HANDLE hPipe = OpenPipeForPid(pid);
    if (hPipe == INVALID_HANDLE_VALUE) return false;

    std::string packet = "EXEC\n" + script;
    DWORD written = 0;
    BOOL ok = WriteFile(hPipe, packet.data(), static_cast<DWORD>(packet.size()), &written, nullptr);
    CloseHandle(hPipe);
    return ok && written > 0;
}

bool IsInjected(DWORD pid) {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    std::wstring marker = std::wstring(temp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";
    return std::filesystem::exists(marker);
}

} // namespace ipc_client
