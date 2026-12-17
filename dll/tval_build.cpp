#include "tval_build.hpp"
#include <cstring>

using lua_Alloc = void* (*)(void*, void*, size_t, size_t);

void* AllocMem(lua_State* L, size_t sz) {
    auto* gs = reinterpret_cast<global_State*>(L->global);
    auto fa = reinterpret_cast<lua_Alloc>(gs->frealloc);
    return fa(gs->ud, nullptr, 0, sz);
}

TValue MakeString(lua_State* L, const char* s, size_t len) {
    void* raw = AllocMem(L, sizeof(TString) + len + 1);
    auto* ts = reinterpret_cast<TString*>(raw);
    memset(ts, 0, sizeof(TString) + len + 1);
    ts->tt = 5; ts->len = (unsigned)len;
    if (len > 0) memcpy(ts->data, s, len);
    ts->data[len] = 0;
    TValue v{};
    v.value = reinterpret_cast<uint64_t>(ts);
    v.tt = 2;
    return v;
}

TValue MakeNumber(double d) {
    TValue v{};
    memcpy(&v.value, &d, 8);
    v.tt = 3;
    return v;
}

TValue MakeBool(bool b) {
    TValue v{};
    v.value = b ? 1ULL : 0ULL;
    v.tt = 1;
    return v;
}

TValue MakeNil() {
    TValue v{};
    v.tt = 0;
    return v;
}
