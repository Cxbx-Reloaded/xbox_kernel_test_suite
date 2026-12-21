#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"
#include "util/misc.h"

// PCI configuration space offsets.
#define PCI_CFG_VENDOR_DEVICE 0x00
#define PCI_CFG_CLASS_REVISION 0x08
#define PCI_CFG_HEADER_TYPE 0x0E
#define PCI_HEADER_MULTI_FUNCTION 0x80

#define PCI_VENDOR_NVIDIA 0x10DE
#define PCI_NO_DEVICE 0xFFFFFFFF

// SlotNumber holds the device number in bits 0-4 and the function number in bits 5-7.
#define PCI_SLOT(device, function) ((device) | ((function) << 5))
#define PCI_BUS_COUNT 2
#define PCI_DEVICE_COUNT 32
#define PCI_FUNCTION_COUNT 8

typedef struct _pci_device {
    ULONG bus;
    ULONG slot;
    USHORT device_id;
    const char* vendor_name;
    const char* device_name;
} pci_device;

static const pci_device pci_devices[] = {
    { 0, PCI_SLOT(0, 0), 0x02A5, "host_bridge_vendor_id", "host_bridge_device_id" },
    { 0, PCI_SLOT(0, 3), 0x02A6, "memory_controller_vendor_id", "memory_controller_device_id" },
    { 0, PCI_SLOT(1, 0), 0x01B2, "isa_bridge_vendor_id", "isa_bridge_device_id" },
    { 0, PCI_SLOT(1, 1), 0x01B4, "smbus_vendor_id", "smbus_device_id" },
    { 0, PCI_SLOT(2, 0), 0x01C2, "usb0_vendor_id", "usb0_device_id" },
    { 0, PCI_SLOT(3, 0), 0x01C2, "usb1_vendor_id", "usb1_device_id" },
    { 0, PCI_SLOT(4, 0), 0x01C3, "nic_vendor_id", "nic_device_id" },
    { 0, PCI_SLOT(5, 0), 0x01B0, "apu_vendor_id", "apu_device_id" },
    { 0, PCI_SLOT(6, 0), 0x01B1, "aci_vendor_id", "aci_device_id" },
    { 0, PCI_SLOT(6, 1), 0x01C1, "modem_vendor_id", "modem_device_id" },
    { 0, PCI_SLOT(8, 0), 0x01B8, "pci_bridge_vendor_id", "pci_bridge_device_id" },
    { 0, PCI_SLOT(9, 0), 0x01BC, "ide_vendor_id", "ide_device_id" },
    { 0, PCI_SLOT(30, 0), 0x01B7, "agp_bridge_vendor_id", "agp_bridge_device_id" },
    { 1, PCI_SLOT(0, 0), 0x02A0, "nv2a_vendor_id", "nv2a_device_id" },
};

static ULONG read_pci_dword(ULONG bus, ULONG slot, ULONG offset)
{
    ULONG value = 0;
    HalReadWritePCISpace(bus, slot, offset, &value, sizeof(value), FALSE);
    return value;
}

