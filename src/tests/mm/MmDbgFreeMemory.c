#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmDbgFreeMemory)
{
    TEST_BEGIN();

    // Debug-kernel export: retail kernels have no devkit memory region (and may not resolve the
    // import at all), so run it only on a devkit kernel.
    if (!(XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) || (void*)MmDbgFreeMemory == NULL) {
        TEST_SKIP_END("devkit kernel only");
    }
    PVOID mem = MmDbgAllocateMemory(PAGE_SIZE, PAGE_READWRITE);
    GEN_CHECK(mem != NULL, TRUE, "dbg allocation");
    if (mem) {
        // Returns the number of pages freed, like MmFreeSystemMemory
        ULONG pages_freed = MmDbgFreeMemory(mem, PAGE_SIZE);
        GEN_CHECK(pages_freed, 1, "freed 1 page");
        GEN_CHECK(MmIsAddressValid(mem), FALSE, "freed page unmapped");
    }

    TEST_END();
}
