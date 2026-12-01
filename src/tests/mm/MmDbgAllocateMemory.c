#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmDbgAllocateMemory)
{
    TEST_BEGIN();

    // Debug-kernel export: retail kernels have no devkit memory region (and may not resolve the
    // import at all), so run it only on a devkit kernel.
    if (!(XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) || (void*)MmDbgAllocateMemory == NULL) {
        TEST_SKIP_END("devkit kernel only");
    }
    PVOID mem = MmDbgAllocateMemory(PAGE_SIZE, PAGE_READWRITE);
    GEN_CHECK(mem != NULL, TRUE, "dbg allocation");
    if (mem) {
        BOOLEAN is_valid = MmIsAddressValid(mem);
        GEN_CHECK(is_valid, TRUE, "dbg memory valid");
        // Debugger memory comes from the devkit region (0xB0000000-0xBFFFFFFF)
        GEN_CHECK((ULONG)mem >= 0xB0000000 && (ULONG)mem < 0xC0000000, TRUE, "in debugger region");
        *(volatile ULONG*)mem = 0xDBDBDBDB;
        GEN_CHECK(*(volatile ULONG*)mem, 0xDBDBDBDB, "dbg memory writable");
        MmDbgFreeMemory(mem, PAGE_SIZE);
    }

    TEST_END();
}
