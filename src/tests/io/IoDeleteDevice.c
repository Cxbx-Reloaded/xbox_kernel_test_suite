#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"
#include "util/device_dummy.h"

#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x22
#endif

TEST_FUNC(IoDeleteDevice)
{
    TEST_BEGIN();

    PDEVICE_OBJECT device = NULL;
    NTSTATUS status;

    // Create and then delete device - verify no crash
    status = IoCreateDevice(&dummy_driver_object, 0, NULL, FILE_DEVICE_UNKNOWN, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice for delete test");
    if (NT_SUCCESS(status) && device) {
        IoDeleteDevice(device);
    }

    // Create with extension and delete
    device = NULL;
    status = IoCreateDevice(&dummy_driver_object, 128, NULL, FILE_DEVICE_UNKNOWN, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice with ext for delete");
    if (NT_SUCCESS(status) && device) {
        IoDeleteDevice(device);
    }

    // Named device: the name is in use while the device exists (a second create
    // collides) and is released by IoDeleteDevice, so it can be created again.
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\Device\\xkts_io_delete");
    device = NULL;
    status = IoCreateDevice(&dummy_driver_object, 0, &name, FILE_DEVICE_UNKNOWN, FALSE, &device);
    GEN_CHECK(status, STATUS_SUCCESS, "IoCreateDevice named");
    if (NT_SUCCESS(status) && device) {
        PDEVICE_OBJECT device2 = NULL;
        status = IoCreateDevice(&dummy_driver_object, 0, &name, FILE_DEVICE_UNKNOWN, FALSE, &device2);
        GEN_CHECK(status, STATUS_OBJECT_NAME_COLLISION, "same name while device exists");
        if (NT_SUCCESS(status) && device2) {
            IoDeleteDevice(device2);
        }

        IoDeleteDevice(device);

        device = NULL;
        status = IoCreateDevice(&dummy_driver_object, 0, &name, FILE_DEVICE_UNKNOWN, FALSE, &device);
        GEN_CHECK(status, STATUS_SUCCESS, "same name after IoDeleteDevice");
        if (NT_SUCCESS(status) && device) {
            IoDeleteDevice(device);
        }
    }

    TEST_END();
}
