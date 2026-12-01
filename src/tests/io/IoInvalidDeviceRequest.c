#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "util/device_dummy.h"
#include "assertions/defines.h"

TEST_FUNC(IoInvalidDeviceRequest)
{
    TEST_BEGIN();

    // IoInvalidDeviceRequest sets the IRP status to STATUS_INVALID_DEVICE_REQUEST
    // and completes it. We need a device and an IRP.
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status = IoCreateDevice(&dummy_driver_object, 0, NULL, FILE_DEVICE_CD_ROM, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    PIRP irp = IoAllocateIrp(device->StackSize);
    GEN_CHECK(irp != NULL, TRUE, "IRP allocated");
    if (irp) {
        // A bare IRP has no Tail.Overlay.Thread: completing it normally queues the
        // completion APC to that (NULL) thread and faults (NT IopfCompleteRequest,
        // nboxkrnl IofCompleteRequest). IRP_DEFER_IO_COMPLETION makes IofCompleteRequest
        // return after unwinding the stack locations, leaving the IRP to us.
        irp->Flags |= IRP_DEFER_IO_COMPLETION;
        irp->IoStatus.Status = STATUS_PENDING;
        NTSTATUS result = IoInvalidDeviceRequest(device, irp);
        GEN_CHECK(result, STATUS_INVALID_DEVICE_REQUEST, "returns STATUS_INVALID_DEVICE_REQUEST");
        GEN_CHECK(irp->IoStatus.Status, STATUS_INVALID_DEVICE_REQUEST, "IoStatus.Status");
        // Completion advanced the stack location by one (past the end).
        GEN_CHECK(irp->CurrentLocation, irp->StackCount + 2, "CurrentLocation after completion");
        IoFreeIrp(irp);
    }

    IoDeleteDevice(device);
    TEST_END();
}
