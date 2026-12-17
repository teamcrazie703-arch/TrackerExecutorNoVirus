#include <Windows.h>
#include <cstdint>
#include <cstring>

#define resolve(a) (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + (a))

// Offset usati direttamente qui (build dd5930ab197f4590 / Luau 0.751)
const uintptr_t luavm_load_addr = resolve(0x200D0D0);
const uintptr_t luad_call_addr  = resolve(0x24C6F70);
const uintptr_t fdm_pointer     = resolve(0x8F64F10);

constexpr uintptr_t DM_REAL_DATAMODEL = 0x1F8;
constexpr uintptr_t DM_SCRIPT_CONTEXT = 0x440;
constexpr uintptr_t SC_ENCRYPTED_STATE = 0x438;

#include "luau_0751.hpp"
#include "whitelist.hpp"
#include "bootstrap_src.hpp"

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

static DWORD WINAPI BootstrapThread(LPVOID) {
    // 1. Whitelist della pagina eseguibile (se fallisce, prosegue)
    try {
        DWORD pid = Whitelisting::FindProcess();
        if (pid) {
            Whitelisting::Initialize(pid);
            uintptr_t page = Whitelisting::AllocateExecuteReadPage();
            Whitelisting::WhitelistPage(page);
        }
    } catch (...) {
    }

    // 2. Attesa di ScriptContext -> lua_State
    for (int i = 0; i < 600; ++i) {
        Sleep(100);

        uintptr_t fdm = *reinterpret_cast<uintptr_t*>(fdm_pointer);
        if (!fdm) continue;

        uintptr_t dm = *reinterpret_cast<uintptr_t*>(fdm + DM_REAL_DATAMODEL);
        if (!dm) continue;

        uintptr_t sc = *reinterpret_cast<uintptr_t*>(dm + DM_SCRIPT_CONTEXT);
        if (!sc) continue;

        uintptr_t enc = sc + SC_ENCRYPTED_STATE;
        uint32_t key = static_cast<uint32_t>(enc);
        uint32_t lo = key ^ *reinterpret_cast<uint32_t*>(enc);
        uint32_t hi = key ^ *reinterpret_cast<uint32_t*>(enc + 4);
        lua_State* L = reinterpret_cast<lua_State*>((static_cast<uint64_t>(hi) << 32) | lo);
        if (!L) continue;

        g_L = L;
        SetupIPC(L);

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);

        auto load = reinterpret_cast<fn_load>(luavm_load_addr);
        auto call = reinterpret_cast<fn_call>(luad_call_addr);

        void* cl = load(L, kBootstrapLua, strlen(kBootstrapLua), "@bootstrap", nullptr);
        if (cl) call(L, 0, 0);
        break;
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        HANDLE t = CreateThread(nullptr, 0, BootstrapThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
