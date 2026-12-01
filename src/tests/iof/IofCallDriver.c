#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "util/device_dummy.h"
#include "assertions/defines.h"

TEST_FUNC(IofCallDriver)
{
    TEST_BEGIN();

    // IofCallDriver dispatches an IRP to a device's driver.
    // Using our dummy device, it will call IoInvalidDeviceRequest.
    PDEVICE_OBJECT device = NULL;
    NTSTATUS status = IoCreateDevice(&dummy_driver_object, 0, NULL, FILE_DEVICE_CD_ROM, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    PIRP irp = IoAllocateIrp(device->StackSize);
    GEN_CHECK(irp != NULL, TRUE, "IRP allocated");
    if (irp) {
        // The IRP has no Tail.Overlay.Thread, so a normal completion would queue the
        // completion APC to a NULL thread (NT IopfCompleteRequest, nboxkrnl
        // IofCompleteRequest). Defer the completion and free the IRP ourselves.
        // The zeroed stack location selects IRP_MJ_CREATE -> IoInvalidDeviceRequest.
        irp->Flags |= IRP_DEFER_IO_COMPLETION;
        irp->IoStatus.Status = STATUS_PENDING;
        status = IofCallDriver(device, irp);
        GEN_CHECK(status, STATUS_INVALID_DEVICE_REQUEST, "IofCallDriver returns invalid device request");
        GEN_CHECK(irp->IoStatus.Status, STATUS_INVALID_DEVICE_REQUEST, "IoStatus.Status");
        // IofCallDriver moved to stack location StackCount. The completion loop
        // (NT IopfCompleteRequest, nboxkrnl IofCompleteRequest) increments before
        // the first stack location and once more after the last, so it ends at
        // StackCount + 2.
        GEN_CHECK(irp->CurrentLocation, irp->StackCount + 2, "CurrentLocation after call+complete");
        IoFreeIrp(irp);
    }

    IoDeleteDevice(device);
    TEST_END();
}
