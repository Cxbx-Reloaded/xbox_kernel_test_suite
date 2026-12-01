#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmDbgReleaseAddress)
{
    TEST_BEGIN();

    // Debug-kernel export: retail kernels have no devkit memory region (and may not resolve the
    // import at all), so run it only on a devkit kernel.
    if (!(XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) || (void*)MmDbgReleaseAddress == NULL) {
        TEST_SKIP_END("devkit kernel only");
    }
    // MmDbgReleaseAddress restores the PTE that MmDbgWriteCheck saved in Opaque (the debugger makes a
    // read-only page writable to plant a breakpoint). Both run at DISPATCH_LEVEL or above.
    PVOID mem = MmAllocateSystemMemory(PAGE_SIZE, PAGE_READONLY);
    GEN_CHECK(mem != NULL, TRUE, "read-only allocation");
    if (mem) {
        HARDWARE_PTE opaque;
        RtlZeroMemory(&opaque, sizeof(opaque));
        KIRQL old_irql = KeRaiseIrqlToDpcLevel();
        PVOID result = MmDbgWriteCheck(mem, &opaque);
        KfLowerIrql(old_irql);
        ULONG protect_during = MmQueryAddressProtect(mem);
        old_irql = KeRaiseIrqlToDpcLevel();
        MmDbgReleaseAddress(mem, &opaque);
        KfLowerIrql(old_irql);
        ULONG protect_after = MmQueryAddressProtect(mem);

        GEN_CHECK(result, mem, "write check returns the address");
        GEN_CHECK(protect_during & (PAGE_READWRITE | PAGE_READONLY), PAGE_READWRITE, "writable during check");
        GEN_CHECK(protect_after & (PAGE_READWRITE | PAGE_READONLY), PAGE_READONLY, "read-only after release");
        MmFreeSystemMemory(mem, PAGE_SIZE);
    }

    TEST_END();
}
