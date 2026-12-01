#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

static volatile ULONG sync_counter = 0;
static volatile KIRQL sync_irql = 0;

static BOOLEAN NTAPI sync_routine(PVOID Context)
{
    sync_irql = KeGetCurrentIrql();
    sync_counter = *(PULONG)Context;
    return (BOOLEAN)(sync_counter == 0x1234);
}

static BOOLEAN NTAPI dummy_isr(PKINTERRUPT Interrupt, PVOID ServiceContext)
{
    (void)Interrupt;
    (void)ServiceContext;
    return FALSE;
}

TEST_FUNC(KeSynchronizeExecution)
{
    TEST_BEGIN();

    // KeSynchronizeExecution runs the routine at the interrupt object's IRQL; it
    // does not need the interrupt to be connected. The object is initialized for
    // IRQ 14 (IDE) only to get a valid vector/IRQL, and is never connected.
    KINTERRUPT interrupt;
    KIRQL irql;
    ULONG vector = HalGetInterruptVector(14, &irql);
    KeInitializeInterrupt(&interrupt, dummy_isr, NULL, vector, irql, LevelSensitive, FALSE);

    ULONG context = 0x1234;
    sync_counter = 0;
    BOOLEAN result = KeSynchronizeExecution(&interrupt, sync_routine, &context);
    GEN_CHECK(result, TRUE, "returns routine result (TRUE)");
    GEN_CHECK(sync_counter, 0x1234, "routine called with context");
    GEN_CHECK(KeGetCurrentIrql(), PASSIVE_LEVEL, "IRQL restored");
    GEN_CHECK(sync_irql > DISPATCH_LEVEL, TRUE, "routine ran above DISPATCH_LEVEL");
    // needs hardware: whether the routine runs exactly at Interrupt->Irql
    GEN_INFO(sync_irql, "routine IRQL");
    GEN_INFO(irql, "interrupt IRQL");

    context = 0x5678;
    result = KeSynchronizeExecution(&interrupt, sync_routine, &context);
    GEN_CHECK(result, FALSE, "returns routine result (FALSE)");
    GEN_CHECK(sync_counter, 0x5678, "routine called again");

    TEST_END();
}
