#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"

// PCI config space offsets
#define PCI_VENDOR_ID    0x00
#define PCI_DEVICE_ID    0x02
#define PCI_COMMAND      0x04
#define PCI_CLASS_REV    0x08
#define PCI_HEADER_TYPE  0x0E

// SlotNumber is a PCI_SLOT_NUMBER: device number in bits 0-4, function number in bits 5-7
#define PCI_SLOT(dev, fn) ((ULONG)(dev) | ((ULONG)(fn) << 5))

// Xbox PCI topology (console lspci dumps; xemu hw/xbox/xbox.c, xbox_pci.c, mcpx/, nv2a/):
// 0:00.0 10de:02a5 Host bridge                       class 0600
// 0:01.0 10de:01b2 ISA (LPC) bridge (MCPX)           class 0601
// 0:01.1 10de:01b4 SMBus controller (MCPX)           class 0C05
// 0:02.0 10de:01c2 USB OHCI #0                       class 0C03
// 0:03.0 10de:01c2 USB OHCI #1                       class 0C03
// 0:04.0 10de:01c3 Network (nvnet)                   class 0200
// 0:05.0 10de:01b0 APU (MCPX audio)                  class 0401
// 0:06.0 10de:01b1 ACI (AC97 audio)                  class 0401
// 0:09.0 10de:01bc IDE controller                    class 0101
// 0:1e.0 10de:01b7 AGP bridge                        class 0604
// 1:00.0 10de:02a0 NV2A GPU                          class 0300

TEST_FUNC(HalReadWritePCISpace)
{
    TEST_BEGIN();

    typedef struct {
        const char* device_name;
        ULONG bus;
        ULONG slot;
        USHORT expected_vendor;
        USHORT expected_device;
        USHORT expected_class; // upper 16 bits of class/rev register
    } pci_device_entry;

    pci_device_entry known_devices[] = {
        { "Host bridge",    0, PCI_SLOT(0, 0),  0x10DE, 0x02A5, 0x0600 },
        { "ISA bridge",     0, PCI_SLOT(1, 0),  0x10DE, 0x01B2, 0x0601 },
        { "SMBus",          0, PCI_SLOT(1, 1),  0x10DE, 0x01B4, 0x0C05 },
        { "USB OHCI #0",    0, PCI_SLOT(2, 0),  0x10DE, 0x01C2, 0x0C03 },
        // USB OHCI #1 is checked separately below
        { "NIC (nvnet)",    0, PCI_SLOT(4, 0),  0x10DE, 0x01C3, 0x0200 },
        { "APU",            0, PCI_SLOT(5, 0),  0x10DE, 0x01B0, 0x0401 },
        { "ACI (AC97)",     0, PCI_SLOT(6, 0),  0x10DE, 0x01B1, 0x0401 },
        { "IDE",            0, PCI_SLOT(9, 0),  0x10DE, 0x01BC, 0x0101 },
        { "AGP bridge",     0, PCI_SLOT(30, 0), 0x10DE, 0x01B7, 0x0604 },
        { "NV2A GPU",       1, PCI_SLOT(0, 0),  0x10DE, 0x02A0, 0x0300 },
    };
    size_t num_devices = ARRAY_SIZE(known_devices);

    // --- Verify Vendor ID and Class Code for known Xbox PCI devices ---
    for (unsigned i = 0; i < num_devices; i++) {
        USHORT vendor_id = 0;
        HalReadWritePCISpace(known_devices[i].bus, known_devices[i].slot,
                             PCI_VENDOR_ID, &vendor_id, sizeof(vendor_id), FALSE);
        GEN_CHECK(vendor_id, known_devices[i].expected_vendor, known_devices[i].device_name);

        USHORT device_id = 0;
        HalReadWritePCISpace(known_devices[i].bus, known_devices[i].slot,
                             PCI_DEVICE_ID, &device_id, sizeof(device_id), FALSE);
        GEN_CHECK(device_id, known_devices[i].expected_device, known_devices[i].device_name);

        ULONG class_rev = 0;
        HalReadWritePCISpace(known_devices[i].bus, known_devices[i].slot,
                             PCI_CLASS_REV, &class_rev, sizeof(class_rev), FALSE);
        USHORT class_code = (USHORT)(class_rev >> 16);
        GEN_CHECK(class_code, known_devices[i].expected_class, known_devices[i].device_name);
    }

    // --- USB OHCI #1 (0:03.0) ---
    // Console lspci dumps and xemu show it on every board; whether the kernel hides it when the
    // console has no internal USB hub (XBOX_HW_FLAG_INTERNAL_USB_HUB clear) is not known.
    {
        USHORT vendor_id = 0;
        HalReadWritePCISpace(0, PCI_SLOT(3, 0), PCI_VENDOR_ID, &vendor_id, sizeof(vendor_id), FALSE);
        ULONG class_rev = 0;
        HalReadWritePCISpace(0, PCI_SLOT(3, 0), PCI_CLASS_REV, &class_rev, sizeof(class_rev), FALSE);
        USHORT class_code = (USHORT)(class_rev >> 16);
        if (XboxHardwareInfo.Flags & XBOX_HW_FLAG_INTERNAL_USB_HUB) {
            GEN_CHECK(vendor_id, (USHORT)0x10DE, "USB OHCI #1");
            GEN_CHECK(class_code, (USHORT)0x0C03, "USB OHCI #1");
        }
        else {
            // needs hardware: USB OHCI #1 vendor/class without the internal hub flag
            GEN_INFO(vendor_id, "USB OHCI #1 vendor (no internal hub flag)");
            GEN_INFO(class_code, "USB OHCI #1 class (no internal hub flag)");
        }
    }

    // --- Consistency: reading same register twice gives same result ---
    USHORT v1 = 0, v2 = 0;
    HalReadWritePCISpace(0, 0, PCI_VENDOR_ID, &v1, sizeof(v1), FALSE);
    HalReadWritePCISpace(0, 0, PCI_VENDOR_ID, &v2, sizeof(v2), FALSE);
    GEN_CHECK(v1, v2, "consistent reads");

    // --- Non-existent device returns 0xFFFF ---
    USHORT nodev = 0;
    HalReadWritePCISpace(0, PCI_SLOT(31, 0), PCI_VENDOR_ID, &nodev, sizeof(nodev), FALSE);
    GEN_CHECK(nodev, 0xFFFF, "non-existent device");

    // --- PCI write ---
    // SKIP: Writing to PCI config space can corrupt device configuration,
    // disable devices, or remap BARs causing system instability.
    // Only test reads.

    TEST_END();
}
