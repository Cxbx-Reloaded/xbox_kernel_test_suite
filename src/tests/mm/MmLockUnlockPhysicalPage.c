#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmLockUnlockPhysicalPage)
{
    TEST_BEGIN();

    // Get a physical page from a contiguous allocation (the kind of memory this is used for)
    PVOID mem = MmAllocateContiguousMemory(PAGE_SIZE);
    GEN_CHECK(mem != NULL, TRUE, "allocation");
    if (mem) {
        // The function takes a physical address, not a page frame number
        PHYSICAL_ADDRESS phys = MmGetPhysicalAddress(mem);

        // Lock the physical page, then unlock it again (balanced)
        MmLockUnlockPhysicalPage(phys, FALSE); // FALSE = lock
        MmLockUnlockPhysicalPage(phys, TRUE); // TRUE = unlock
        GEN_CHECK(MmGetPhysicalAddress(mem), phys, "page not moved");

        MmFreeContiguousMemory(mem);
    }

    if (TEST_IS_FAILED) {
        TEST_END();
    }
    // The lock count lives in the PFN database and no export reports it.
    TEST_SKIP_END("lock state is not observable; only checked that lock and unlock return");
}
