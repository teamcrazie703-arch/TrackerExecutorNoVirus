#include "ipc_client.hpp"
#include <TlHelp32.h>
#include <string>

namespace ipc_client {

std::vector<DWORD> FindAllRobloxPids() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;
    PROCESSENTRY32W e{ sizeof(e) };
    if (Process32FirstW(snap, &e)) {
        do {
            if (_wcsicmp(e.szExeFile, L"RobloxPlayerBeta.exe") == 0)
                pids.push_back(e.th32ProcessID);
        } while (Process32NextW(snap, &e));
    }
    CloseHandle(snap);
    return pids;
}

std::wstring GetTrackerDllPath() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir.resize(pos + 1);
    return dir + L"tracker.dll";
}

bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) return false;
    SIZE_T sz = (dllPath.size() + 1) * sizeof(wchar_t);
    void* mem = VirtualAllocEx(hProc, nullptr, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) { CloseHandle(hProc); return false; }
    WriteProcessMemory(hProc, mem, dllPath.c_str(), sz, nullptr);
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto fn = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(k32, "LoadLibraryW"));
    HANDLE th = CreateRemoteThread(hProc, nullptr, 0, fn, mem, 0, nullptr);
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    VirtualFreeEx(hProc, mem, 0, MEM_RELEASE);
    CloseHandle(hProc);
    return true;
}

static HANDLE OpenPipeForPid(DWORD pid) {
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring f = std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";
    for (int attempt = 0; attempt < 20; ++attempt) {
        HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            wchar_t name[256]{}; DWORD rd = 0;
            ReadFile(h, name, sizeof(name) - 2, &rd, nullptr);
            CloseHandle(h);
            if (rd > 0) {
                HANDLE p = CreateFileW(name, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
                if (p != INVALID_HANDLE_VALUE) return p;
            }
        }
        Sleep(150);
    }
    return INVALID_HANDLE_VALUE;
}

bool SendScript(DWORD pid, const std::string& script) {
    HANDLE p = OpenPipeForPid(pid);
    if (p == INVALID_HANDLE_VALUE) return false;
    std::string msg = "EXEC\n" + script;
    DWORD wr = 0; WriteFile(p, msg.data(), (DWORD)msg.size(), &wr, nullptr);
    CloseHandle(p);
    return true;
}

}
