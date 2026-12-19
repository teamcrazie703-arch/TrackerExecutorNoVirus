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
static TValue MakeClosureValue(Closure* cl) { TValue v{}; v.value = reinterpret_cast<uint64_t>(cl); v.tt = 6; return v; }
static TValue MakeTableValue(LuaTable* t) { TValue v{}; v.value = reinterpret_cast<uint64_t>(t); v.tt = 8; return v; }

int DispatchIPC(lua_State* L, const std::string& op, const std::string& a1, const std::string& a2) {
    if (op == "readfile") { int len=0; const char* r=Tracker_ReadFile(a1.c_str(),&len);
        SetRet(L, r?MakeString(L,r,(size_t)len):MakeNil()); return 1; }
    if (op == "writefile") { SetRet(L, MakeBool(Tracker_WriteFile(a1.c_str(),a2.data(),(int)a2.size()))); return 1; }
    if (op == "appendfile") { SetRet(L, MakeBool(Tracker_AppendFile(a1.c_str(),a2.data(),(int)a2.size()))); return 1; }
    if (op == "isfile") { SetRet(L, MakeBool(Tracker_IsFile(a1.c
