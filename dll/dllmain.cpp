#include <Windows.h>
#include <cstdint>
#include <cstring>
#include "offsets.hpp"
#include "luau_0751.hpp"
#include "bootstrap_src.hpp"

const uintptr_t luavm_load_addr = offsets::Luau::LuaVMLoad;
const uintptr_t luad_call_addr  = offsets::luad_call;

void SetupIPC(lua_State* L);
static lua_State* g_L = nullptr;

// 12 RVA Subintegrity Hyperion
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

// 3 check anti-VM/anti-debug Hyperion
static void ApplyAntiDebugPatches(uintptr_t moduleBase) {
    {   // VMCALL (0F 01 C1) -> 3 NOP
        uintptr_t addr = moduleBase + 0x2E6681;
        DWORD oldProtect = 0;
        if (VirtualProtect(reinterpret_cast<void*>(addr), 3, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            memset(reinterpret_cast<void*>(addr), 0x90, 3);
            VirtualProtect(reinterpret_cast<void*>(addr), 3, oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 3);
        }
    }
    {   // ICEBP (F1) -> 1 NOP
        uintptr_t addr = moduleBase + 0x1AB01C;
        DWORD oldProtect = 0;
        if (VirtualProtect(reinterpret_cast<void*>(addr), 1, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            memset(reinterpret_cast<void*>(addr), 0x90, 1);
            VirtualProtect(reinterpret_cast<void*>(addr), 1, oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 1);
        }
    }
    {   // INT 2D (CD 2D) -> 2 NOP
        uintptr_t addr = moduleBase + 0xC42F57;
        DWORD oldProtect = 0;
        if (VirtualProtect(reinterpret_cast<void*>(addr), 2, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            memset(reinterpret_cast<void*>(addr), 0x90, 2);
            VirtualProtect(reinterpret_cast<void*>(addr), 2, oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(addr), 2);
        }
    }
}

static DWORD WINAPI BootstrapThread(LPVOID) {
    uintptr_t moduleBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"RobloxPlayerBeta.exe"));
    if (!moduleBase) moduleBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(L"RobloxPlayerBeta.dll"));
    if (moduleBase) {
        ApplySubintegrityPatches(moduleBase);
        ApplyAntiDebugPatches(moduleBase);
    }

    for (int i = 0; i < 600; ++i) {
        Sleep(100);

        uintptr_t fdm_ptr = *reinterpret_cast<uintptr_t*>(offsets::DataModel::FakeDatamodelPointer);
        if (!fdm_ptr) continue;

        uintptr_t dm = *reinterpret_cast<uintptr_t*>(fdm_ptr + offsets::DataModel::real_datamodel);
        if (!dm) continue;

        uintptr_t sc = *reinterpret_cast<uintptr_t*>(dm + offsets::DataModel::scriptcontext);
        if (!sc) continue;

        uintptr_t enc = sc + offsets::ScriptContext::encrypted_state;
        uint32_t key = static_cast<uint32_t>(enc);
        uint32_t lo = key ^ *reinterpret_cast<uint32_t*>(enc);
        uint32_t hi = key ^ *reinterpret_cast<uint32_t*>(enc + 4);
        lua_State* L = reinterpret_cast<lua_State*>((static_cast<uint64_t>(hi) << 32) | lo);
        if (!L) continue;

        g_L = L;
        SetupIPC(L);

        using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
        using fn_call = void (*)(lua_State*, int, int);
        auto load = reinterpret_cast<fn_load>(offsets::Luau::LuaVMLoad);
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
