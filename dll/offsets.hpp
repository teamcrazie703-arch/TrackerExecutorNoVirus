#pragma once
#include <Windows.h>
#include <cstdint>
#define resolve(a) (reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr)) + (a))
namespace offsets {
    inline const uintptr_t luavm_load    = resolve(0x200D0D0);
    inline const uintptr_t luad_call     = resolve(0x24C6F70);
    inline const uintptr_t luad_throw    = resolve(0x24C6E90);
    inline const uintptr_t luaV_gettable = resolve(0x2555A80);
    namespace sc { inline constexpr uintptr_t encrypted_state = 0x438; }
    namespace dm { inline constexpr uintptr_t real_datamodel = 0x1F8;
                   inline constexpr uintptr_t scriptcontext  = 0x440; }
    inline const uintptr_t fdm_pointer = resolve(0x8F64F10);
    inline const uintptr_t ts_pointer  = resolve(0x8F17A58);
}
