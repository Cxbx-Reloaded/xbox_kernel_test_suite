#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalBootSMCVideoMode)
{
    TEST_BEGIN();

    // HalBootSMCVideoMode is an exported ULONG holding the AV pack the SMC reported at boot
    // (SMC command 0x04, a 3-bit value): 0=SCART, 1=HDTV, 2=VGA, 3=RFU, 4=S-Video,
    // 5=undefined, 6=standard (composite), 7=no AV pack connected.
    GEN_CHECK(HalBootSMCVideoMode <= 7, TRUE, "valid video mode range");
    GEN_INFO(HalBootSMCVideoMode, "HalBootSMCVideoMode");

    TEST_END();
}
