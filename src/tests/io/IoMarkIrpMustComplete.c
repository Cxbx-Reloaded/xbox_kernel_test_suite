#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x22
#endif

// Control byte of the current IO_STACK_LOCATION (MajorFunction, MinorFunction,
// Flags, Control: NT layout, also nboxkrnl io/iop.hpp). nxdk does not define the
// IO_STACK_LOCATION structure.
#define CURRENT_STACK_CONTROL(irp) (((volatile UCHAR *)(irp)->Tail.Overlay.CurrentStackLocation)[3])

static volatile UCHAR control_before = 0xFF;
static volatile UCHAR control_after = 0xFF;
static volatile ULONG flags_before = 0xFFFFFFFF;
static volatile ULONG flags_after = 0xFFFFFFFF;

// IoMarkIrpMustComplete operates on the IRP's current stack location, which only
// exists inside a dispatch routine (after IofCallDriver). On a freshly allocated IRP
// the current stack location is one past the end of the allocation.
static NTSTATUS NTAPI must_complete_dispatch(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    control_before = CURRENT_STACK_CONTROL(Irp);
    flags_before = Irp->Flags;
    IoMarkIrpMustComplete(Irp);
    control_after = CURRENT_STACK_CONTROL(Irp);
    flags_after = Irp->Flags;

    // Complete it, so a must-complete count taken by the mark is released again.
    Irp->IoStatus.Status = STATUS_SUCCESS;
    IofCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static DRIVER_OBJECT must_complete_driver = {
    .DriverStartIo = NULL,
    .DriverDeleteDevice = NULL,
    .DriverDismountVolume = NULL,
    .MajorFunction = {
        must_complete_dispatch, // 0x00 = IRP_MJ_CREATE (zeroed stack location)
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest,
        IoInvalidDeviceRequest, IoInvalidDeviceRequest, IoInvalidDeviceRequest,
        IoInvalidDeviceRequest
    }
};

TEST_FUNC(IoMarkIrpMustComplete)
{
    TEST_BEGIN();

    PDEVICE_OBJECT device = NULL;
    NTSTATUS status = IoCreateDevice(&must_complete_driver, 0, NULL, FILE_DEVICE_UNKNOWN, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    PIRP irp = IoAllocateIrp(device->StackSize);
    GEN_CHECK(irp != NULL, TRUE, "IoAllocateIrp non-NULL");
    if (irp) {
        // No thread: defer the completion so IofCompleteRequest does not queue the
        // completion APC to a NULL thread; we free the IRP ourselves.
        irp->Flags |= IRP_DEFER_IO_COMPLETION;
        status = IofCallDriver(device, irp);
        GEN_CHECK(status, STATUS_SUCCESS, "dispatch ran");
        // needs hardware: which bit the Xbox kernel sets is not documented. The
        // stack-location Control bit SL_MUST_COMPLETE (0x02, nboxkrnl io/iop.hpp)
        // is the likely one; the PR's IRP flag 0x2000 is not an Xbox IRP flag.
        GEN_INFO(control_before, "stack Control before mark");
        GEN_INFO(control_after, "stack Control after mark");
        GEN_INFO(flags_before, "Irp->Flags before mark");
        GEN_INFO(flags_after, "Irp->Flags after mark");
        IoFreeIrp(irp);
    }

    IoDeleteDevice(device);
    TEST_END();
}
