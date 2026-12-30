#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "global.h"
#include "util/output.h"
#include "util/hardware.h"
#include "assertions/defines.h"
#include "util/misc.h"

// NV2A PMC_BOOT_0 register, at offset 0 of the NV2A registers; its low byte is the GPU revision.
#define NV_PMC_BOOT_0 NV2A_MMIO_BASE
// MCPX ISA bridge: PCI bus 0, device 1, function 0; class/revision register.
#define MCPX_ISA_BUS 0
#define MCPX_ISA_SLOT 1
#define PCI_CFG_CLASS_REVISION 0x08

#define XBOX_HW_FLAGS_NAMED (XBOX_HW_FLAG_INTERNAL_USB_HUB | XBOX_HW_FLAG_DEVKIT_KERNEL | \
                             XBOX_480P_MACROVISION_ENABLED | XBOX_HW_FLAG_ARCADE)

// Per board, by SMC (PIC) version: the MCP PCI revision and the NV_PMC_BOOT_0 revision.
// Source: https://xboxdevwiki.net/Xboxen_Info (revision 7396).
typedef struct _board_revisions {
    const char* pic_version;
    UCHAR mcp_revision;
    UCHAR gpu_revision;
} board_revisions;

static const board_revisions board_table[] = {
    { "P01", 0xB2, 0xA3 }, // Retail 1.0
    { "P05", 0xD4, 0xA3 }, // Retail 1.1
    { "P11", 0xD4, 0xA3 }, // Retail 1.2, 1.3 and 1.4
    { "P2L", 0xD5, 0xD3 }, // Retail 1.6
    { "D01", 0xB2, 0xA3 }, // Debug kit 1.0
    { "B11", 0xD4, 0xA3 }, // Debug kit 1.2, Chihiro dual row connector
    { "D05", 0xD4, 0xA3 }, // Chihiro single row connector
    { "D2L", 0xD5, 0xD3 }, // Debug kit with a 1.6 MCPX
};

TEST_FUNC(XboxHardwareInfo)
{
    TEST_BEGIN();

    // Test #1: GpuRevision is the low byte of the NV2A's PMC_BOOT_0 register.
    ULONG pmc_boot_0 = *(volatile ULONG*)NV_PMC_BOOT_0;
    GEN_CHECK(XboxHardwareInfo.GpuRevision, ==, (UCHAR)pmc_boot_0, "gpu_revision_vs_pmc_boot_0");

    // Test #2: McpRevision is the revision byte of the MCPX ISA bridge's PCI configuration space.
    ULONG mcpx_class_rev = 0;
    HalReadWritePCISpace(MCPX_ISA_BUS, MCPX_ISA_SLOT, PCI_CFG_CLASS_REVISION, &mcpx_class_rev, sizeof(mcpx_class_rev), FALSE);
    GEN_CHECK(XboxHardwareInfo.McpRevision, ==, (UCHAR)mcpx_class_rev, "mcp_revision_vs_pci");

    // Test #3: both revisions match the board, identified by its SMC version.
    char pic_version[4];
    getPICVersion(pic_version);
    const board_revisions* board = NULL;
    for (ULONG i = 0; i < ARRAY_SIZE(board_table); i++) {
        if (strcmp(pic_version, board_table[i].pic_version) == 0) {
            board = &board_table[i];
            break;
        }
    }
    if (board != NULL) {
        GEN_CHECK(XboxHardwareInfo.McpRevision, ==, board->mcp_revision, "mcp_revision_for_board");
        GEN_CHECK(XboxHardwareInfo.GpuRevision, ==, board->gpu_revision, "gpu_revision_for_board");
    }
    else {
        TEST_SKIP_OPT("no expected revisions for this SMC version");
    }

    // Test #4: a retail board (SMC version P..) is not an arcade board.
    if (pic_version[0] == 'P') {
        GEN_CHECK(XboxHardwareInfo.Flags & XBOX_HW_FLAG_ARCADE, ==, 0, "retail_arcade_flag");
    }

    // Verbose runs record the raw values behind XboxHardwareInfo, as a reference for emulators:
    // the full registers the revisions come from, the flag bits that no public header names
    // and the two reserved bytes.
    if (TEST_VERBOSE) {
        print("  INFO: PMC_BOOT_0 = 0x%08X, MCPX class/revision = 0x%08X", pmc_boot_0, mcpx_class_rev);
        print("  INFO: Flags = 0x%08X, unnamed bits = 0x%08X, reserved bytes = 0x%02X 0x%02X", XboxHardwareInfo.Flags,
              XboxHardwareInfo.Flags & ~XBOX_HW_FLAGS_NAMED, XboxHardwareInfo.reserved[0], XboxHardwareInfo.reserved[1]);
    }

    TEST_END();
}
