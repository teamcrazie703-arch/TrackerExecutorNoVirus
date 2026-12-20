#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include "offsets.hpp"
#include "luau_0751.hpp"
#include "whitelist.hpp"
#include "bootstrap_src.hpp"

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

static void Log(const char* msg) {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring f = std::wstring(tmp) + L"tracker_debug.txt";
    HANDLE h = CreateFileW(f.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr;
        WriteFile(h, msg, (DWORD)strlen(msg), &wr, nullptr);
        WriteFile(h, "\r\n", 2, &wr, nullptr);
        CloseHandle(h);
    }
}

static lua_State* TryGetLuaState(uintptr_t sc) {
    const uintptr_t candidates[] = {
        offsets::ScriptContext::EncryptedState,
        0x430, 0x440, 0x448, 0x450, 0x3F0, 0x400, 0x420, 0x458
    };

    for (auto off : candidates) {
        uintptr_t enc = sc + off;
        if (IsBadReadPtr(reinterpret_cast<void*>(enc), 8)) continue;

        uint32_t key = static_cast<uint32_t>(enc);
        uint32_t lo  = key ^ *reinterpret_cast<uint32_t*>(enc);
        uint32_t hi  = key ^ *reinterpret_cast<uint32_t*>(enc + 4);
        auto* L = reinterpret_cast<lua_State*>((static_cast<uint64_t>(hi) << 32) | lo);

        if (L && !IsBadReadPtr(L, 0x50))
            return L;
    }
    return nullptr;
}

static DWORD WINAPI BootstrapThread(LPVOID) {
    Log("[boot] start");

    try {
        DWORD pid = Whitelisting::FindProcess();
        if (pid) {
            Whitelisting::Initialize(pid);
            uintptr_t page = Whitelisting::AllocateExecuteReadPage();
            Whitelisting::WhitelistPage(page);
            Log("[boot] whitelist ok");
        }
    } catch (...) {
        Log("[boot] whitelist failed");
    }

    for (int i = 0; i < 1000; ++i) {
        Sleep(40);

        uintptr_t fdm = *reinterpret_cast<uintptr_t*>(offsets::DataModel::FakeDatamodelPointer);
        if (!fdm || IsBadReadPtr(reinterpret_cast<void*>(fdm), 8)) {
            if (i % 50 == 0) Log("[boot] waiting FakeDataModel...");
            continue;
        }

        uintptr_t dm = *reinterpret_cast<uintptr_t*>(fdm + offsets::DataModel::real_data_model);
        if (!dm || IsBadReadPtr(reinterpret_cast<void*>(dm), 8)) {
            if (i % 50 == 0) Log("[boot] waiting DataModel...");
            continue;
        }

        uintptr_t sc = *reinterpret_cast<uintptr_t*>(dm + offsets::DataModel::scriptcontext);
        if (!sc || IsBadReadPtr(reinterpret_cast<void*>(sc), 8)) {
            if (i % 50 == 0) Log("[boot] waiting ScriptContext...");
            continue;
        }

        Log("[boot] DataModel + ScriptContext ok");

        lua_State* L = TryGetLuaState(sc);
        if (!L) {
            if (i % 50 == 0) Log("[boot] lua_State not found yet");
            continue;
        }

        Log("[boot] lua_State acquired");
        g_L = L;
        SetupIPC(L);
        Log("[boot] IPC ready");

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void  (*)(lua_State*, int, int);

        auto load = reinterpret_cast<fn_load>(offsets::Luau::LuaVMLoad);
        auto call = reinterpret_cast<fn_call>(offsets::luad_call);

        void* cl = load(L, kBootstrapLua, strlen(kBootstrapLua), "@bootstrap", nullptr);
        if (cl) {
            call(L, 0, 0);
            Log("[boot] bootstrap executed successfully");
        } else {
            Log("[boot] bootstrap LuaVMLoad failed");
        }
        break;
    }

    Log("[boot] thread exit");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        Log("[dll] attached");
        DisableThreadLibraryCalls(hModule);
        HANDLE t = CreateThread(nullptr, 0, BootstrapThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
        else Log("[dll] CreateThread failed");
    }
    return TRUE;
}
