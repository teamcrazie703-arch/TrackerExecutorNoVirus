#pragma once
#include <ctime>
#include <string>
#include <windows.h>

namespace discord_presence {
enum class State { Idle, Injected, Writing, Executing, WaitingRoblox, InjectionFailed, PipeNotReady };
inline State g_state = State::Idle;
inline std::string g_game;
inline void Init(const char*) {}
inline void SetState(State s) { g_state = s; }
inline void SetWriting(bool) {}
inline void Tick() {}
inline void Shutdown() {}
}
