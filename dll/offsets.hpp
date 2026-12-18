#pragma once
#include <Windows.h>
#include <cstdint>

#define resolve(a) (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + (a))

namespace offsets {
    inline const uintptr_t luavm_load = resolve(0x200D0D0);
    inline const uintptr_t luad_call  = resolve(0x24C6F70);
    inline const uintptr_t luad_throw = resolve(0x24C6E90);

    namespace Remote {
        inline const uintptr_t FireServer     = resolve(0x3FE3BD0);
        inline const uintptr_t FireClient     = resolve(0x3FE3D60);
        inline const uintptr_t FireAllClients = resolve(0x3FE3F80);
        inline const uintptr_t InvokeServer   = resolve(0x405B2D0);
        inline const uintptr_t InvokeClient   = resolve(0x405B5C0);
    }
    namespace Instance {
        inline const uintptr_t New                       = resolve(0x20C2C70);
        inline const uintptr_t FindFirstAncestorWhichIsA = resolve(0x5D5DE0);
        inline const uintptr_t GetAttribute              = resolve(0x4DE6E90);
        inline const uintptr_t SetAttribute              = resolve(0x1DFFDF0);
        inline const uintptr_t FindFirstChild            = resolve(0x5D9490);
        inline const uintptr_t FindFirstChildOfClass     = resolve(0x5D6000);
        inline const uintptr_t GetChildren               = resolve(0x5D6FB0);
        inline const uintptr_t Index                     = resolve(0x1FF9190);
    }
    namespace Signal {
        inline const uintptr_t Disconnect        = resolve(0x1FD8060);
        inline const uintptr_t FireTouchInterest = resolve(0x1597250);
    }
    namespace Raycast {
        inline const uintptr_t ShapeCast        = resolve(0xA80D60);
        inline const uintptr_t SphereCast       = resolve(0xA80E70);
        inline const uintptr_t BlockCast        = resolve(0xA81F90);
        inline const uintptr_t WorldRootRaycast = resolve(0xA80770);
        inline const uintptr_t FastClusterEntityVTable = resolve(0x76185B0);
    }
    namespace Property {
        inline const uintptr_t GetProperty           = resolve(0x76DD20);
        inline const uintptr_t GetPropertyData       = resolve(0x4FB3C80);
        inline const uintptr_t GetPropertyDescriptor = resolve(0x1DEAD50);
    }
    namespace Task {
        inline const uintptr_t Defer         = resolve(0x21ABD00);
        inline const uintptr_t Spawn         = resolve(0x21AC1E0);
        inline const uintptr_t Delay         = resolve(0x21AC6F0);
        inline const uintptr_t Wait          = resolve(0x21AC9F0);
        inline const uintptr_t Desynchronize = resolve(0x21AAFE0);
        inline const uintptr_t Synchronize   = resolve(0x21AAAA0);
        inline const uintptr_t Cancel        = resolve(0x21ACC80);
    }
    namespace TaskScheduler {
        inline const uintptr_t Pointer   = resolve(0x9C22AF8);
        inline const uintptr_t TargetFPS = resolve(0x9C22A00);
        inline constexpr uintptr_t target_fps = 0x86DC010; // YTECODE
    }
    namespace VisualEngine {
        inline const uintptr_t Pointer = resolve(0x87320E0);
    }
    namespace DataModel {
        // YTECODE
        inline const uintptr_t FakeDatamodelPointer = resolve(0x940D250);
        inline constexpr uintptr_t real_datamodel   = 0x1F8;
        inline constexpr uintptr_t scriptcontext    = 0x450;
        inline constexpr uintptr_t workspace        = 0x168;
        inline constexpr uintptr_t place_id         = 0x1A8;
        inline constexpr uintptr_t game_id          = 0x1A0;
        inline constexpr uintptr_t creator_id       = 0x198;
        inline constexpr uintptr_t place_version    = 0x1C4;
        inline constexpr uintptr_t game_loaded      = 0x5E8;
    }
    namespace ScriptContext {
        inline const uintptr_t Resume = resolve(0x20E9FD0);
        inline constexpr uintptr_t require_bypass = 0xB58;
        inline constexpr uintptr_t core_state     = 0x758;
    }
    namespace Reflection {
        inline const uintptr_t HashLookup = resolve(0x3F25200);
    }
    namespace Capability {
        inline const uintptr_t Identity        = resolve(0x24E3180);
        inline const uintptr_t GetCapabilities = resolve(0x1DEC9E0);
        inline constexpr uintptr_t CapabilityStruct = 0x28;
        inline constexpr uintptr_t RequireBypass    = 0x130;
    }
    namespace Coroutine {
        inline const uintptr_t Create      = resolve(0x2542A60);
        inline const uintptr_t Running     = resolve(0x25432A0);
        inline const uintptr_t Status      = resolve(0x2541700);
        inline const uintptr_t Wrap        = resolve(0x2542FD0);
        inline const uintptr_t Yield       = resolve(0x2543240);
        inline const uintptr_t IsYieldable = resolve(0x2543310);
        inline const uintptr_t Close       = resolve(0x2544730);
    }
    namespace Luau {
        inline const uintptr_t luaC_init        = resolve(0x254D990);
        inline const uintptr_t luaC_step        = resolve(0x1DA75D0);
        inline const uintptr_t lua_checkstack   = resolve(0x24C0F40);
        inline const uintptr_t pseudo2addr      = resolve(0x24C0D90);
        inline const uintptr_t luaH_dummynode   = resolve(0x6C1B180);
        inline const uintptr_t luaO_NilObject   = resolve(0x6C1B2C8);
        inline const uintptr_t lua_error        = resolve(0x24C5090);
        inline const uintptr_t luaD_Throw       = resolve(0x24C6E90);
        inline const uintptr_t lua_pushfstring  = resolve(0x24C2300);
        inline const uintptr_t luaL_loadsafe    = resolve(0x24E5000);
        inline const uintptr_t LuaVMLoad        = resolve(0x200D0D0);
        inline const uintptr_t luaL_argerror    = resolve(0x24CF6E0);
        inline const uintptr_t luaH_clone       = resolve(0x24F56B0);
        inline const uintptr_t lua_newstate     = resolve(0x4FB3C80);
        inline const uintptr_t dumpgco          = resolve(0x2549B6F);
        inline const uintptr_t ktable           = resolve(0x693CBD8);
        inline const uintptr_t Print            = resolve(0x1DA75D0);
        inline const uintptr_t luau_execute     = resolve(0x24F7DC0);
        inline const uintptr_t luaL_error       = resolve(0x24D0700);
        inline const uintptr_t luaL_getmetafield= resolve(0x24CF760);
        inline const uintptr_t luaA_toobject    = resolve(0x24D0700);
        inline const uintptr_t luaG_runerror    = resolve(0x24E3180);
        inline const uintptr_t luaO_pushfstring = resolve(0x25694B0);
        inline const uintptr_t tclone           = resolve(0x24F54B0);
        inline const uintptr_t newpage          = resolve(0x251A260);
        inline const uintptr_t OpcodeLookUpTable= resolve(0x77E8880);
    }
    namespace LuaB {
        inline const uintptr_t Assert       = resolve(0x2516780);
        inline const uintptr_t Error        = resolve(0x2511A90);
        inline const uintptr_t Gcinfo       = resolve(0x2514760);
        inline const uintptr_t Getfenv      = resolve(0x25135A0);
        inline const uintptr_t Getmetatable = resolve(0x25129D0);
        inline const uintptr_t Next         = resolve(0x2515CE0);
        inline const uintptr_t Newproxy     = resolve(0x2517380);
        inline const uintptr_t Print        = resolve(0x2511640);
        inline const uintptr_t Rawequal     = resolve(0x2513890);
        inline const uintptr_t Rawget       = resolve(0x25139A0);
        inline const uintptr_t Rawset       = resolve(0x2513F20);
        inline const uintptr_t Rawlen       = resolve(0x25146C0);
        inline const uintptr_t Select       = resolve(0x2516830);
        inline const uintptr_t Setfenv      = resolve(0x2513660);
        inline const uintptr_t Setmetatable = resolve(0x2512B60);
        inline const uintptr_t Tonumber     = resolve(0x2511700);
        inline const uintptr_t Tostring     = resolve(0x2517320);
        inline const uintptr_t Type         = resolve(0x2514780);
        inline const uintptr_t Typeof       = resolve(0x2515230);
    }
    namespace Engine {
        inline const uintptr_t GetGlobalState = resolve(0x2018B00);
    }
    namespace Misc {
        inline const uintptr_t PrintIdentity   = resolve(0x21A3DE0);
        inline const uintptr_t CastArgs        = resolve(0x4FB3AC0);
        inline const uintptr_t FLogDataBank    = resolve(0x86B48E0);
        inline const uintptr_t GetFFlag        = resolve(0x3B44700);
        inline const uintptr_t SetFFlag        = resolve(0x4FD1110);
        inline const uintptr_t EnableLoadModule= resolve(0x6BC4C48);
        inline const uintptr_t IdentityPtr     = resolve(0x77D1890);
        inline const uintptr_t BooleanType     = resolve(0x7679CC0);
    }
    namespace Bytecode {
        inline const uintptr_t DestroyString        = resolve(0x76E2E0);
        inline const uintptr_t Verify               = resolve(0x24E9B2F);
        inline const uintptr_t VerificationTableA   = resolve(0x8C0E0A0);
    }
}
