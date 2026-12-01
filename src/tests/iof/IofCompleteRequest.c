#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(IofCompleteRequest)
{
    TEST_BEGIN();

    // IofCompleteRequest unwinds the IRP's stack locations and then queues the
    // completion APC to Irp->Tail.Overlay.Thread. A bare IRP from IoAllocateIrp has
    // no thread, so a full completion would fault on a real kernel (NT
    // IopfCompleteRequest, nboxkrnl IofCompleteRequest). With IRP_DEFER_IO_COMPLETION
    // set (and PendingReturned clear) it returns after the unwind and the caller
    // still owns the IRP.
    PIRP irp = IoAllocateIrp(1);
    GEN_CHECK(irp != NULL, TRUE, "IRP allocated");
    if (irp) {
        irp->Flags |= IRP_DEFER_IO_COMPLETION;
        irp->IoStatus.Status = STATUS_SUCCESS;
        irp->IoStatus.Information = 0x1234;
        CHAR location = irp->CurrentLocation;

        IofCompleteRequest(irp, IO_NO_INCREMENT);

        GEN_CHECK(irp->CurrentLocation, location + 1, "CurrentLocation advanced by completion");
        GEN_CHECK(irp->IoStatus.Status, STATUS_SUCCESS, "IoStatus.Status unchanged");
        GEN_CHECK(irp->IoStatus.Information, 0x1234, "IoStatus.Information unchanged");
        GEN_CHECK(irp->PendingReturned, FALSE, "PendingReturned");
        IoFreeIrp(irp);
    }

    TEST_END();
}
