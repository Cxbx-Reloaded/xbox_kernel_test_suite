#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalReturnToFirmware)
{
    TEST_BEGIN();

    // HalReturnToFirmware would reboot/shutdown - DO NOT CALL

    TEST_SKIP_END("would reboot system");
}
