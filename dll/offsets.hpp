#pragma once
#include "luau_0751.hpp"
#include <cstddef>

TValue MakeString(lua_State* L, const char* s, size_t len);
TValue MakeNumber(double d);
TValue MakeBool(bool b);
TValue MakeNil();
void*  AllocMem(lua_State* L, size_t sz);
