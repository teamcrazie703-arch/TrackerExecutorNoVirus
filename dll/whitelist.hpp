#pragma once
#include <Windows.h>
#include <cstdint>

namespace Whitelisting {
    DWORD FindProcess();
    void Initialize(DWORD processId);
    void Shutdown() noexcept;
    uintptr_t AllocateExecuteReadPage();
    void ReleasePage(uintptr_t pageAddress) noexcept;
    void WhitelistPage(uintptr_t pageAddress);
}
