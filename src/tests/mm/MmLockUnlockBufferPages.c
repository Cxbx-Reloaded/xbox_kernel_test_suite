#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmLockUnlockBufferPages)
{
    TEST_BEGIN();

    // Allocate memory, lock it, unlock it
    PVOID mem = MmAllocateSystemMemory(PAGE_SIZE, PAGE_READWRITE);
    GEN_CHECK(mem != NULL, TRUE, "allocation");
    if (mem) {
        // Lock the pages, then unlock them again (balanced)
        MmLockUnlockBufferPages(mem, PAGE_SIZE, FALSE); // FALSE = lock
        MmLockUnlockBufferPages(mem, PAGE_SIZE, TRUE); // TRUE = unlock
        GEN_CHECK(MmIsAddressValid(mem), TRUE, "pages still mapped");

        MmFreeSystemMemory(mem, PAGE_SIZE);
    }

    if (TEST_IS_FAILED) {
        TEST_END();
    }
    // The lock count lives in the PFN database and no export reports it.
    TEST_SKIP_END("lock state is not observable; only checked that lock and unlock return");
}
