#include "ipc_client.hpp"
#include <TlHelp32.h>
#include <Psapi.h>
#include <filesystem>
#include <vector>
#include <fstream>
#include <cstring>

#pragma comment(lib, "Psapi.lib")

namespace ipc_client {

std::vector<DWORD> FindAllRobloxPids() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;
    PROCESSENTRY32W pe{ sizeof(pe) };
    if (Process32FirstW(snap, &pe)) {
        do {
            if (!_wcsicmp(pe.szExeFile, L"RobloxPlayerBeta.exe") ||
                !_wcsicmp(pe.szExeFile, L"Windows10Universal.exe") ||
                !_wcsicmp(pe.szExeFile, L"RobloxPlayer.exe"))
                pids.push_back(pe.th32ProcessID);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pids;
}

std::wstring GetTrackerDllPath() {
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir(path);
    size_t p = dir.find_last_of(L"\\/");
    if (p != std::wstring::npos) dir.resize(p + 1);
    return dir + L"tracker.dll";
}

bool ModuleLoaded(DWORD pid, const wchar_t* modName) {
    HANDLE hp = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hp) return false;
    HMODULE mods[1024];
    DWORD needed = 0;
    bool found = false;
    if (EnumProcessModules(hp, mods, sizeof(mods), &needed)) {
        for (unsigned i = 0; i < needed / sizeof(HMODULE); ++i) {
            wchar_t name[MAX_PATH]{};
            if (GetModuleBaseNameW(hp, mods[i], name, MAX_PATH) && !_wcsicmp(name, modName)) {
                found = true;
                break;
            }
        }
    }
    CloseHandle(hp);
    return found;
}

static bool ReadFileBytes(const std::wstring& path, std::vector<uint8_t>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    auto sz = f.tellg();
    if (sz <= 0) return false;
    out.resize((size_t)sz);
    f.seekg(0);
    f.read(reinterpret_cast<char*>(out.data()), sz);
    return (bool)f;
}

static uintptr_t RvaToOffset(const IMAGE_NT_HEADERS64* nt, uintptr_t rva) {
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (UINT i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (rva >= sec->VirtualAddress &&
            rva < sec->VirtualAddress + sec->Misc.VirtualSize)
            return rva - sec->VirtualAddress + sec->PointerToRawData;
    }
    return rva;
}

// shellcode x64: chiama DllMain(hModule, DLL_PROCESS_ATTACH, 0)
// RCX = entry, RDX = hModule  →  mov r8,0; mov edx,1; mov rcx,hModule; sub rsp,28h; call entry; add rsp,28h; ret
#pragma pack(push, 1)
struct CallDllMainStub {
    uint8_t  mov_r8_0[3]   = { 0x4D, 0x31, 0xC0 };           // xor r8, r8
    uint8_t  mov_edx_1[5]  = { 0xBA, 0x01, 0x00, 0x00, 0x00 }; // mov edx, 1
    uint8_t  mov_rcx[2]    = { 0x48, 0xB9 };                   // mov rcx, imm64
    uint64_t module_base   = 0;
    uint8_t  sub_rsp[4]    = { 0x48, 0x83, 0xEC, 0x28 };
    uint8_t  mov_rax[2]    = { 0x48, 0xB8 };                   // mov rax, entry
    uint64_t entry         = 0;
    uint8_t  call_rax[2]   = { 0xFF, 0xD0 };
    uint8_t  add_rsp[4]    = { 0x48, 0x83, 0xC4, 0x28 };
    uint8_t  ret           = 0xC3;
};
#pragma pack(pop)

bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    if (!std::filesystem::exists(dllPath)) return false;

    std::vector<uint8_t> file;
    if (!ReadFileBytes(dllPath, file) || file.size() < sizeof(IMAGE_DOS_HEADER))
        return false;

    auto* dos = (IMAGE_DOS_HEADER*)file.data();
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = (IMAGE_NT_HEADERS64*)(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;

    SIZE_T imageSize = nt->OptionalHeader.SizeOfImage;

    HANDLE hp = OpenProcess(
        PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
        FALSE, pid);
    if (!hp) return false;

    void* remote = VirtualAllocEx(hp, nullptr, imageSize,
                                  MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remote) { CloseHandle(hp); return false; }

    // buffer locale dell'immagine mappata
    std::vector<uint8_t> image(imageSize, 0);
    memcpy(image.data(), file.data(), nt->OptionalHeader.SizeOfHeaders);

    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (UINT i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!sec->SizeOfRawData) continue;
        if (sec->PointerToRawData + sec->SizeOfRawData > file.size()) continue;
        if (sec->VirtualAddress + sec->SizeOfRawData > imageSize) continue;
        memcpy(image.data() + sec->VirtualAddress,
               file.data() + sec->PointerToRawData,
               sec->SizeOfRawData);
    }

