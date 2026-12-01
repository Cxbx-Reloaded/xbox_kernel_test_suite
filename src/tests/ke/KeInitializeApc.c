#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

static VOID NTAPI dummy_kernel_routine(
    PKAPC Apc,
    PKNORMAL_ROUTINE *NormalRoutine,
    PVOID *NormalContext,
    PVOID *SystemArgument1,
    PVOID *SystemArgument2)
{
    (void)Apc; (void)NormalRoutine; (void)NormalContext;
    (void)SystemArgument1; (void)SystemArgument2;
}

TEST_FUNC(KeInitializeApc)
{
    TEST_BEGIN();

    KAPC apc;
    PKTHREAD thread = KeGetCurrentThread();

    // --- Kernel APC without normal routine ---
    memset(&apc, 0xCC, sizeof(apc));
    KeInitializeApc(
        &apc,
        thread,
        dummy_kernel_routine,
        NULL,  // RundownRoutine
        NULL,  // NormalRoutine
        KernelMode,
        NULL   // NormalContext
    );

    GEN_CHECK(apc.Type, 18, "type is ApcObject (18, as in NT)");
    GEN_CHECK(apc.Inserted, FALSE, "not inserted");
    GEN_CHECK(apc.ApcMode, KernelMode, "kernel mode");
    GEN_CHECK(apc.Thread, thread, "thread set");
    GEN_CHECK(apc.KernelRoutine == dummy_kernel_routine, TRUE, "routine set");
    GEN_CHECK(apc.RundownRoutine == NULL, TRUE, "no rundown routine");
    GEN_CHECK(apc.NormalRoutine == NULL, TRUE, "no normal routine");
    GEN_CHECK(apc.NormalContext == NULL, TRUE, "no normal context");

    // --- Without a normal routine the APC is forced to kernel mode and the
    //     normal context is ignored (NT KeInitializeApc semantics) ---
    memset(&apc, 0xCC, sizeof(apc));
    KeInitializeApc(&apc, thread, dummy_kernel_routine, NULL, NULL, UserMode, (PVOID)0x1234);
    GEN_CHECK(apc.ApcMode, KernelMode, "forced to kernel mode");
    GEN_CHECK(apc.NormalContext == NULL, TRUE, "normal context cleared");

    TEST_END();
}
