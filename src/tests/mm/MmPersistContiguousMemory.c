#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmPersistContiguousMemory)
{
    TEST_BEGIN();

    // Allocate contiguous memory and mark as persistent
    PVOID mem = MmAllocateContiguousMemory(PAGE_SIZE);
    GEN_CHECK(mem != NULL, TRUE, "allocation");
    if (mem) {
        // Mark as persistent (survives a quick reboot), then undo it at once: the mark must not
        // outlive the test, the page is freed below.
        MmPersistContiguousMemory(mem, PAGE_SIZE, TRUE);
        MmPersistContiguousMemory(mem, PAGE_SIZE, FALSE);

        // The persist flag lives in the PTE and no export reports it.
        GEN_CHECK(MmIsAddressValid(mem), TRUE, "page still mapped after persist/unpersist");

        MmFreeContiguousMemory(mem);
    }

    if (TEST_IS_FAILED) {
        TEST_END();
    }
    TEST_SKIP_END("persist state is not observable; only checked that persist and undo return");
}
