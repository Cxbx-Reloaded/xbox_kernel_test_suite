#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(AvGetSavedDataAddress)
{
    TEST_BEGIN();

    // The address at start depends on how the console booted (the boot animation leaves one),
    // so it is only reported (in verbose mode), then restored at the end.
    PVOID original = AvGetSavedDataAddress();
    if (TEST_VERBOSE) {
        print("  saved data address at start = 0x%08X", (ULONG)original);
    }

    // Get returns what set stored.
    DWORD dummy_data = 0xABCDEF01;
    AvSetSavedDataAddress(&dummy_data);
    GEN_CHECK(AvGetSavedDataAddress(), ==, (PVOID)&dummy_data, "dummy_data_address");

    AvSetSavedDataAddress(original);
    GEN_CHECK(AvGetSavedDataAddress(), ==, original, "restored");

    TEST_END();
}
