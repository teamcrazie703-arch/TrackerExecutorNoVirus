#include <Windows.h>
#include <string>
#include <random>
#include <thread>
#include <cstring>
#include "luau_0751.hpp"
#include "offsets.hpp"

extern int DispatchIPC(lua_State*, const std::string&, const std::string&, const std::string&);
extern bool InjectGlobalCFunction(lua_State*, const char*, void*);

static std::wstring g_pipeName;
static HANDLE g_pipe = INVALID_HANDLE_VALUE;
static lua_State* g_state = nullptr;

static std::wstring RandomPipeName() {
    std::mt19937 rng((unsigned)GetTickCount64() ^ GetCurrentProcessId());
    std::wstring n = L"\\\\.\\pipe\\";
    const wchar_t* c = L"abcdefghijklmnopqrstuvwxyz0123456789";
    for (int i = 0; i < 24; ++i) n += c[rng() % 36];
    return n;
}

static std::string ArgStr(lua_State* L, int idx) {
    auto* ci = reinterpret_cast<CallInfo*>(L->ci);
    auto* base = reinterpret_cast<TValue*>(ci->base);
    TValue* v = &base[idx];
    if (v->tt != 2) return "";
    auto* ts = reinterpret_cast<TString*>(v->value);
    return std::string(ts->data, ts->len);
}

static int LuaIPC(lua_State* L) {
    std::string op = ArgStr(L, 0), a1 = ArgStr(L, 1), a2 = ArgStr(L, 2);
    return DispatchIPC(L, op, a1, a2);
}

static void PipeLoop() {
    while (true) {
        if (ConnectNamedPipe(g_pipe, nullptr)) {
            char buf[65536]; DWORD rd = 0;
            if (ReadFile(g_pipe, buf, sizeof(buf) - 1, &rd, nullptr) && rd > 0) {
                buf[rd] = 0;
                if (strncmp(buf, "EXEC\n", 5) == 0 && g_state) {
                    using fn_load = void* (*)(lua_State*, const char*, size_t, const char*, void*);
                    using fn_call = void (*)(lua_State*, int, int);
                    auto load = reinterpret_cast<fn_load>(offsets::Luau::LuaVMLoad);
                    auto call = reinterpret_cast<fn_call>(offsets::luad_call);
                    void* cl = load(g_state, buf + 5, rd - 5, "@user", nullptr);
                    if (cl) call(g_state, 0, 0);
                }
            }
            DisconnectNamedPipe(g_pipe);
        }
    }
}

void SetupIPC(lua_State* L) {
    g_state = L;
    g_pipeName = RandomPipeName();
    g_pipe = CreateNamedPipeW(g_pipeName.c_str(),
        PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE,
        PIPE_UNLIMITED_INSTANCES, 65536, 65536, 0, nullptr);

    InjectGlobalCFunction(L, "ipc", reinterpret_cast<void*>(LuaIPC));
    std::thread(PipeLoop).detach();

    DWORD pid = GetCurrentProcessId();
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring f = std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";
    HANDLE h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr; WriteFile(h, g_pipeName.c_str(), (DWORD)(g_pipeName.size() * sizeof(wchar_t)), &wr, nullptr);
        CloseHandle(h);
    }
}
