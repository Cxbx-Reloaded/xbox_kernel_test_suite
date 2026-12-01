#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmDbgWriteCheck)
{
    TEST_BEGIN();

    // Debug-kernel export: retail kernels have no devkit memory region (and may not resolve the
    // import at all), so run it only on a devkit kernel.
    if (!(XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) || (void*)MmDbgWriteCheck == NULL) {
        TEST_SKIP_END("devkit kernel only");
    }
    // MmDbgWriteCheck makes VirtualAddress writable for the debugger and returns it (NULL for an
    // invalid address); the previous PTE goes to Opaque for MmDbgReleaseAddress. Both run at
    // DISPATCH_LEVEL or above.
    PVOID mem = MmAllocateSystemMemory(PAGE_SIZE, PAGE_READWRITE);
    GEN_CHECK(mem != NULL, TRUE, "allocation");
    if (mem) {
        HARDWARE_PTE opaque;
        RtlZeroMemory(&opaque, sizeof(opaque));
        KIRQL old_irql = KeRaiseIrqlToDpcLevel();
        PVOID result = MmDbgWriteCheck(mem, &opaque);
        MmDbgReleaseAddress(mem, &opaque);
        KfLowerIrql(old_irql);
        GEN_CHECK(result, mem, "writable memory passes check");
        MmFreeSystemMemory(mem, PAGE_SIZE);
    }

    TEST_END();
}
