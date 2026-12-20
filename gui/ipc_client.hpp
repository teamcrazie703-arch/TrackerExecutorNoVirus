#pragma once
#include <Windows.h>
#include <string>
#include <vector>

namespace ipc_client {
    std::vector<DWORD> FindAllRobloxPids();
    bool InjectDll(DWORD pid, const std::wstring& dllPath);
    bool SendScript(DWORD pid, const std::string& script);
    std::wstring GetTrackerDllPath();
    bool IsInjected(DWORD pid);
}
