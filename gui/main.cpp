#include <Windows.h>
#include <TlHelp32.h>
#include <d3d11.h>
#include <dxgi.h>
#include <string>
#include <vector>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "ui.hpp"

static ID3D11Device* gDevice = nullptr;
static ID3D11DeviceContext* gCtx = nullptr;
static IDXGISwapChain* gSwap = nullptr;
static ID3D11RenderTargetView* gRTV = nullptr;
static TrackerUI gUI;

static std::vector<DWORD> FindAllRobloxPids() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;
    PROCESSENTRY32W e{ sizeof(e) };
    if (Process32FirstW(snap, &e)) {
        do {
            if (_wcsicmp(e.szExeFile, L"RobloxPlayerBeta.exe") == 0)
                pids.push_back(e.th32ProcessID);
        } while (Process32NextW(snap, &e));
    }
    CloseHandle(snap);
    return pids;
}

static DWORD FindRobloxPid() {
    auto pids = FindAllRobloxPids();
    return pids.empty() ? 0 : pids[0];
}

static std::wstring GetTrackerDllPath() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir(exePath);
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir.resize(pos + 1);
    return dir + L"tracker.dll";
}

static bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) return false;
    SIZE_T sz = (dllPath.size() + 1) * sizeof(wchar_t);
    void* mem = VirtualAllocEx(hProc, nullptr, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) { CloseHandle(hProc); return false; }
    WriteProcessMemory(hProc, mem, dllPath.c_str(), sz, nullptr);
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto fn = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(k32, "LoadLibraryW"));
    HANDLE th = CreateRemoteThread(hProc, nullptr, 0, fn, mem, 0, nullptr);
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    VirtualFreeEx(hProc, mem, 0, MEM_RELEASE);
    CloseHandle(hProc);
    return true;
}

static HANDLE OpenPipeForPid(DWORD pid) {
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring f = std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";
    HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE;
    wchar_t name[256]{}; DWORD rd = 0;
    ReadFile(h, name, sizeof(name) - 2, &rd, nullptr);
    CloseHandle(h);
    return CreateFileW(name, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
}

static bool SendScriptToPid(DWORD pid, const std::string& src) {
    HANDLE p = OpenPipeForPid(pid);
    if (p == INVALID_HANDLE_VALUE) return false;
    std::string msg = "EXEC\n" + src;
    DWORD wr = 0; WriteFile(p, msg.data(), (DWORD)msg.size(), &wr, nullptr);
    CloseHandle(p);
    return true;
}

LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProc(h, m, w, l);
}

static void CreateRTV() {
    ID3D11Texture2D* back = nullptr;
    gSwap->GetBuffer(0, IID_PPV_ARGS(&back));
    gDevice->CreateRenderTargetView(back, nullptr, &gRTV);
    back->Release();
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0, 0, hInst,
        nullptr, nullptr, nullptr, nullptr, L"TrackerUI", nullptr };
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(L"TrackerUI", L"Tracker Workspace",
        WS_OVERLAPPEDWINDOW, 100, 100, 1000, 560, nullptr, nullptr, hInst, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd; sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &gSwap, &gDevice, nullptr, &gCtx);
    CreateRTV();
    ShowWindow(hwnd, SW_SHOWDEFAULT); UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(gDevice, gCtx);

    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg); DispatchMessage(&msg);
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        gUI.Draw();

        if (gUI.injectRequested) {
            gUI.injectRequested = false;
            DWORD pid = FindRobloxPid();
            if (!pid) gUI.consoleLog += "[-] RobloxPlayerBeta.exe non trovato\n";
            else if (InjectDll(pid, GetTrackerDllPath())) {
                gUI.attached = true;
                gUI.consoleLog += "[+] DLL iniettata nel PID " + std::to_string(pid) + "\n";
            } else gUI.consoleLog += "[-] Iniezione fallita\n";
        }

        if (gUI.executeRequested) {
            gUI.executeRequested = false;
            DWORD pid = FindRobloxPid();
            if (!pid) gUI.consoleLog += "[-] Roblox non trovato\n";
            else if (SendScriptToPid(pid, gUI.scriptBuf))
                gUI.consoleLog += "[+] Script inviato alla DLL\n";
            else
                gUI.consoleLog += "[-] Impossibile aprire il pipe (DLL pronta?)\n";
        }

        if (gUI.injectAllRequested) {
            gUI.injectAllRequested = false;
            auto pids = FindAllRobloxPids();
            int ok = 0;
            for (DWORD pid : pids) if (InjectDll(pid, GetTrackerDllPath())) ok++;
            gUI.consoleLog += "[+] Iniettato in " + std::to_string(ok) + "/" + std::to_string(pids.size()) + " istanze\n";
            gUI.attached = ok > 0;
        }

        if (gUI.executeAllRequested) {
            gUI.executeAllRequested = false;
            auto pids = FindAllRobloxPids();
            int ok = 0;
            for (DWORD pid : pids) if (SendScriptToPid(pid, gUI.scriptBuf)) ok++;
            gUI.consoleLog += "[+] Script inviato a " + std::to_string(ok) + "/" + std::to_string(pids.size()) + " istanze\n";
        }

        ImGui::Render();
        float col[4] = { 0.08f, 0.07f, 0.12f, 1.0f };
        gCtx->OMSetRenderTargets(1, &gRTV, nullptr);
        gCtx->ClearRenderTargetView(gRTV, col);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        gSwap->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    return 0;
}
