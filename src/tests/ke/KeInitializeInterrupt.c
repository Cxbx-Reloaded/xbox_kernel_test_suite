#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

static BOOLEAN NTAPI dummy_isr(PKINTERRUPT Interrupt, PVOID ServiceContext)
{
    (void)Interrupt;
    (void)ServiceContext;
    return FALSE;
}

TEST_FUNC(KeInitializeInterrupt)
{
    TEST_BEGIN();

    KINTERRUPT interrupt;
    KIRQL irql;
    // The Vector argument is an IDT vector as returned by HalGetInterruptVector
    // (as nxdk's own drivers pass it), not a bus IRQ number. IRQ 14 (IDE) is
    // only used to obtain a valid vector/IRQL pair; the interrupt is not connected.
    ULONG vector = HalGetInterruptVector(14, &irql);

    memset(&interrupt, 0xCC, sizeof(interrupt));
    KeInitializeInterrupt(
        &interrupt,
        dummy_isr,
        (PVOID)0x1234, // ServiceContext
        vector,
        irql,
        LevelSensitive,  // InterruptMode
        FALSE       // ShareVector
    );

    GEN_CHECK(interrupt.ServiceRoutine == (PVOID)dummy_isr, TRUE, "ISR set");
    GEN_CHECK(interrupt.ServiceContext == (PVOID)0x1234, TRUE, "context set");
    // KeInitializeInterrupt stores Vector - 0x30 (the IDT base of IRQ 0) as the
    // bus level (nboxkrnl ke/interrupt.cpp, Cxbx-Reloaded VECTOR2IRQ)
    GEN_CHECK(interrupt.BusInterruptLevel, 14, "bus interrupt level from vector");
    GEN_CHECK(interrupt.Irql, irql, "irql set");
    GEN_CHECK(interrupt.Mode, LevelSensitive, "mode set");
    GEN_CHECK(interrupt.Connected, FALSE, "not connected");
    GEN_INFO(vector, "HalGetInterruptVector(14) vector");
    GEN_INFO(irql, "HalGetInterruptVector(14) irql");

    // Don't connect - just verify initialization
    TEST_END();
}
