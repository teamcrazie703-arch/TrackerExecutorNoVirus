#include "luau_0751.hpp"
#include "tval_build.hpp"
#include <cstring>

static uint32_t SHash(const char* s, size_t len, uint32_t salt) {
    uint32_t h = salt ^ uint32_t(len);
    for (size_t i = 0; i < len; ++i) h = (h ^ uint8_t(s[i])) * 0x9E3779B1u;
    return h;
}

static Closure* AllocClosure(lua_State* L, void* fn) {
    auto* cl = reinterpret_cast<Closure*>(AllocMem(L, sizeof(Closure) + 16));
    memset(cl, 0, sizeof(Closure) + 16);
    cl->tt = 6; cl->isC = 1; cl->nupvalues = 0;
    cl->env = L->gt; cl->c.f = fn;
    return cl;
}

bool InjectGlobalCFunction(lua_State* L, const char* name, void* fn) {
    if (!L || !L->gt) return false;
    auto* gt = reinterpret_cast<LuaTable*>(L->gt);
    auto* gs = reinterpret_cast<global_State*>(L->global);
    uint32_t hash = SHash(name, strlen(name), gs->strt.saltadd);
    size_t nsize = size_t(1) << gt->lsizenode;
    auto* nodes = reinterpret_cast<LuaNode*>(gt->node);
    if (!nodes) return false;
    size_t idx = hash & (nsize - 1);
    for (size_t i = 0; i < nsize; ++i) {
        LuaNode* n = &nodes[(idx + i) & (nsize - 1)];
        if (n->key.tt == 2) {
            auto* k = reinterpret_cast<TString*>(n->key.value);
            if (k->len == strlen(name) && memcmp(k->data, name, k->len) == 0) {
                n->val.value = reinterpret_cast<uint64_t>(AllocClosure(L, fn));
                n->val.tt = 7; return true;
            }
        } else if (n->key.tt == 0) {
            auto* ts = reinterpret_cast<TString*>(AllocMem(L, sizeof(TString) + strlen(name) + 1));
            memset(ts, 0, sizeof(TString) + strlen(name) + 1);
            ts->tt = 5; ts->len = (unsigned)strlen(name);
            memcpy(ts->data, name, strlen(name)); ts->hash = hash;
            n->key.value = reinterpret_cast<uint64_t>(ts); n->key.tt = 2;
            n->val.value = reinterpret_cast<uint64_t>(AllocClosure(L, fn)); n->val.tt = 7;
            return true;
        }
    }
    return false;
}
