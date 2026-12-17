#include <Windows.h>
#include "luau_0751.hpp"
#include "tval_build.hpp"
#include "offsets.hpp"
#include <string>
#include <cstring>
#include <cstdint>

extern "C" {
__declspec(dllexport) const char* Tracker_ReadFile(const char*, int*);
__declspec(dllexport) bool Tracker_WriteFile(const char*, const char*, int);
__declspec(dllexport) bool Tracker_AppendFile(const char*, const char*, int);
__declspec(dllexport) bool Tracker_IsFile(const char*);
__declspec(dllexport) bool Tracker_IsFolder(const char*);
__declspec(dllexport) bool Tracker_MakeFolder(const char*);
__declspec(dllexport) bool Tracker_DelFile(const char*);
__declspec(dllexport) bool Tracker_DelFolder(const char*);
__declspec(dllexport) const char* Tracker_ListFiles(const char*);
__declspec(dllexport) const char* Tracker_Request(const wchar_t*, const wchar_t*, const char*, int, const wchar_t*, int*);
}

static std::wstring ToWide(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

static std::string ArgStr(lua_State* L, int idx) {
    auto* ci = reinterpret_cast<CallInfo*>(L->ci);
    auto* base = reinterpret_cast<TValue*>(ci->base);
    TValue* v = &base[idx];
    if (v->tt != 2) return "";
    auto* ts = reinterpret_cast<TString*>(v->value);
    return std::string(ts->data, ts->len);
}

static TValue* ArgVal(lua_State* L, int idx) {
    auto* ci = reinterpret_cast<CallInfo*>(L->ci);
    auto* base = reinterpret_cast<TValue*>(ci->base);
    return &base[idx];
}

static void SetRet(lua_State* L, TValue v) {
    auto* ci = reinterpret_cast<CallInfo*>(L->ci);
    auto* base = reinterpret_cast<TValue*>(ci->base);
    base[0] = v;
}

static Closure* ArgClosure(lua_State* L, int idx) {
    TValue* v = ArgVal(L, idx);
    if (v->tt != 6) return nullptr;
    return reinterpret_cast<Closure*>(v->value);
}

static TValue MakeClosureValue(Closure* cl) {
    TValue v{};
    v.value = reinterpret_cast<uint64_t>(cl);
    v.tt = 6;
    return v;
}

static TValue MakeTableValue(LuaTable* t) {
    TValue v{};
    v.value = reinterpret_cast<uint64_t>(t);
    v.tt = 8;
    return v;
}

int DispatchIPC(lua_State* L, const std::string& op,
                const std::string& a1, const std::string& a2) {
    // Filesystem
    if (op == "readfile") { int len = 0; const char* r = Tracker_ReadFile(a1.c_str(), &len);
        if (r) SetRet(L, MakeString(L, r, (size_t)len)); else SetRet(L, MakeNil()); return 1; }
    if (op == "writefile") { SetRet(L, MakeBool(Tracker_WriteFile(a1.c_str(), a2.data(), (int)a2.size()))); return 1; }
    if (op == "appendfile") { SetRet(L, MakeBool(Tracker_AppendFile(a1.c_str(), a2.data(), (int)a2.size()))); return 1; }
    if (op == "isfile") { SetRet(L, MakeBool(Tracker_IsFile(a1.c_str()))); return 1; }
    if (op == "isfolder") { SetRet(L, MakeBool(Tracker_IsFolder(a1.c_str()))); return 1; }
    if (op == "makefolder") { SetRet(L, MakeBool(Tracker_MakeFolder(a1.c_str()))); return 1; }
    if (op == "delfile") { SetRet(L, MakeBool(Tracker_DelFile(a1.c_str()))); return 1; }
    if (op == "delfolder") { SetRet(L, MakeBool(Tracker_DelFolder(a1.c_str()))); return 1; }
    if (op == "listfiles") { const char* r = Tracker_ListFiles(a1.c_str());
        if (r) SetRet(L, MakeString(L, r, strlen(r))); else SetRet(L, MakeString(L, "", 0)); return 1; }

    // Misc
    if (op == "request") {
        int st = 0; std::wstring url = ToWide(a1); std::wstring m = ToWide(a2.empty() ? "GET" : a2);
        const char* r = Tracker_Request(url.c_str(), m.c_str(), "", 0, L"", &st);
        std::string full = std::to_string(st) + "\n" + (r ? r : "");
        SetRet(L, MakeString(L, full.data(), full.size())); return 1;
    }

    // Closures
    if (op == "iscclosure")   { auto* cl = ArgClosure(L, 1); SetRet(L, MakeBool(cl && cl->isC)); return 1; }
    if (op == "islclosure")   { auto* cl = ArgClosure(L, 1); SetRet(L, MakeBool(cl && !cl->isC)); return 1; }
    if (op == "isexecutorclosure") {
        auto* cl = ArgClosure(L, 1); bool ok = false;
        if (cl && cl->isC) {
            uintptr_t fn = reinterpret_cast<uintptr_t>(cl->c.f);
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                reinterpret_cast<LPCWSTR>(fn), &self);
            ok = (self != nullptr);
        }
        SetRet(L, MakeBool(ok)); return 1;
    }
    if (op == "hookfunction") {
        auto* tgt = ArgClosure(L, 1); auto* hk = ArgClosure(L, 2);
        if (!tgt || !hk) { SetRet(L, MakeNil()); return 1; }
        if (tgt->isC) { tgt->c.f = hk->isC ? hk->c.f : nullptr; }
        else { if (hk->isC) { tgt->isC = 1; tgt->c.f = hk->c.f; } else tgt->l.p = hk->l.p; }
        SetRet(L, MakeClosureValue(tgt)); return 1;
    }
    if (op == "restorefunction") { auto* cl = ArgClosure(L, 1); SetRet(L, MakeBool(cl != nullptr)); return 1; }
    if (op == "clonefunction") {
        auto* src = ArgClosure(L, 1);
        if (!src) { SetRet(L, MakeNil()); return 1; }
        auto* dst = reinterpret_cast<Closure*>(AllocMem(L, sizeof(Closure) + 16));
        memcpy(dst, src, sizeof(Closure));
        SetRet(L, MakeClosureValue(dst)); return 1;
    }
    if (op == "getfunctionhash") {
        auto* cl = ArgClosure(L, 1);
        if (!cl) { SetRet(L, MakeNil()); return 1; }
        uint64_t h = 1469598103934665603ULL;
        auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
        if (cl->isC) mix(reinterpret_cast<uint64_t>(cl->c.f));
        else if (cl->l.p) {
            auto* p = cl->l.p; mix(p->sizecode);
            auto* code = reinterpret_cast<Instruction*>(p->code);
            for (int i = 0; i < p->sizecode; ++i) mix(static_cast<uint64_t>(code[i].val));
        }
        char b[32]; snprintf(b, sizeof(b), "%016llx", (unsigned long long)h);
        SetRet(L, MakeString(L, b, strlen(b))); return 1;
    }
    if (op == "checkcaller") { SetRet(L, MakeBool(true)); return 1; }

    // Metatable
    if (op == "getrawmetatable") {
        TValue* v = ArgVal(L, 1);
        if (v->tt == 8) { auto* t = reinterpret_cast<LuaTable*>(v->value);
            if (t->metatable) { SetRet(L, MakeTableValue(t->metatable)); return 1; } }
        SetRet(L, MakeNil()); return 1;
    }
    if (op == "setrawmetatable") {
        TValue* v = ArgVal(L, 1); TValue* mt = ArgVal(L, 2);
        if (v->tt == 8 && mt->tt == 8) {
            reinterpret_cast<LuaTable*>(v->value)->metatable = reinterpret_cast<LuaTable*>(mt->value);
            SetRet(L, MakeBool(true)); return 1;
        }
        SetRet(L, MakeBool(false)); return 1;
    }
    if (op == "isreadonly") {
        TValue* v = ArgVal(L, 1);
        SetRet(L, MakeBool(v->tt == 8 && reinterpret_cast<LuaTable*>(v->value)->readonly)); return 1;
    }
    if (op == "setreadonly") {
        TValue* v = ArgVal(L, 1); bool s = (a2 == "1");
        if (v->tt == 8) reinterpret_cast<LuaTable*>(v->value)->readonly = s;
        SetRet(L, MakeBool(v->tt == 8)); return 1;
    }
    if (op == "getnamecallmethod") {
        if (L->namecall) { auto* ts = reinterpret_cast<TString*>(L->namecall);
            SetRet(L, MakeString(L, ts->data, ts->len)); return 1; }
        SetRet(L, MakeNil()); return 1;
    }

    // Debug
    if (op == "debug_getconstants") {
        auto* cl = ArgClosure(L, 1);
        if (!cl || cl->isC || !cl->l.p) { SetRet(L, MakeNil()); return 1; }
        auto* p = cl->l.p; std::string out;
        TValue* karr = reinterpret_cast<TValue*>(p->k);
        for (int i = 0; i < p->sizek; ++i) {
            TValue* k = &karr[i];
            if (k->tt == 2) { auto* ts = reinterpret_cast<TString*>(k->value); out.append(ts->data, ts->len); }
            else if (k->tt == 3) { double d; memcpy(&d, &k->value, 8); char b[32]; snprintf(b, sizeof(b), "%g", d); out += b; }
            else if (k->tt == 1) out += (k->value ? "true" : "false");
            else out += "nil";
            out += "\n";
        }
        SetRet(L, MakeString(L, out.data(), out.size())); return 1;
    }
    if (op == "debug_getconstant") {
        auto* cl = ArgClosure(L, 1); int idx = atoi(a2.c_str());
        if (!cl || cl->isC || !cl->l.p) { SetRet(L, MakeNil()); return 1; }
        auto* p = cl->l.p; if (idx < 0 || idx >= p->sizek) { SetRet(L, MakeNil()); return 1; }
        TValue* karr = reinterpret_cast<TValue*>(p->k);
        TValue* k = &karr[idx];
        if (k->tt == 2) { auto* ts = reinterpret_cast<TString*>(k->value); SetRet(L, MakeString(L, ts->data, ts->len)); return 1; }
        if (k->tt == 3) { double d; memcpy(&d, &k->value, 8); SetRet(L, MakeNumber(d)); return 1; }
        if (k->tt == 1) { SetRet(L, MakeBool(k->value != 0)); return 1; }
        SetRet(L, MakeNil()); return 1;
    }
    if (op == "debug_setconstant") {
        auto* cl = ArgClosure(L, 1); int idx = atoi(a2.c_str());
        if (!cl || cl->isC || !cl->l.p) { SetRet(L, MakeBool(false)); return 1; }
        auto* p = cl->l.p; if (idx < 0 || idx >= p->sizek) { SetRet(L, MakeBool(false)); return 1; }
        TValue* karr = reinterpret_cast<TValue*>(p->k);
        karr[idx] = MakeString(L, a1.data(), a1.size());
        SetRet(L, MakeBool(true)); return 1;
    }
    if (op == "debug_getstack") {
        auto* ci = reinterpret_cast<CallInfo*>(L->ci);
        if (!ci) { SetRet(L, MakeNil()); return 1; }
        int idx = atoi(a2.c_str());
        auto* base = reinterpret_cast<TValue*>(ci->base);
        TValue* v = &base[idx];
        if (v->tt == 2) { auto* ts = reinterpret_cast<TString*>(v->value); SetRet(L, MakeString(L, ts->data, ts->len)); return 1; }
        if (v->tt == 3) { double d; memcpy(&d, &v->value, 8); SetRet(L, MakeNumber(d)); return 1; }
        SetRet(L, MakeNil()); return 1;
    }
    if (op == "debug_getinfo") { SetRet(L, MakeNil()); return 1; }

    // Environment
    if (op == "getgenv" || op == "getrenv" || op == "getreg") {
        SetRet(L, MakeTableValue(reinterpret_cast<LuaTable*>(L->gt))); return 1;
    }

    SetRet(L, MakeNil()); return 1;
}
