#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

// See MmCreateKernelStack.c: the limit passed to MmDeleteKernelStack is base - NumberOfBytes.
#define TEST_STACK_SIZE (3 * PAGE_SIZE)

TEST_FUNC(MmDeleteKernelStack)
{
    TEST_BEGIN();

    // --- Create and delete: the stack pages are unmapped ---
    PVOID stack = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    GEN_CHECK(stack != NULL, TRUE, "stack for delete");
    if (stack) {
        // Write to the stack to prove it was valid
        *((volatile ULONG*)((PUCHAR)stack - 4)) = 0xDEADC0DE;
        MmDeleteKernelStack(stack, (PUCHAR)stack - TEST_STACK_SIZE);
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - 4), FALSE, "top page unmapped");
        GEN_CHECK(MmIsAddressValid((PUCHAR)stack - TEST_STACK_SIZE), FALSE, "bottom page unmapped");
    }

    // --- Delete multiple stacks in reverse order ---
    PVOID s1 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    PVOID s2 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    PVOID s3 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    GEN_CHECK(s1 != NULL && s2 != NULL && s3 != NULL, TRUE, "three stacks created");
    if (s3) MmDeleteKernelStack(s3, (PUCHAR)s3 - TEST_STACK_SIZE);
    if (s2) MmDeleteKernelStack(s2, (PUCHAR)s2 - TEST_STACK_SIZE);
    if (s1) MmDeleteKernelStack(s1, (PUCHAR)s1 - TEST_STACK_SIZE);
    if (s1) {
        GEN_CHECK(MmIsAddressValid((PUCHAR)s1 - 4), FALSE, "reverse order: last deleted unmapped");
    }

    // --- Delete in creation order ---
    s1 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    s2 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    if (s1) MmDeleteKernelStack(s1, (PUCHAR)s1 - TEST_STACK_SIZE);
    if (s2) MmDeleteKernelStack(s2, (PUCHAR)s2 - TEST_STACK_SIZE);
    if (s2) {
        GEN_CHECK(MmIsAddressValid((PUCHAR)s2 - 4), FALSE, "forward order: last deleted unmapped");
    }

    // --- Create after delete (recycling) ---
    stack = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
    if (stack) {
        MmDeleteKernelStack(stack, (PUCHAR)stack - TEST_STACK_SIZE);
        PVOID stack2 = MmCreateKernelStack(TEST_STACK_SIZE, FALSE);
        GEN_CHECK(stack2 != NULL, TRUE, "create after delete works");
        if (stack2) MmDeleteKernelStack(stack2, (PUCHAR)stack2 - TEST_STACK_SIZE);
    }

    // --- NULL pointer ---
    // SKIP: MmDeleteKernelStack(NULL) likely dereferences the pointer to
    // find the base address, causing an access violation.

    TEST_END();
}
