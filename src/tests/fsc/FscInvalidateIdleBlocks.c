#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(FscInvalidateIdleBlocks)
{
    TEST_BEGIN();

    // --- Basic and repeated calls return (no observable result besides the cache size) ---
    FscInvalidateIdleBlocks();
    FscInvalidateIdleBlocks();
    FscInvalidateIdleBlocks();
    FscInvalidateIdleBlocks();

    // --- Cache size unchanged (invalidation frees content, not capacity) ---
    ULONG before = FscGetCacheSize();
    FscInvalidateIdleBlocks();
    ULONG after = FscGetCacheSize();
    GEN_CHECK(before, after, "cache capacity unchanged");

    // --- Calling after set doesn't crash ---
    ULONG orig = FscGetCacheSize();
    GEN_CHECK(FscSetCacheSize(orig), STATUS_SUCCESS, "set same size");
    FscInvalidateIdleBlocks();
    GEN_CHECK(FscGetCacheSize(), orig, "still correct after set+invalidate");

    TEST_END();
}
