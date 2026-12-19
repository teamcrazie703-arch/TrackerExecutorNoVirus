#pragma once
#include <Windows.h>
#include <cstdint>

#define resolve(a) (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + (a))

namespace offsets {
    inline const uintptr_t luavm_load   = resolve(0x200D1B0);
    inline const uintptr_t luad_call    = resolve(0x24C7BA0);
    inline const uintptr_t luad_throw   = resolve(0x24C7210);
    inline const uintptr_t luau_execute = resolve(0x24F8140);

    namespace Remote {
        inline const uintptr_t FireServer     = resolve(0x3FE2FE0);
        inline const uintptr_t FireClient     = resolve(0x3FE3170);
        inline const uintptr_t FireAllClients = resolve(0x3FE3390);
        inline const uintptr_t InvokeServer   = resolve(0x405A6E0);
        inline const uintptr_t InvokeClient   = resolve(0x405A9D0);
    }
    namespace Instance {
        inline const uintptr_t New                       = resolve(0x20C2D50);
        inline const uintptr_t FindFirstAncestorWhichIsA = resolve(0x5D5D80);
        inline const uintptr_t GetAttribute              = resolve(0x4DE64C0);
        inline const uintptr_t SetAttribute              = resolve(0x1DFFE80);
        inline const uintptr_t FindFirstChild            = resolve(0x5D9430);
        inline const uintptr_t FindFirstChildOfClass     = resolve(0x5D5FA0);
        inline const uintptr_t GetChildren               = resolve(0x5D6F50);
        inline const uintptr_t Index                     = resolve(0x1FF9270);
        inline const uintptr_t Push                      = resolve(0x1FFD5A0);
    }
    namespace Signal {
        inline const uintptr_t Disconnect        = resolve(0x1FD8140);
        inline const uintptr_t FireTouchInterest = resolve(0x1597270);
    }
    namespace Raycast {
        inline const uintptr_t ShapeCast        = resolve(0xA80CA0);
        inline const uintptr_t SphereCast       = resolve(0xA80DB0);
        inline const uintptr_t BlockCast        = resolve(0xA81ED0);
        inline const uintptr_t WorldRootRaycast = resolve(0xA806B0);
    }
    namespace Property {
        inline const uintptr_t GetProperty           = resolve(0x76DA50);
        inline const uintptr_t GetPropertyData       = resolve(0x4FB2D40);
        inline const uintptr_t GetPropertyDescriptor = resolve(0x1DEADE0);
    }
    namespace Task {
        inline const uintptr_t Defer         = resolve(0x21ABEA0);
        inline const uintptr_t Spawn         = resolve(0x21AC380);
        inline const uintptr_t Delay         = resolve(0x21AC890);
        inline const uintptr_t Wait          = resolve(0x21ACB90);
        inline const uintptr_t Desynchronize = resolve(0x21AB180);
        inline const uintptr_t Synchronize   = resolve(0x21AAC40);
        inline const uintptr_t Cancel        = resolve(0x21ACE20);
    }
    namespace TaskScheduler {
        inline const uintptr_t Pointer   = resolve(0x939D9E8);
        inline const uintptr_t TargetFPS = resolve(0x939D8F0);
    }
    namespace VisualEngine {
        inline const uintptr_t Pointer = resolve(0x8E87878);
        inline constexpr uintptr_t dimensions = 0xB10;
        inline constexpr uintptr_t view_matrix = 0x1B0;
    }
    namespace DataModel {
        inline const uintptr_t FakeDatamodelPointer = resolve(0x92CF398);
        inline constexpr uintptr_t real_data_model  = 0x1F8;
        inline constexpr uintptr_t workspace        = 0x168;
        inline constexpr uintptr_t instance         = 0x1F0;
        inline constexpr uintptr_t game_id          = 0x1A0;
        inline constexpr uintptr_t place_id         = 0x1A8;
        inline constexpr uintptr_t scriptcontext    = 0x450; // fallback non confermato per c1f9d027352b4852
    }
    namespace ScriptContext {
        inline const uintptr_t Resume = resolve(0x20EA0B0);
        inline constexpr uintptr_t require_bypass = 0xB58;
        inline constexpr uintptr_t core_state     = 0x758;
    }
    namespace Capability {
        inline const uintptr_t Identity        = resolve(0x24E3500);
        inline const uintptr_t GetCapabilities = resolve(0x1DECA70);
        inline constexpr uintptr_t CapabilityStruct = 0x28;
        inline constexpr uintptr_t RequireBypass    = 0x130;
    }
    namespace RobloxThread {
        inline const uintptr_t IdentityPtr   = resolve(0x8A92708);
        inline const uintptr_t GetTlsPointer = resolve(0x8840);
        inline constexpr uintptr_t IdentityStructCapabilities = 0x28;
    }
    namespace Luau {
        inline const uintptr_t luaC_init        = resolve(0x254DD10);
        inline const uintptr_t luaC_step        = resolve(0x1DA7660);
        inline const uintptr_t lua_checkstack   = resolve(0x24C12C0);
        inline const uintptr_t pseudo2addr      = resolve(0x24C1110);
        inline const uintptr_t luaH_dummynode   = resolve(0x6C1B170);
        inline const uintptr_t luaO_NilObject   = resolve(0x6C1B2B8);
        inline const uintptr_t lua_error        = resolve(0x24C5410);
        inline const uintptr_t luaD_Throw       = resolve(0x24C7210);
        inline const uintptr_t lua_pushfstring  = resolve(0x24C2680);
        inline const uintptr_t luaL_loadsafe    = resolve(0x24E5380);
        inline const uintptr_t LuaVMLoad        = resolve(0x200D1B0);
        inline const uintptr_t luaL_argerror    = resolve(0x24CFA60);
        inline const uintptr_t luaH_clone       = resolve(0x24F5A30);
        inline const uintptr_t lua_newstate     = resolve(0x4FB2D40);
        inline const uintptr_t dumpgco          = resolve(0x2549EEF);
        inline const uintptr_t ktable           = resolve(0x693CBD0);
        inline const uintptr_t Print            = resolve(0x1DA7660);
        inline const uintptr_t luau_execute     = resolve(0x24F8140);
        inline const uintptr_t luaL_error       = resolve(0x24D0A80);
        inline const uintptr_t luaL_getmetafield= resolve(0x24CFAE0);
        inline const uintptr_t luaA_toobject    = resolve(0x24D0A80);
        inline const uintptr_t luaG_runerror    = resolve(0x24E3500);
        inline const uintptr_t luaO_pushfstring = resolve(0x2569830);
        inline const uintptr_t tclone           = resolve(0x24F5830);
        inline const uintptr_t newpage          = resolve(0x251A5E0);
        inline const uintptr_t OpcodeLookUpTable= resolve(0x77E8950);
        inline const uintptr_t lua_pcall        = resolve(0x24C7BA0);
    }
    namespace LuaB {
        inline const uintptr_t Assert       = resolve(0x2516B00);
        inline const uintptr_t Error        = resolve(0x2511E10);
        inline const uintptr_t Gcinfo       = resolve(0x2514AE0);
        inline const uintptr_t Getfenv      = resolve(0x2513920);
        inline const uintptr_t Getmetatable = resolve(0x2512D50);
        inline const uintptr_t Next         = resolve(0x2516060);
        inline const uintptr_t Newproxy     = resolve(0x2517700);
        inline const uintptr_t Print        = resolve(0x25119C0);
        inline const uintptr_t Rawequal     = resolve(0x2513C10);
        inline const uintptr_t Rawget       = resolve(0x2513D20);
        inline const uintptr_t Rawset       = resolve(0x25142A0);
        inline const uintptr_t Rawlen       = resolve(0x2514A40);
        inline const uintptr_t Select       = resolve(0x2516BB0);
        inline const uintptr_t Setfenv      = resolve(0x25139E0);
        inline const uintptr_t Setmetatable = resolve(0x2512EE0);
        inline const uintptr_t Tonumber     = resolve(0x2511A80);
        inline const uintptr_t Tostring     = resolve(0x25176A0);
        inline const uintptr_t Type         = resolve(0x2514B00);
        inline const uintptr_t Typeof       = resolve(0x25155B0);
    }
    namespace Engine {
        inline const uintptr_t GetGlobalState = resolve(0x2018BE0);
    }
    namespace Misc {
        inline const uintptr_t PrintIdentity   = resolve(0x21A3F80);
        inline const uintptr_t CastArgs        = resolve(0x4FB2B80);
        inline const uintptr_t FLogDataBank    = resolve(0x86B4A88);
        inline const uintptr_t GetFFlag        = resolve(0x3B43710);
        inline const uintptr_t SetFFlag        = resolve(0x4FD0190);
        inline const uintptr_t EnableLoadModule= resolve(0x6BC4C58);
        inline const uintptr_t IdentityPtr     = resolve(0x77D1960);
        inline const uintptr_t BooleanType     = resolve(0x7679980);
    }
    namespace Bytecode {
        inline const uintptr_t DestroyString        = resolve(0x76E010);
        inline const uintptr_t Verify               = resolve(0x24E9EAF);
        inline const uintptr_t VerificationTableA   = resolve(0x8C0E020);
    }
}