    // Relocs
    uintptr_t delta = (uintptr_t)remote - nt->OptionalHeader.ImageBase;
    if (delta) {
        auto& relocDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        if (relocDir.Size) {
            auto* reloc = (IMAGE_BASE_RELOCATION*)(image.data() + relocDir.VirtualAddress);
            while (reloc->VirtualAddress && reloc->SizeOfBlock) {
                DWORD count = (reloc->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
                WORD* list = (WORD*)(reloc + 1);
                for (DWORD i = 0; i < count; ++i) {
                    int type = list[i] >> 12;
                    int off  = list[i] & 0xFFF;
                    if (type == IMAGE_REL_BASED_DIR64) {
                        auto* p = (uint64_t*)(image.data() + reloc->VirtualAddress + off);
                        *p += delta;
                    } else if (type == IMAGE_REL_BASED_HIGHLOW) {
                        auto* p = (uint32_t*)(image.data() + reloc->VirtualAddress + off);
                        *p += (uint32_t)delta;
                    }
                }
                reloc = (IMAGE_BASE_RELOCATION*)((uint8_t*)reloc + reloc->SizeOfBlock);
            }
        }
    }

    // Import: risolvi in locale e scrivi VA remote dei moduli già caricati / LoadLibraryW remoto per dipendenze
    auto& impDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (impDir.Size) {
        auto* imp = (IMAGE_IMPORT_DESCRIPTOR*)(image.data() + impDir.VirtualAddress);
        while (imp->Name) {
            char* modName = (char*)(image.data() + imp->Name);
            HMODULE localMod = LoadLibraryA(modName);
            if (!localMod) { VirtualFreeEx(hp, remote, 0, MEM_RELEASE); CloseHandle(hp); return false; }

            // carica lo stesso modulo nel processo remoto
            size_t nameLen = strlen(modName) + 1;
            void* remoteName = VirtualAllocEx(hp, nullptr, nameLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (!remoteName) { VirtualFreeEx(hp, remote, 0, MEM_RELEASE); CloseHandle(hp); return false; }
            WriteProcessMemory(hp, remoteName, modName, nameLen, nullptr);
            auto pLoad = (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryA");
            HANDLE th = CreateRemoteThread(hp, nullptr, 0, pLoad, remoteName, 0, nullptr);
            if (!th) {
                VirtualFreeEx(hp, remoteName, 0, MEM_RELEASE);
                VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
                CloseHandle(hp);
                return false;
            }
            WaitForSingleObject(th, 10000);
            DWORD remoteMod = 0;
            GetExitCodeThread(th, &remoteMod);
            CloseHandle(th);
            VirtualFreeEx(hp, remoteName, 0, MEM_RELEASE);
            if (!remoteMod) {
                VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
                CloseHandle(hp);
                return false;
            }

            auto* thunk = (IMAGE_THUNK_DATA64*)(image.data() + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk));
            auto* iat   = (IMAGE_THUNK_DATA64*)(image.data() + imp->FirstThunk);
            while (thunk->u1.AddressOfData) {
                FARPROC fn = nullptr;
                if (thunk->u1.Ordinal & IMAGE_ORDINAL_FLAG64) {
                    fn = GetProcAddress(localMod, (LPCSTR)(thunk->u1.Ordinal & 0xFFFF));
                } else {
                    auto* ibn = (IMAGE_IMPORT_BY_NAME*)(image.data() + thunk->u1.AddressOfData);
                    fn = GetProcAddress(localMod, ibn->Name);
                }
                // indirizzo locale: su x64 kernel32/user32 stessi base tra processi solo se ASLR uguale — per system DLL di solito ok
                iat->u1.Function = (ULONGLONG)fn;
                ++thunk;
                ++iat;
            }
            ++imp;
        }
    }

    if (!WriteProcessMemory(hp, remote, image.data(), imageSize, nullptr)) {
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }

    // chiama DllMain
    CallDllMainStub stub{};
    stub.module_base = (uint64_t)remote;
    stub.entry = (uint64_t)remote + nt->OptionalHeader.AddressOfEntryPoint;

    void* remoteStub = VirtualAllocEx(hp, nullptr, sizeof(stub),
                                      MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remoteStub) {
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }
    WriteProcessMemory(hp, remoteStub, &stub, sizeof(stub), nullptr);

    HANDLE th = CreateRemoteThread(hp, nullptr, 0,
                                   (LPTHREAD_START_ROUTINE)remoteStub, nullptr, 0, nullptr);
    if (!th) {
        VirtualFreeEx(hp, remoteStub, 0, MEM_RELEASE);
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        return false;
    }
    WaitForSingleObject(th, 15000);
    CloseHandle(th);
    // non liberare remote: la DLL deve restare mappata
    VirtualFreeEx(hp, remoteStub, 0, MEM_RELEASE);
    CloseHandle(hp);
    return true;
}

static HANDLE OpenPipe(DWORD pid) {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    std::wstring marker = std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt";
    for (int i = 0; i < 100; ++i) {
        HANDLE f = CreateFileW(marker.c_str(), GENERIC_READ, FILE_SHARE_READ,
                               nullptr, OPEN_EXISTING, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            wchar_t name[512]{};
            DWORD rd = 0;
            ReadFile(f, name, sizeof(name) - 2, &rd, nullptr);
            CloseHandle(f);
            if (rd >= 2) {
                HANDLE p = CreateFileW(name, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
                if (p != INVALID_HANDLE_VALUE) return p;
            }
        }
        Sleep(100);
    }
    return INVALID_HANDLE_VALUE;
}

bool SendScript(DWORD pid, const std::string& script) {
    HANDLE p = OpenPipe(pid);
    if (p == INVALID_HANDLE_VALUE) return false;
    std::string pkt = "EXEC\n" + script;
    DWORD w = 0;
    BOOL ok = WriteFile(p, pkt.data(), (DWORD)pkt.size(), &w, nullptr);
    CloseHandle(p);
    return ok && w > 0;
}

bool IsInjected(DWORD pid) {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    return std::filesystem::exists(
        std::wstring(tmp) + L"tracker_pipe_" + std::to_wstring(pid) + L".txt");
}

} // namespace ipc_client
