#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(XboxHardwareInfo)
{
    TEST_BEGIN();

    // XboxHardwareInfo is an exported XBOX_HARDWARE_INFO structure.
    // Flags bits named in nxdk/Cxbx-R headers: 1=INTERNAL_USB_HUB, 2=DEVKIT_KERNEL,
    // 4=480P_MACROVISION_ENABLED, 8=ARCADE. needs hardware: whether the kernel sets other bits is
    // not known, so Flags is reported, not checked.
    GEN_INFO(XboxHardwareInfo.Flags, "Flags");
    GEN_INFO(XboxHardwareInfo.McpRevision, "McpRevision");
    // GpuRevision should be a valid NV2A revision
    GEN_CHECK(XboxHardwareInfo.GpuRevision != 0, TRUE, "GpuRevision non-zero");

    TEST_END();
}
