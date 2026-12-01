#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmClaimGpuInstanceMemory)
{
    TEST_BEGIN();

    // MmClaimGpuInstanceMemory releases the NV2A instance memory beyond NumberOfBytes and returns the
    // top of the instance memory; NumberOfPaddingBytes is always written. Only the query form is used:
    // NumberOfBytes = MAXULONG_PTR changes nothing (nboxkrnl, Cxbx-Reloaded). Any other size (also 0)
    // would free instance memory the running NV2A still uses, and cannot be undone.
    SIZE_T padding = 0xCCCCCCCC;
    PVOID instance_top = MmClaimGpuInstanceMemory((SIZE_T)~0, &padding);
    GEN_CHECK(instance_top != NULL, TRUE, "returns non-zero");
    GEN_CHECK(padding != 0xCCCCCCCC, TRUE, "padding written");
    // needs hardware: nboxkrnl and Cxbx-Reloaded return 0x10000 padding bytes on Xbox consoles and
    // the contiguous address of the top of memory minus the padding
    GEN_INFO(padding, "NumberOfPaddingBytes");
    GEN_INFO((ULONG)instance_top, "instance memory top");

    TEST_END();
}
