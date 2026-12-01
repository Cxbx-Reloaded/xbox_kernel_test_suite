#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(ExSaveNonVolatileSetting)
{
    TEST_BEGIN();

    // No valid setting is written: a successful save rewrites the EEPROM (the user settings and their
    // checksum), which persists across reboots and wears the part. Only a call that cannot name an
    // EEPROM field is made.
    ULONG value = 0;
    NTSTATUS status = ExSaveNonVolatileSetting(0xFFFF, REG_DWORD, &value, sizeof(value));
    GEN_CHECK(NT_SUCCESS(status), FALSE, "unknown setting index rejected");
    // needs hardware: the exact status (Cxbx-Reloaded returns STATUS_OBJECT_NAME_NOT_FOUND)
    GEN_INFO(status, "unknown setting index status");

    TEST_SKIP_OPT("saving a valid setting would write the EEPROM");

    TEST_END();
}
