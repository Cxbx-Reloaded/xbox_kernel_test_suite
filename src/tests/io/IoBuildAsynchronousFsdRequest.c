#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "util/device_dummy.h"
#include "assertions/defines.h"

// Release an IRP from IoBuild*Request without sending it. The builders set
// Tail.Overlay.Thread and the synchronous ones queue the IRP on the thread's IrpList
// (NT IoBuildSynchronousFsdRequest/IoBuildDeviceIoControlRequest -> IopQueueThreadIrp);
// freeing a queued IRP would leave a dangling IrpList entry. Removing a self-linked
// (unqueued) entry is a no-op. If the builder locked the buffer pages, unlock them
// as I/O completion would.
static void free_unsent_irp(PIRP irp)
{
    KIRQL old_irql = KfRaiseIrql(APC_LEVEL);
    RemoveEntryList(&irp->ThreadListEntry);
    InitializeListHead(&irp->ThreadListEntry);
    KfLowerIrql(old_irql);
    if (irp->Flags & IRP_UNLOCK_USER_BUFFER) {
        MmLockUnlockBufferPages(irp->UserBuffer, irp->LockedBufferLength, TRUE);
    }
    IoFreeIrp(irp);
}

TEST_FUNC(IoBuildAsynchronousFsdRequest)
{
    TEST_BEGIN();

    // Need a device object for IRP building
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status = IoCreateDevice(&dummy_driver_object, 0, NULL, FILE_DEVICE_CD_ROM, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    // Build an async read request
    static UCHAR buffer[512];
    IO_STATUS_BLOCK iosb;
    LARGE_INTEGER offset;
    offset.QuadPart = 0;

    PIRP irp = IoBuildAsynchronousFsdRequest(IRP_MJ_READ, device, buffer, sizeof(buffer), &offset, &iosb);
    GEN_CHECK(irp != NULL, TRUE, "IoBuildAsyncFsd READ non-NULL");
    if (irp) {
        GEN_CHECK(irp->StackCount, 1, "StackCount == 1");
        free_unsent_irp(irp);
    }

    // Build an async write request
    irp = IoBuildAsynchronousFsdRequest(IRP_MJ_WRITE, device, buffer, sizeof(buffer), &offset, &iosb);
    GEN_CHECK(irp != NULL, TRUE, "IoBuildAsyncFsd WRITE non-NULL");
    if (irp) {
        free_unsent_irp(irp);
    }

    IoDeleteDevice(device);
    TEST_END();
}
