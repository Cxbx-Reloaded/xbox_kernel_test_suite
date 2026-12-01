#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(IoQueueThreadIrp)
{
    TEST_BEGIN();

    // IoQueueThreadIrp inserts the IRP at the head of Irp->Tail.Overlay.Thread->IrpList
    // (at APC_LEVEL). It does not set Tail.Overlay.Thread: the caller must, as
    // IoBuildSynchronousFsdRequest does (NT IopQueueThreadIrp). Calling it on an IRP
    // whose thread is NULL dereferences NULL->IrpList.
    PETHREAD thread = (PETHREAD)KeGetCurrentThread();
    PIRP irp = IoAllocateIrp(1);
    GEN_CHECK(irp != NULL, TRUE, "IRP allocated");
    if (irp) {
        irp->Tail.Overlay.Thread = thread;
        IoQueueThreadIrp(irp);

        GEN_CHECK(irp->Tail.Overlay.Thread, thread, "IRP thread unchanged");
        GEN_CHECK(thread->IrpList.Flink, &irp->ThreadListEntry, "IRP at head of thread IrpList");
        GEN_CHECK(irp->ThreadListEntry.Blink, &thread->IrpList, "IRP linked back to IrpList");

        // Dequeue (as IopDequeueThreadIrp does) before freeing.
        KIRQL old_irql = KfRaiseIrql(APC_LEVEL);
        RemoveEntryList(&irp->ThreadListEntry);
        InitializeListHead(&irp->ThreadListEntry);
        KfLowerIrql(old_irql);
        IoFreeIrp(irp);
    }

    TEST_END();
}
