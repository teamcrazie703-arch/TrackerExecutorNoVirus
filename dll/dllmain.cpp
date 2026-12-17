#include <Windows.h>
#include <cstdint>
#include <cstring>
#include "offsets.hpp"
#include "luau_0751.hpp"
#include "whitelist.hpp"

// Indirizzi usati da ipc.cpp
const uintptr_t luavm_load_addr = offsets::luavm_load;
const uintptr_t luad_call_addr  = offsets::luad_call;

#include "bootstrap_src.hpp"

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

static DWORD WINAPI BootstrapThread(LPVOID) {
    // 1. Whitelist della pagina eseguibile (opzionale, dipende dagli offset Hyperion)
    try {
        DWORD pid = Whitelisting::FindProcess();
        if (pid) {
            Whitelisting::Initialize(pid);
            uintptr_t page = Whitelisting::AllocateExecuteReadPage();
            Whitelisting::WhitelistPage(page);
        }
    } catch (...) {
        // Se gli offset non corrispondono alla build, continua comunque
    }

    // 2. Attesa di FakeDataModel -> RealDataModel -> ScriptContext -> lua_State
    for (int i = 0; i < 600; ++i) {
        Sleep(100);

        uintptr_t fdm = *reinterpret_cast<uintptr_t*>(offsets::fdm_pointer);
        if (!fdm) continue;

        uintptr_t dm = *reinterpret_cast<uintptr_t*>(fdm + offsets::dm::real_datamodel);
        if (!dm) continue;

        uintptr_t sc = *reinterpret_cast<uintptr_t*>(dm + offsets::dm::scriptcontext);
        if (!sc) continue;

        uintptr_t enc = sc + offsets::sc::encrypted_state;
        uint32_t key = static_cast<uint32_t>(enc);
        uint32_t lo = key ^ *reinterpret_cast<uint32_t*>(enc);
        uint32_t hi = key ^ *reinterpret_cast<uint32_t*>(enc + 4);
        lua_State* L = reinterpret_cast<lua_State*>((uint64_t(hi) << 32) | lo);
        if (!L) continue;

        g_L = L;
        SetupIPC(L);

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);

        auto load = reinterpret_cast<fn_load>(offsets::luavm_load);
        auto call = reinterpret_cast<fn_call>(offsets::luad_call);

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
