#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

// MmCreateKernelStack(NumberOfBytes, DebuggerThread) returns the stack base (the top, highest address)
// of NumberOfBytes of committed stack below it, with an uncommitted guard page under that. The size is
// passed explicitly (callers such as PsCreateSystemThreadEx pass a page multiple); a size of 0 is not
// used. MmDeleteKernelStack takes the base and the limit (base - NumberOfBytes).
#define TEST_STACK_SIZE (3 * PAGE_SIZE) // 12KB, the usual kernel stack size

TEST_FUNC(MmCreateKernelStack)
{
    TEST_BEGIN();

    // --- Basic stack creation (returns top = highest address) ---
    PVOID stack = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    GEN_CHECK(stack != NULL, TRUE, "stack created");
    if (stack) {
        GEN_CHECK(((ULONG)stack % PAGE_SIZE), 0, "stack base page aligned");
        // Stack top-4 should be valid (first usable DWORD below top)
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - 4), TRUE, "top-4 valid");
        // Non-debugger stacks are in the system region (0xD0000000-0xEFFFFFFF)
        GEN_CHECK((ULONG)stack >= 0xD0000000, TRUE, "in system region");
        GEN_CHECK((ULONG)stack <= 0xF0000000, TRUE, "below system region end");
        // The lowest DWORD of the requested size is committed
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - TEST_STACK_SIZE), TRUE, "bottom of 12KB valid");
        // The page below it is the guard page (not backed)
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - TEST_STACK_SIZE - 4), FALSE, "guard page below stack");
        MmDeleteKernelStack(stack, (PUCHAR)stack - TEST_STACK_SIZE);
    }

    // --- Multiple stacks are distinct ---
    PVOID stack1 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    PVOID stack2 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    GEN_CHECK(stack1 != NULL, TRUE, "stack1 created");
    GEN_CHECK(stack2 != NULL, TRUE, "stack2 created");
    if (stack1 && stack2) {
        GEN_CHECK(stack1 != stack2, TRUE, "stacks are distinct");
    }
    if (stack1) MmDeleteKernelStack(stack1, (PUCHAR)stack1 - TEST_STACK_SIZE);
    if (stack2) MmDeleteKernelStack(stack2, (PUCHAR)stack2 - TEST_STACK_SIZE);

    // --- Larger stack ---
    stack = MmCreateKernelStack(PAGE_SIZE * 8, FALSE);
    GEN_CHECK(stack != NULL, TRUE, "large stack created");
    if (stack) {
        // Larger stack: validate deeper
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - 4), TRUE, "large stack top valid");
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - PAGE_SIZE * 8), TRUE, "large stack deep valid");
        MmDeleteKernelStack(stack, (PUCHAR)stack - PAGE_SIZE * 8);
    }

    // --- DebuggerThread = TRUE (allocates from the devkit memory region 0xB0000000-0xBFFFFFFF) ---
    // That region only exists with the devkit memory layout.
    if (XboxHardwareInfo.Flags & XBOX_HW_FLAG_DEVKIT_KERNEL) {
        stack = MmCreateKernelStack(TEST_STACK_SIZE, TRUE);
        GEN_CHECK(stack != NULL, TRUE, "debug stack created");
        if (stack) {
            GEN_CHECK(MmIsAddressValid((PUCHAR)stack - 4), TRUE, "debug stack valid");
            GEN_CHECK((ULONG)stack >= 0xB0000000, TRUE, "in debugger region");
            GEN_CHECK((ULONG)stack <= 0xC0000000, TRUE, "below debugger region end");
            MmDeleteKernelStack(stack, (PUCHAR)stack - TEST_STACK_SIZE);
        }
    }
    else {
        TEST_SKIP_OPT("debugger stack: no devkit memory region on a retail kernel");
    }

    TEST_END();
}