TEST_FUNC(HalReadWritePCISpace)
{
    TEST_BEGIN();

    // NOTE: only reads are tested; writing configuration space could disturb the running console.

    // Test #1: the vendor and device IDs of every device on the board.
    for (ULONG i = 0; i < ARRAY_SIZE(pci_devices); i++) {
        const pci_device* device = &pci_devices[i];
        ULONG id = read_pci_dword(device->bus, device->slot, PCI_CFG_VENDOR_DEVICE);
        GEN_CHECK(id & 0xFFFF, ==, PCI_VENDOR_NVIDIA, device->vendor_name);
        GEN_CHECK(id >> 16, ==, device->device_id, device->device_name);
    }

    // Test #2: a 1 or 2 byte read returns the low bytes of the dword read at the same offset.
    const ULONG nv2a_bus = 1, nv2a_slot = PCI_SLOT(0, 0);
    ULONG id_dword = read_pci_dword(nv2a_bus, nv2a_slot, PCI_CFG_VENDOR_DEVICE);
    UCHAR id_byte = 0;
    USHORT id_word = 0;
    HalReadWritePCISpace(nv2a_bus, nv2a_slot, PCI_CFG_VENDOR_DEVICE, &id_byte, sizeof(id_byte), FALSE);
    HalReadWritePCISpace(nv2a_bus, nv2a_slot, PCI_CFG_VENDOR_DEVICE, &id_word, sizeof(id_word), FALSE);
    GEN_CHECK(id_byte, ==, (UCHAR)id_dword, "id_byte");
    GEN_CHECK(id_word, ==, (USHORT)id_dword, "id_word");

    // Test #3: a 2 byte read into a 4 byte buffer leaves the upper bytes of the buffer untouched.
    ULONG id_partial = 0xCCCCCCCC;
    HalReadWritePCISpace(nv2a_bus, nv2a_slot, PCI_CFG_VENDOR_DEVICE, &id_partial, sizeof(USHORT), FALSE);
    GEN_CHECK(id_partial, ==, 0xCCCC0000 | (USHORT)id_dword, "id_partial");

    // Test #4: a register number that is not dword aligned reads from that byte on.
    USHORT device_word = 0;
    HalReadWritePCISpace(nv2a_bus, nv2a_slot, PCI_CFG_VENDOR_DEVICE + 2, &device_word, sizeof(device_word), FALSE);
    GEN_CHECK(device_word, ==, (USHORT)(id_dword >> 16), "device_word");

    // Test #5: a slot without a device reads all ones.
    ULONG no_device = read_pci_dword(0, PCI_SLOT(7, 0), PCI_CFG_VENDOR_DEVICE);
    GEN_CHECK(no_device, ==, PCI_NO_DEVICE, "no_device");

    // Test #6: no function answers on buses 0 and 1 other than the devices above. An unexpected one
    // is reported with its location, ID and class/revision. Verbose runs list every function found.
    // The scan follows the PCI rules: functions 1-7 only on a multi-function device, and on bus 1
    // only device 0, as the NV2A answers at every device number there. Functions 1 and 2 of the host
    // bridge are skipped: reading them freezes a retail console. ReactOS's Xbox HAL skips the same
    // slots, see HalpXboxBlacklistedPCISlot in hal/halx86/legacy/bus/pcibus.c.
    for (ULONG bus = 0; bus < PCI_BUS_COUNT; bus++) {
        ULONG device_count = (bus == nv2a_bus) ? 1 : PCI_DEVICE_COUNT;
        for (ULONG device = 0; device < device_count; device++) {
            UCHAR header_type = 0;
            HalReadWritePCISpace(bus, PCI_SLOT(device, 0), PCI_CFG_HEADER_TYPE, &header_type, sizeof(header_type), FALSE);
            ULONG function_count = (header_type & PCI_HEADER_MULTI_FUNCTION) ? PCI_FUNCTION_COUNT : 1;
            for (ULONG function = 0; function < function_count; function++) {
                if (bus == 0 && device == 0 && (function == 1 || function == 2)) {
                    continue;
                }
                ULONG slot = PCI_SLOT(device, function);
                ULONG id = read_pci_dword(bus, slot, PCI_CFG_VENDOR_DEVICE);
                if (id == PCI_NO_DEVICE || id == 0) {
                    continue;
                }
                BOOL expected = FALSE;
                for (ULONG i = 0; i < ARRAY_SIZE(pci_devices); i++) {
                    expected |= (pci_devices[i].bus == bus && pci_devices[i].slot == slot);
                }
                ULONG class_rev = read_pci_dword(bus, slot, PCI_CFG_CLASS_REVISION);
                if (!expected) {
                    print("  ERROR(line %d): unexpected function %u:%02X.%u, id = 0x%08X, class/revision = 0x%08X", __LINE__,
                          bus, device, function, id, class_rev);
                    TEST_FAILED();
                }
                else if (TEST_VERBOSE) {
                    print("  INFO: %u:%02X.%u id = 0x%08X, class/revision = 0x%08X",
                          bus, device, function, id, class_rev);
                }
            }
        }
    }
    if (TEST_VERBOSE) {
        print("  INFO: XboxHardwareInfo.McpRevision = 0x%02X, GpuRevision = 0x%02X",
              XboxHardwareInfo.McpRevision, XboxHardwareInfo.GpuRevision);
    }

    TEST_END();
}
