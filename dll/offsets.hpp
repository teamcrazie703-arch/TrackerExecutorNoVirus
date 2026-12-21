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
        inline constexpr uintptr_t creator_id      = 0x198;
        inline constexpr uintptr_t place_version   = 0x1C4;
    }

    namespace ScriptContext {
        inline constexpr uintptr_t EncryptedState = 0x438;
        inline constexpr uintptr_t RequireBypass  = 0xB58;
        inline constexpr uintptr_t CoreState      = 0x758;
        inline const uintptr_t Resume = resolve(0x20EA0B0);
    }

    namespace Luau {
        inline const uintptr_t LuaVMLoad      = resolve(0x200D1B0);
        inline const uintptr_t lua_pcall      = resolve(0x24C7BA0);
        inline const uintptr_t luaD_Throw     = resolve(0x24C7210);
        inline const uintptr_t luau_execute   = resolve(0x24F8140);
        inline const uintptr_t luaC_init      = resolve(0x254DD10);
        inline const uintptr_t lua_checkstack = resolve(0x24C12C0);
        inline const uintptr_t luaH_dummynode = resolve(0x6C1B170);
        inline const uintptr_t luaO_NilObject = resolve(0x6C1B2B8);
        inline const uintptr_t OpcodeLookUpTable = resolve(0x77E8950);
        inline const uintptr_t ktable         = resolve(0x693CBD0);
    }

    inline const uintptr_t luavm_load = Luau::LuaVMLoad;
    inline const uintptr_t luad_call  = Luau::lua_pcall;
    inline const uintptr_t luad_throw = Luau::luaD_Throw;

    namespace Capability {
        inline const uintptr_t Identity        = resolve(0x24E3500);
        inline const uintptr_t GetCapabilities = resolve(0x1DECA70);
        inline constexpr uintptr_t CapabilityStruct = 0x28;
        inline constexpr uintptr_t RequireBypass    = 0x130;
    }

    namespace TaskScheduler {
        inline const uintptr_t TargetFPS = resolve(0x86DBE98);
        inline const uintptr_t Pointer   = resolve(0x939D9E8);
    }

    namespace VisualEngine {
        inline const uintptr_t Pointer = resolve(0x8E87878);
        inline constexpr uintptr_t dimensions  = 0xB10;
        inline constexpr uintptr_t view_matrix = 0x1B0;
    }

    namespace Instance {
        inline const uintptr_t New                   = resolve(0x20C2D50);
        inline const uintptr_t FindFirstChild        = resolve(0x5D9430);
        inline const uintptr_t FindFirstChildOfClass = resolve(0x5D5FA0);
        inline const uintptr_t GetChildren           = resolve(0x5D6F50);
        inline constexpr uintptr_t Name            = 0x68;
        inline constexpr uintptr_t Parent          = 0x60;
        inline constexpr uintptr_t ChildrenStart   = 0x70;
        inline constexpr uintptr_t ChildrenEnd     = 0x8;
        inline constexpr uintptr_t ChildStride     = 0x10;
        inline constexpr uintptr_t ClassDescriptor = 0x18;
        inline constexpr uintptr_t ClassName       = 0x8;
        inline constexpr uintptr_t ThisPtr         = 0x8;
    }

    namespace Connection {
        inline constexpr uintptr_t Enabled     = 0x20;
        inline constexpr uintptr_t Next        = 0x10;
        inline constexpr uintptr_t SlotWrapper = 0x30;
        inline constexpr uintptr_t SlotSelf    = 0x38;
    }

    namespace Signal {
        inline constexpr uintptr_t Slot        = 0x30;
        inline constexpr uintptr_t SlotWrapper = 0x38;
        inline constexpr uintptr_t Next        = 0x10;
        inline constexpr uintptr_t State       = 0x14;
        inline constexpr uintptr_t ScriptConn  = 0x1C;
    }

    namespace Task {
        inline const uintptr_t Defer  = resolve(0x21ABEA0);
        inline const uintptr_t Spawn  = resolve(0x21AC380);
        inline const uintptr_t Delay  = resolve(0x21AC890);
        inline const uintptr_t Wait   = resolve(0x21ACB90);
        inline const uintptr_t Cancel = resolve(0x21ACE20);
    }

    namespace LocalScript {
        inline constexpr uintptr_t Bytecode = 0x178;
    }

    namespace ModuleScript {
        inline constexpr uintptr_t Bytecode     = 0x120;
        inline constexpr uintptr_t IsCoreScript = 0x130;
        inline constexpr uintptr_t ModuleState  = 0x138;
    }

    namespace Humanoid {
        inline constexpr uintptr_t Health    = 0x184;
        inline constexpr uintptr_t MaxHealth = 0x1A0;
        inline constexpr uintptr_t WalkSpeed = 0x1C8;
        inline constexpr uintptr_t JumpPower = 0x19C;
        inline constexpr uintptr_t HipHeight = 0x188;
    }

    namespace Workspace {
        inline constexpr uintptr_t Camera  = 0x4D0;
        inline constexpr uintptr_t Terrain = 0x4E0;
        inline constexpr uintptr_t Gravity = 0xA28;
    }

    namespace Camera {
        inline constexpr uintptr_t CFrame      = 0xC0;
        inline constexpr uintptr_t Focus       = 0xF0;
        inline constexpr uintptr_t FieldOfView = 0x128;
    }
}
