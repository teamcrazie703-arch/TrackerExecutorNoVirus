#pragma once
#include <Windows.h>
#include <cstdint>

#define resolve(a) (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + (a))

namespace offsets {

    namespace DataModel {
        inline const uintptr_t FakeDatamodelPointer = resolve(0x940D350);
        inline constexpr uintptr_t real_data_model = 0x1F8;
        inline constexpr uintptr_t workspace       = 0x168;
        inline constexpr uintptr_t scriptcontext   = 0x450;
        inline constexpr uintptr_t game_id         = 0x1A0;
        inline constexpr uintptr_t place_id        = 0x1A8;
        inline constexpr uintptr_t game_loaded     = 0x5E8;
    }

    namespace ScriptContext {
        inline constexpr uintptr_t EncryptedState = 0x438;
        inline constexpr uintptr_t RequireBypass  = 0xB58;
        inline constexpr uintptr_t CoreState      = 0x758;
        inline const uintptr_t Resume = resolve(0x20EA0B0);
    }

    namespace Luau {
        inline const uintptr_t LuaVMLoad  = resolve(0x200D1B0);
        inline const uintptr_t lua_pcall  = resolve(0x24C7BA0);
        inline const uintptr_t luaD_Throw = resolve(0x24C7210);
        inline const uintptr_t luau_execute = resolve(0x24F8140);
    }

    inline const uintptr_t luavm_load = Luau::LuaVMLoad;
    inline const uintptr_t luad_call  = Luau::lua_pcall;
    inline const uintptr_t luad_throw = Luau::luaD_Throw;

    namespace Instance {
        inline constexpr uintptr_t Name            = 0x68;
        inline constexpr uintptr_t Parent          = 0x60;
        inline constexpr uintptr_t ChildrenStart   = 0x70;
        inline constexpr uintptr_t ChildrenEnd     = 0x8;
        inline constexpr uintptr_t ClassDescriptor = 0x18;
    }

    namespace TaskScheduler {
        inline const uintptr_t TargetFPS = resolve(0x86DBE98);
    }

    namespace VisualEngine {
        inline const uintptr_t Pointer = resolve(0x8E87878);
        inline constexpr uintptr_t dimensions  = 0xB10;
        inline constexpr uintptr_t view_matrix = 0x1B0;
    }
}
