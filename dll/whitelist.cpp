#include "whitelist.hpp"
#include <intrin.h>
#include <tlhelp32.h>
#include <array>
#include <cstddef>
#include <cwchar>
#include <stdexcept>
#include <string>

namespace Whitelisting {
namespace {
HANDLE g_processHandle = nullptr;
DWORD g_processId = 0;
uintptr_t g_moduleBase = 0;
uintptr_t g_mapAddress = 0;

constexpr uintptr_t kGlobalsRva = 0x1140738;
constexpr uintptr_t kMapHashOffset = 0x10;
constexpr uintptr_t kBucketArrayOffset = 0x18;
constexpr uintptr_t kPageSize = 0x1000;
constexpr uintptr_t kMaxUserAddress = 0x7FFFFFFFFFFFULL;
constexpr std::size_t kNodeSize = 0x18;
constexpr std::uint64_t kScannerAcceptedMask = 0x0800000000100000ULL;
constexpr std::uint64_t kEncodedPageKeyMask = 0xD07BB367ADAA1393ULL;

constexpr std::array<unsigned, 13> kMapPointerBitsA = { 3, 11, 15, 21, 25, 31, 32, 34, 36, 43, 46, 59, 62 };
constexpr std::array<unsigned, 22> kMapPointerBitsB = { 3, 5, 6, 10, 11, 12, 13, 18, 24, 27, 30, 37, 40, 43, 45, 46, 48, 51, 54, 56, 59, 61 };
constexpr std::array<unsigned, 9> kMapPointerBitsC = { 2, 4, 17, 24, 32, 33, 38, 42, 43 };
constexpr std::array<unsigned, 35> kPackedBitForPageBit = { 0, 1, 4, 7, 8, 9, 12, 17, 19, 21, 23, 24, 26, 27, 29, 31, 32, 33, 34, 37, 38, 40, 41, 44, 45, 47, 48, 49, 51, 52, 53, 54, 60, 62, 63 };
constexpr std::array<unsigned, 20> kPackedBitForHashBit = { 3, 6, 10, 11, 13, 14, 15, 16, 22, 28, 30, 35, 36, 42, 43, 46, 55, 56, 57, 58 };

std::uint32_t Low32(std::uint64_t value) { return static_cast<std::uint32_t>(value); }

template <std::size_t Count>
constexpr std::uint64_t GatherBits(std::uint64_t value, const std::array<unsigned, Count>& sourceBits) {
    std::uint64_t result = 0;
    for (std::size_t bit = 0; bit < Count; ++bit) result |= ((value >> sourceBits[bit]) & 1ULL) << bit;
    return result;
}
template <std::size_t Count>
constexpr std::uint64_t ScatterBits(std::uint64_t value, const std::array<unsigned, Count>& destinationBits) {
    std::uint64_t result = 0;
    for (std::size_t bit = 0; bit < Count; ++bit) result |= ((value >> bit) & 1ULL) << destinationBits[bit];
    return result;
}
std::uint64_t ReconstructMapPointer(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
    return (GatherBits(a, kMapPointerBitsA) << 4) | (GatherBits(b, kMapPointerBitsB) << 17) | (GatherBits(c, kMapPointerBitsC) << 39);
}
constexpr std::uint64_t EncodePageKey(std::uint64_t pageNumber) { return ScatterBits(pageNumber, kPackedBitForPageBit); }
constexpr std::uint64_t EncodeHashPath(std::uint32_t remainingHash) { return ScatterBits(remainingHash, kPackedBitForHashBit); }

std::uint32_t HashValue(std::uint64_t hashParameter, std::uint64_t pageNumber) {
    std::uint64_t high = 0;
    const auto low = _umul128(hashParameter, pageNumber, &high);
    return Low32(high) ^ Low32(low);
}
std::string Win32Message(const char* operation, DWORD error) {
    return std::string(operation) + " failed with error " + std::to_string(error);
}
void ReadBytes(uintptr_t address, void* buffer, std::size_t size) {
    SIZE_T read = 0;
    if (!ReadProcessMemory(g_processHandle, reinterpret_cast<LPCVOID>(address), buffer, size, &read) || read != size)
        throw std::runtime_error(Win32Message("ReadProcessMemory", GetLastError()));
}
std::uint64_t ReadQword(uintptr_t address) { std::uint64_t v = 0; ReadBytes(address, &v, sizeof(v)); return v; }
std::uint32_t ReadDword(uintptr_t address) { std::uint32_t v = 0; ReadBytes(address, &v, sizeof(v)); return v; }
void WriteBytes(uintptr_t address, const void* data, std::size_t size) {
    SIZE_T written = 0;
    if (!WriteProcessMemory(g_processHandle, reinterpret_cast<LPVOID>(address), data, size, &written) || written != size)
        throw std::runtime_error(Win32Message("WriteProcessMemory", GetLastError()));
}
void LocateMap() {
    const auto globalA = ReadQword(g_moduleBase + kGlobalsRva);
    const auto globalB = ReadQword(g_moduleBase + kGlobalsRva + 8);
    const auto globalC = ReadQword(g_moduleBase + kGlobalsRva + 16);
    g_mapAddress = static_cast<uintptr_t>(ReconstructMapPointer(globalA, globalB, globalC));
    if (g_mapAddress == 0 || g_mapAddress > kMaxUserAddress || (g_mapAddress & 0xFU) != 0)
        throw std::runtime_error("the whitelist map address is invalid");
    ReadQword(g_mapAddress + kMapHashOffset);
}
uintptr_t AllocateNode(std::uint64_t packedKey) {
    const auto node = VirtualAllocEx(g_processHandle, nullptr, kNodeSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!node) throw std::runtime_error(Win32Message("VirtualAllocEx", GetLastError()));
    struct RawNode { std::uint64_t packed; std::uint64_t child0; std::uint64_t child1; } rawNode{packedKey, 0, 0};
    WriteBytes(reinterpret_cast<uintptr_t>(node), &rawNode, sizeof(rawNode));
    return reinterpret_cast<uintptr_t>(node);
}
uintptr_t FindModuleBase(DWORD processId) {
    HANDLE modules = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
    if (modules == INVALID_HANDLE_VALUE) throw std::runtime_error(Win32Message("CreateToolhelp32Snapshot", GetLastError()));
    MODULEENTRY32W module{}; module.dwSize = sizeof(module);
    if (!Module32FirstW(modules, &module)) { auto err = GetLastError(); CloseHandle(modules); throw std::runtime_error(Win32Message("Module32FirstW", err)); }
    uintptr_t base = 0;
    do { if (_wcsicmp(module.szModule, L"RobloxPlayerBeta.dll") == 0) { base = reinterpret_cast<uintptr_t>(module.modBaseAddr); break; } } while (Module32NextW(modules, &module));
    CloseHandle(modules);
    if (base == 0) throw std::runtime_error("RobloxPlayerBeta.dll was not found");
    return base;
}
bool MapIsIdle() { return ReadDword(g_mapAddress) == 0 && ReadDword(g_mapAddress + 4) == 0; }
bool TryWhitelistPage(std::uint64_t pageNumber) {
    if (!MapIsIdle()) return false;
    const auto hashParameter = ReadQword(g_mapAddress + kMapHashOffset);
    const auto hash = HashValue(hashParameter, pageNumber);
    const auto encodedKey = EncodePageKey(pageNumber);
    auto slotAddress = g_mapAddress + kBucketArrayOffset + static_cast<uintptr_t>(hash & 0x7FU) * sizeof(std::uint64_t);
    std::uint32_t remainingHash = hash >> 7;
    for (unsigned depth = 0; depth <= 64; ++depth) {
        const auto node = static_cast<uintptr_t>(ReadQword(slotAddress));
        if (node == 0) {
            const auto packed = encodedKey | EncodeHashPath(remainingHash) | kScannerAcceptedMask;
            const auto newNode = AllocateNode(packed);
            if (!MapIsIdle() || ReadQword(g_mapAddress + kMapHashOffset) != hashParameter || ReadQword(slotAddress) != 0) {
                VirtualFreeEx(g_processHandle, reinterpret_cast<LPVOID>(newNode), 0, MEM_RELEASE);
                return false;
            }
            WriteBytes(slotAddress, &newNode, sizeof(newNode));
            return true;
        }
        const auto stored = ReadQword(node);
        if ((stored & kEncodedPageKeyMask) == encodedKey) {
            if (!MapIsIdle() || ReadQword(g_mapAddress + kMapHashOffset) != hashParameter || ReadQword(slotAddress) != node || ReadQword(node) != stored) return false;
            const auto updated = stored | kScannerAcceptedMask;
            if (updated != stored) WriteBytes(node, &updated, sizeof(updated));
            return true;
        }
        if (depth == 64) throw std::runtime_error("the whitelist tree depth is invalid");
        slotAddress = node + sizeof(std::uint64_t) + static_cast<uintptr_t>(remainingHash & 1U) * sizeof(std::uint64_t);
        remainingHash >>= 1;
    }
    return false;
}
} // namespace

DWORD FindProcess() {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W entry{}; entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot, &entry)) { CloseHandle(snapshot); return 0; }
    do {
        if (_wcsicmp(entry.szExeFile, L"RobloxPlayerBeta.exe") == 0) { auto pid = entry.th32ProcessID; CloseHandle(snapshot); return pid; }
    } while (Process32NextW(snapshot, &entry));
    CloseHandle(snapshot);
    return 0;
}
void Initialize(DWORD processId) {
    Shutdown();
    g_processId = processId;
    g_processHandle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, g_processId);
    if (!g_processHandle) { auto err = GetLastError(); g_processId = 0; throw std::runtime_error(Win32Message("OpenProcess", err)); }
    try { g_moduleBase = FindModuleBase(g_processId); LocateMap(); } catch (...) { Shutdown(); throw; }
}
void Shutdown() noexcept {
    if (g_processHandle) { CloseHandle(g_processHandle); g_processHandle = nullptr; }
    g_processId = 0; g_moduleBase = 0; g_mapAddress = 0;
}
uintptr_t AllocateExecuteReadPage() {
    const auto page = VirtualAllocEx(g_processHandle, nullptr, kPageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!page) throw std::runtime_error(Win32Message("VirtualAllocEx", GetLastError()));
    return reinterpret_cast<uintptr_t>(page);
}
void ReleasePage(uintptr_t PageAddress) noexcept {
    if (PageAddress != 0 && g_processHandle != nullptr) VirtualFreeEx(g_processHandle, reinterpret_cast<LPVOID>(PageAddress), 0, MEM_RELEASE);
}
void WhitelistPage(uintptr_t PageAddress) {
    if (PageAddress == 0 || PageAddress > kMaxUserAddress || (PageAddress & (kPageSize - 1)) != 0)
        throw std::invalid_argument("PageAddress must be page-aligned and non-zero");
    if (g_processHandle == nullptr || g_mapAddress == 0) throw std::runtime_error("the target process is not initialized");
    const auto pageNumber = static_cast<std::uint64_t>(PageAddress >> 12);
    const auto deadline = GetTickCount64() + 5000;
    do {
        if (TryWhitelistPage(pageNumber)) return;
        Sleep(1);
    } while (GetTickCount64() < deadline);
    throw std::runtime_error("the whitelist map remained busy during insertion");
}
} // namespace Whitelisting
