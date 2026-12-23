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
static wchar_t g_log[MAX_PATH]{};

static void InitLog(HMODULE mod) {
    if (GetModuleFileNameW(mod, g_log, MAX_PATH)) {
        wchar_t* s = wcsrchr(g_log, L'\\');
        if (s) {
            wcscpy_s(s + 1, MAX_PATH - (s - g_log + 1), L"tracker_debug.txt");
            return;
        }
    }
    GetTempPathW(MAX_PATH, g_log);
    wcscat_s(g_log, L"tracker_debug.txt");
}

static void Log(const char* m) {
    OutputDebugStringA(m);
    OutputDebugStringA("\r\n");
    if (!g_log[0]) return;
    HANDLE h = CreateFileW(g_log, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w = 0;
    WriteFile(h, m, (DWORD)strlen(m), &w, nullptr);
    WriteFile(h, "\r\n", 2, &w, nullptr);
    CloseHandle(h);
}

// SEH: sola questa funzione
static uintptr_t SafeReadPtr(uintptr_t addr) {
    __try {
        if (IsBadReadPtr((void*)addr, sizeof(uintptr_t))) return 0;
        return *(uintptr_t*)addr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

static lua_State* TryGetLuaState(uintptr_t sc) {
    const uintptr_t off[] = {
        0x438, 0x430, 0x440, 0x448, 0x450, 0x3F0, 0x400, 0x420, 0x458, 0x460, 0x470
    };
    for (auto o : off) {
        uintptr_t enc = sc + o;
        if (IsBadReadPtr((void*)enc, 8)) continue;
        uint32_t key = (uint32_t)enc;
        uint32_t lo = key ^ *(uint32_t*)enc;
        uint32_t hi = key ^ *(uint32_t*)(enc + 4);
        auto* L = (lua_State*)(((uint64_t)hi << 32) | lo);
        if (L && !IsBadReadPtr(L, 0x50)) return L;
    }
    return nullptr;
}

// C++ try/catch: sola questa funzione
static void DoWhitelist() {
    try {
        DWORD pid = Whitelisting::FindProcess();
        if (pid) {
            Whitelisting::Initialize(pid);
            uintptr_t page = Whitelisting::AllocateExecuteReadPage();
            Whitelisting::WhitelistPage(page);
            Log("[boot] whitelist ok");
        } else {
            Log("[boot] whitelist no pid");
        }
    } catch (...) {
        Log("[boot] whitelist fail");
    }
}

static DWORD WINAPI BootstrapThread(LPVOID) {
    Log("[boot] start");
    DoWhitelist();

    for (int i = 0; i < 1500; ++i) {
        Sleep(40);

        uintptr_t fdm = SafeReadPtr(offsets::DataModel::FakeDatamodelPointer);
        if (!fdm) {
            if (i % 50 == 0) Log("[boot] wait FakeDataModel");
            continue;
        }

        uintptr_t dm = SafeReadPtr(fdm + offsets::DataModel::real_data_model);
        if (!dm) {
            if (i % 50 == 0) Log("[boot] wait DataModel");
            continue;
        }

        uintptr_t sc = SafeReadPtr(dm + offsets::DataModel::scriptcontext);
        if (!sc) {
            if (i % 50 == 0) Log("[boot] wait ScriptContext");
            continue;
        }

        Log("[boot] DM+SC ok");

        lua_State* L = TryGetLuaState(sc);
        if (!L) {
            if (i % 50 == 0) Log("[boot] wait lua_State");
            continue;
        }

        Log("[boot] lua_State ok");
        g_L = L;
        SetupIPC(L);
        Log("[boot] IPC ready");

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);
        auto load = (fn_load)offsets::Luau::LuaVMLoad;
        auto call = (fn_call)offsets::luad_call;

        void* cl = load(L, kBootstrapLua, strlen(kBootstrapLua), "@bootstrap", nullptr);
        if (cl) {
            call(L, 0, 0);
            Log("[boot] bootstrap ok");
        } else {
            Log("[boot] bootstrap load fail");
        }
        break;
    }

    Log("[boot] exit");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        InitLog(h);
        Log("[dll] attached");
        HANDLE t = CreateThread(nullptr, 0, BootstrapThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
        else Log("[dll] CreateThread fail");
    }
    return TRUE;
}
