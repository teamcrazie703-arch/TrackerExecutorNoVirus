#include <Windows.h>
#include <cstdint>
#include <cstring>
#include "offsets.hpp"
#include "luau_0751.hpp"
#include "whitelist.hpp"
#include "bootstrap_src.hpp"

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

static void WriteLogEverywhere(const char* line) {
    OutputDebugStringA(line);
    OutputDebugStringA("\r\n");

    const wchar_t* paths[] = {
        L"C:\\Users\\ReMarkt\\Desktop\\tracker_debug.txt",
        L"C:\\Users\\ReMarkt\\AppData\\Local\\Temp\\tracker_debug.txt",
        nullptr
    };

    // path accanto alla DLL
    wchar_t dllSide[MAX_PATH]{};
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)&WriteLogEverywhere, &self) && self) {
        if (GetModuleFileNameW(self, dllSide, MAX_PATH)) {
            wchar_t* slash = wcsrchr(dllSide, L'\\');
            if (slash) {
                wcscpy_s(slash + 1, MAX_PATH - (slash - dllSide + 1), L"tracker_debug.txt");
            }
        }
    }

    auto append = [&](const wchar_t* path) {
        if (!path || !path[0]) return;
        HANDLE h = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
        DWORD w = 0;
        WriteFile(h, line, (DWORD)strlen(line), &w, nullptr);
        WriteFile(h, "\r\n", 2, &w, nullptr);
        CloseHandle(h);
    };

    append(paths[0]);
    append(paths[1]);
    if (dllSide[0]) append(dllSide);
}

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

static void DoWhitelist() {
    __try {
        DWORD pid = Whitelisting::FindProcess();
        if (!pid) {
            WriteLogEverywhere("[boot] whitelist no pid");
            return;
        }
        Whitelisting::Initialize(pid);
        uintptr_t page = Whitelisting::AllocateExecuteReadPage();
        Whitelisting::WhitelistPage(page);
        WriteLogEverywhere("[boot] whitelist ok");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WriteLogEverywhere("[boot] whitelist SEH fail");
    }
}

static DWORD WINAPI BootstrapThread(LPVOID) {
    WriteLogEverywhere("[boot] start");
    DoWhitelist();

    for (int i = 0; i < 1500; ++i) {
        Sleep(40);

        uintptr_t fdm = SafeReadPtr(offsets::DataModel::FakeDatamodelPointer);
        if (!fdm) {
            if (i % 50 == 0) WriteLogEverywhere("[boot] wait FakeDataModel");
            continue;
        }

        uintptr_t dm = SafeReadPtr(fdm + offsets::DataModel::real_data_model);
        if (!dm) {
            if (i % 50 == 0) WriteLogEverywhere("[boot] wait DataModel");
            continue;
        }

        uintptr_t sc = SafeReadPtr(dm + offsets::DataModel::scriptcontext);
        if (!sc) {
            if (i % 50 == 0) WriteLogEverywhere("[boot] wait ScriptContext");
            continue;
        }

        WriteLogEverywhere("[boot] DM+SC ok");

        lua_State* L = TryGetLuaState(sc);
        if (!L) {
            if (i % 50 == 0) WriteLogEverywhere("[boot] wait lua_State");
            continue;
        }

        WriteLogEverywhere("[boot] lua_State ok");
        g_L = L;
        SetupIPC(L);
        WriteLogEverywhere("[boot] IPC ready");

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);
        auto load = (fn_load)offsets::Luau::LuaVMLoad;
        auto call = (fn_call)offsets::luad_call;

        void* cl = load(L, kBootstrapLua, strlen(kBootstrapLua), "@bootstrap", nullptr);
        if (cl) {
            call(L, 0, 0);
            WriteLogEverywhere("[boot] bootstrap ok");
        } else {
            WriteLogEverywhere("[boot] bootstrap load fail");
        }
        break;
    }

    WriteLogEverywhere("[boot] exit");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);

        // PRIMA di tutto — prova scrittura immediata
        WriteLogEverywhere("[dll] attached");

        HANDLE t = CreateThread(nullptr, 0, BootstrapThread, nullptr, 0, nullptr);
        if (t) {
            CloseHandle(t);
            WriteLogEverywhere("[dll] thread created");
        } else {
            WriteLogEverywhere("[dll] CreateThread fail");
        }
    }
    return TRUE;
}
