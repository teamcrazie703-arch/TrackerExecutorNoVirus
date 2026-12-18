#pragma once
#include "imgui.h"
#include <vector>
#include <string>
#include <cstring>
#include <Windows.h>
#include <TlHelp32.h>

inline std::vector<DWORD> FindAllRobloxPids() {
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

struct TrackerUI {
    int tab = 0;
    bool attached = false;
    bool injectRequested = false;
    bool executeRequested = false;
    bool injectAllRequested = false;
    bool executeAllRequested = false;

    char scriptBuf[8192] = {
        "-- Tracker / Workspace\n"
        "-- Demo file, read-only\n\n"
        "local project = {\n"
        "  name = \"Tracker UI\",\n"
        "  theme = \"Night\",\n"
        "  mode = \"preview\"\n"
        "}\n"
    };

    std::string consoleLog;
    ImVec4 accent = ImVec4(0.56f, 0.44f, 0.93f, 1.0f);
    std::vector<DWORD> pids;

    void ApplyTheme() {
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowRounding = 8.0f; s.FrameRounding = 6.0f;
        s.Colors[ImGuiCol_WindowBg]      = ImVec4(0.08f, 0.07f, 0.12f, 1.0f);
        s.Colors[ImGuiCol_ChildBg]       = ImVec4(0.11f, 0.09f, 0.16f, 1.0f);
        s.Colors[ImGuiCol_Border]        = ImVec4(0.22f, 0.18f, 0.32f, 1.0f);
        s.Colors[ImGuiCol_Header]        = accent;
        s.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.62f, 0.50f, 0.98f, 1.0f);
        s.Colors[ImGuiCol_Button]        = accent;
        s.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.62f, 0.50f, 0.98f, 1.0f);
    }

    void Draw() {
        ApplyTheme();
        ImGui::SetNextWindowSize(ImVec2(980, 540), ImGuiCond_FirstUseEver);
        ImGui::Begin("Tracker Workspace", nullptr,
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);

        ImGui::TextColored(accent, "Tracker Workspace");
        ImGui::SameLine(ImGui::GetWindowWidth() - 70);
        ImGui::TextDisabled("● ● ●");
        ImGui::Separator();

        ImGui::BeginChild("Sidebar", ImVec2(170, 0), true);
        ImGui::TextDisabled("WORKSPACE");
        ImGui::Spacing();
        if (ImGui::Selectable("<> Editor",  tab == 0)) tab = 0;
        if (ImGui::Selectable(" > Console", tab == 1)) tab = 1;
        if (ImGui::Selectable(" ~ Theme",   tab == 2)) tab = 2;
        ImGui::Spacing(); ImGui::Separator();
        ImGui::TextDisabled("Local project");
        ImGui::EndChild();
        ImGui::SameLine();

        ImGui::BeginChild("Main", ImVec2(0, 0), false);

        if (ImGui::Button(attached ? "Injected" : "Inject", ImVec2(120, 32))) {
            if (!attached) injectRequested = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Execute", ImVec2(120, 32))) {
            if (!attached) consoleLog += "[!] Roblox non agganciato\n";
            else executeRequested = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Refresh PIDs", ImVec2(120, 32))) {
            pids = FindAllRobloxPids();
            consoleLog += "[i] PIDs: " + std::to_string(pids.size()) + "\n";
        }
        ImGui::SameLine();
        if (ImGui::Button("Inject All", ImVec2(120, 32))) injectAllRequested = true;
        ImGui::SameLine();
        if (ImGui::Button("Execute All", ImVec2(120, 32))) executeAllRequested = true;

        ImGui::TextDisabled(attached ? "DLL iniettata" : "Premi Inject per caricare la DLL");
        ImGui::Separator();

        if (tab == 0) {
            ImGui::Text("preview.lua");
            ImGui::SameLine(ImGui::GetWindowWidth() - 60);
            ImGui::TextDisabled("LUA");
            ImGui::Separator();
            ImGui::BeginChild("EditorArea", ImVec2(0, -44), true);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.55f, 0.65f, 1.0f));
            int lines = 1;
            for (char* p = scriptBuf; *p; ++p) if (*p == '\n') ++lines;
            std::string nums;
            for (int i = 1; i <= lines; ++i) { nums += std::to_string(i); nums += "\n"; }
            ImGui::TextUnformatted(nums.c_str());
            ImGui::PopStyleColor();
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            ImGui::InputTextMultiline("##code", scriptBuf, sizeof(scriptBuf),
                ImVec2(0, 0), ImGuiInputTextFlags_AllowTabInput);
            ImGui::PopItemWidth();
            ImGui::EndChild();
        } else if (tab == 1) {
            ImGui::Text("Console"); ImGui::Separator();
            ImGui::BeginChild("ConsoleArea", ImVec2(0, -44), true);
            ImGui::TextWrapped("%s", consoleLog.c_str());
            ImGui::EndChild();
            if (ImGui::Button("Clear", ImVec2(100, 28))) consoleLog.clear();
        } else {
            ImGui::Text("Theme"); ImGui::Separator();
            if (ImGui::Button("Night", ImVec2(100, 28))) accent = ImVec4(0.56f, 0.44f, 0.93f, 1.0f);
        }

        ImGui::EndChild();
        ImGui::End();
    }
};
