#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmDbgQueryAvailablePages)
{
    TEST_BEGIN();

    // Debug-kernel export: retail kernels have no devkit memory region (and may not resolve the
    // import at all), so run it only on a devkit kernel.
    if (!(XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) || (void*)MmDbgQueryAvailablePages == NULL) {
        TEST_SKIP_END("devkit kernel only");
    }
    ULONG pages = MmDbgQueryAvailablePages();
    // needs hardware: the free page count of the devkit region at this point
    GEN_INFO(pages, "available debugger pages");

    // Allocating one debugger page lowers the count by one, freeing it restores it
    PVOID mem = MmDbgAllocateMemory(PAGE_SIZE, PAGE_READWRITE);
    if (mem) {
        ULONG pages_after = MmDbgQueryAvailablePages();
        MmDbgFreeMemory(mem, PAGE_SIZE);
        ULONG pages_freed = MmDbgQueryAvailablePages();
        GEN_CHECK(pages - pages_after, 1, "one page fewer after allocation");
        GEN_CHECK(pages_freed, pages, "count restored after free");
    }

    TEST_END();
}
