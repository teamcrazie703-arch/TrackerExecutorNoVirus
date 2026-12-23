#include "ipc_client.hpp"
#include <TlHelp32.h>
#include <filesystem>

namespace ipc_client {

std::vector<DWORD> FindAllRobloxPids() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;
    PROCESSENTRY32W pe{ sizeof(pe) };
    if (Process32FirstW(snap, &pe)) {
        do {
            if (!_wcsicmp(pe.szExeFile, L"RobloxPlayerBeta.exe") ||
                !_wcsicmp(pe.szExeFile, L"Windows10Universal.exe") ||
                !_wcsicmp(pe.szExeFile, L"RobloxPlayer.exe"))
                pids.push_back(pe.th32ProcessID);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pids;
}

std::wstring GetTrackerDllPath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    size_t p = dir.find_last_of(L"\\/");
    if (p != std::wstring::npos) dir.resize(p + 1);
    return dir + L"tracker.dll";
}

bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    if (!std::filesystem::exists(dllPath)) return false;

    HANDLE hp = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!hp) return false;

    size_t n = (dllPath.size() + 1) * sizeof(wchar_t);
    void* mem = VirtualAllocEx(hp, nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) { CloseHandle(hp); return false; }

    if (!WriteProcessMemory(hp, mem, dllPath.c_str(), n, nullptr)) {
        VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }

    auto load = (LPTHREAD_START_ROUTINE)GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");
    if (!load) {
        VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }

    HANDLE th = CreateRemoteThread(hp, nullptr, 0, load, mem, 0, nullptr);
    if (!th) {
        VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }

    WaitForSingleObject(th, 15000);
    DWORD code = 0;
    GetExitCodeThread(th, &code);
    CloseHandle(th);
    VirtualFreeEx(hp, mem, 0, MEM_RELEASE);
    CloseHandle(hp);
    return code != 0;
}

static HANDLE OpenPipe(DWORD pid) {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring marker = std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";

    for (int i = 0; i < 100; ++i) {
        HANDLE f = CreateFileW(marker.c_str(), GENERIC_READ, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            wchar_t name[512]{};
            DWORD rd = 0;
            ReadFile(f, name, sizeof(name) - 2, &rd, nullptr);
            CloseHandle(f);
            if (rd >= 2) {
                HANDLE p = CreateFileW(name, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
                if (p != INVALID_HANDLE_VALUE) return p;
            }
        }
        Sleep(100);
    }
    return INVALID_HANDLE_VALUE;
}

bool SendScript(DWORD pid, const std::string& script) {
    HANDLE p = OpenPipe(pid);
    if (p == INVALID_HANDLE_VALUE) return false;
    std::string pkt = "EXEC\n" + script;
    DWORD w = 0;
    BOOL ok = WriteFile(p, pkt.data(), (DWORD)pkt.size(), &w, nullptr);
    CloseHandle(p);
    return ok && w > 0;
}

bool IsInjected(DWORD pid) {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    return std::filesystem::exists(
        std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt");
}

} // namespace ipc_client
