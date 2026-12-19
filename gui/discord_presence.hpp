#pragma once
#include <ctime>
#include <string>
#include <windows.h>

#if __has_include("discord_rpc.h")
#include "discord_rpc.h"
#define HAS_DISCORD_RPC 1
#else
#define HAS_DISCORD_RPC 0
#endif

namespace discord_presence {

enum class State {
    Idle, Injected, Writing, Executing, WaitingRoblox, InjectionFailed, PipeNotReady
};

inline State g_state = State::Idle;
inline std::string g_game;

inline std::string GetRobloxTitle() {
    HWND hwnd = FindWindowW(L"WINDOWSCLIENT", nullptr);
    if (!hwnd) hwnd = FindWindowW(nullptr, L"Roblox");
    if (!hwnd) return "";
    wchar_t buf[256]{};
    GetWindowTextW(hwnd, buf, 256);
    char m[512]{};
    WideCharToMultiByte(CP_UTF8, 0, buf, -1, m, sizeof(m), nullptr, nullptr);
    std::string s(m);
    auto pos = s.rfind(" - Roblox");
    if (pos != std::string::npos) s.resize(pos);
    return s;
}

inline const char* StateText(State s) {
    switch (s) {
        case State::Idle:            return "Idle";
        case State::Injected:        return "Injected in Roblox";
        case State::Writing:         return "Writing a script";
        case State::Executing:       return "Executing script";
        case State::WaitingRoblox:   return "Waiting for Roblox";
        case State::InjectionFailed: return "Injection failed";
        case State::PipeNotReady:    return "Pipe not ready";
    }
    return "Idle";
}

inline void Update() {
#if HAS_DISCORD_RPC
    static const time_t start = std::time(nullptr);
    DiscordRichPresence p{};
    p.details = g_game.empty() ? "Astrix" : g_game.c_str();
    p.state = StateText(g_state);
    p.startTimestamp = start;
    p.largeImageKey = "astrix_logo";
    p.largeImageText = "Astrix";
    p.smallImageKey = "roblox";
    p.smallImageText = "Roblox";
    Discord_UpdatePresence(&p);
#endif
}

inline void Init(const char* appId) {
#if HAS_DISCORD_RPC
    DiscordEventHandlers h{};
    h.ready = [](const DiscordUser*) {};
    h.errored = [](int, const char*) {};
    Discord_Initialize(appId, &h, 1, nullptr);
    g_game = GetRobloxTitle();
    g_state = State::Idle;
    Update();
#endif
}

inline void SetState(State s) { g_state = s; g_game = GetRobloxTitle(); Update(); }
inline void SetWriting(bool w) { if (w) g_state = State::Writing; else if (g_state == State::Writing) g_state = State::Idle; Update(); }
inline void Tick() {
#if HAS_DISCORD_RPC
    Discord_RunCallbacks();
#endif
}
inline void Shutdown() {
#if HAS_DISCORD_RPC
    Discord_ClearPresence();
    Discord_Shutdown();
#endif
}

}
