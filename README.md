# Tracker Method

Executor framework per Roblox con iniezione on-demand, UI ImGui "Tracker Workspace", whitelist Hyperion e layer Lua/VM.

## Componenti

- **gui/** — finestra ImGui con Editor, Console, Theme, pulsante **Inject** e **Execute**
- **dll/** — bootstrap differito, `WhitelistWriter`, IPC pipe casuale, funzioni UNC (~40 sUNC / 50 UNC)
- **scripts/** — script di test

## Requisiti

- Windows 10/11 x64
- Visual Studio 2022 (v145) o CMake 3.20+
- Roblox Player installato
- Git submodule `imgui` in `third_party/imgui`

## Build

```bash
git clone --recursive https://github.com/<utente>/TrackerMethod.git
cd TrackerMethod
cmake -B build -A x64
cmake --build build --config Release
