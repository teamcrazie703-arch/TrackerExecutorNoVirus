#include <Windows.h>
#include <cstdint>
#include <cstring>
#include "offsets.hpp"
#include "luau_0751.hpp"
#include "bootstrap_src.hpp"

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

static void Log(const char* msg) {
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring f = std::wstring(tmp) + L"tracker_debug.txt";
    HANDLE h = CreateFileW(f.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr; WriteFile(h, msg, (DWORD)strlen(msg), &wr, nullptr);
        WriteFile(h, "\r\n", 2, &wr, nullptr);
        CloseHandle(h);
    }
}

static void ApplySubintegrityPatches(uintptr_t moduleBase) {
    const uintptr_t rvas[] = {
        0xA5D5E6, 0xA5EA3E, 0xA6DF92, 0xA6FD82,
        0xA723FC, 0xA77786, 0xA93627, 0xADF2FF,
        0xAE4867, 0xAEDB06, 0xB1E043, 0xB813D5
    };
    for (uintptr_t rva : rvas) {
        uintptr_t addr = moduleBase + rva;
        DWORD oldProtect = 0;
        if (VirtualProtect(reinterpret_cast<void*>(addr), 6, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            memset(reinterpret_cast<void*>(addr), 0x90, 6);
            VirtualProtect(reinterpret_cast<void*>(addr), 6, oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 6);
        }
    }
}

static DWORD WINAPI BootstrapThread(LPVOID) {
    Log("[boot] start");

    uintptr_t moduleBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"RobloxPlayerBeta.exe"));
    if (!moduleBase) moduleBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"RobloxPlayerBeta.dll"));
    if (moduleBase) ApplySubintegrityPatches(moduleBase);
    Log("[boot] subintegrity patched");

    for (int i = 0; i < 600; ++i) {
        Sleep(100);

        uintptr_t fdm_ptr = *reinterpret_cast<uintptr_t*>(offsets::DataModel::FakeDatamodelPointer);
        if (!fdm_ptr) { if (i % 20 == 0) Log("[boot] fdm_ptr = 0"); continue; }

        uintptr_t dm = *reinterpret_cast<uintptr_t*>(fdm_ptr + offsets::DataModel::real_datamodel);
        if (!dm) { if (i % 20 == 0) Log("[boot] dm = 0"); continue; }

        uintptr_t sc = *reinterpret_cast<uintptr_t*>(dm + offsets::DataModel::scriptcontext);
        if (!sc) { if (i % 20 == 0) Log("[boot] sc = 0"); continue; }

        Log("[boot] dm and sc ok");

        // decifratura lua_State
        uintptr_t enc = sc + 0x438;
        uint32_t key = static_cast<uint32_t>(enc);
        uint32_t lo = key ^ *reinterpret_cast<uint32_t*>(enc);
        uint32_t hi = key ^ *reinterpret_cast<uint32_t*>(enc + 4);
        lua_State* L = reinterpret_cast<lua_State*>((static_cast<uint64_t>(hi) << 32) | lo);
        if (!L) { Log("[boot] L = 0"); continue; }

        Log("[boot] L ok");
        g_L = L;
        SetupIPC(L);
        Log("[boot] IPC ready");

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);
        auto load = reinterpret_cast<fn_load>(offsets::Luau::LuaVMLoad);
        auto call = reinterpret_cast<fn_call>(offsets::luad_call);
        void* cl = load(L, kBootstrapLua, strlen(kBootstrapLua), "@bootstrap", nullptr);
        if (cl) call(L, 0, 0);
        Log("[boot] bootstrap executed");
        break;
    }
    Log("[boot] exit");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        Log("[dll] DllMain attach");
        DisableThreadLibraryCalls(h);
        HANDLE t = CreateThread(nullptr, 0, BootstrapThread, nullptr, 0, nullptr);
        if (!t) Log("[dll] CreateThread failed");
        else { Log("[dll] thread created"); CloseHandle(t); }
    }
    return TRUE;
}
