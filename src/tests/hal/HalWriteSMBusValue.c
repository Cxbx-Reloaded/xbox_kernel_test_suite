#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

#define SMC_WRITE_ADDRESS 0x20
#define SMC_READ_ADDRESS  0x20  // the kernel sets the read bit itself (as util/hardware.h relies on)
#define SMC_CMD_VERSION   0x01  // write 0 resets the index of the 3-character version string

TEST_FUNC(HalWriteSMBusValue)
{
    TEST_BEGIN();

    // --- Write to invalid address: no device answers, the cycle ends with a NAK error ---
    NTSTATUS status = HalWriteSMBusValue(0xFE, 0x00, FALSE, 0x00);
    GEN_CHECK(status != STATUS_SUCCESS, TRUE, "invalid addr 0xFE fails");
    // needs hardware: the exact status of a NAK
    GEN_INFO(status, "invalid addr 0xFE status");

    // --- Another invalid address ---
    status = HalWriteSMBusValue(0x02, 0x00, FALSE, 0x00);
    GEN_CHECK(status != STATUS_SUCCESS, TRUE, "invalid addr 0x02 fails");

    // --- Harmless SMC write: reset the version string index (as util/hardware.h does) ---
    // Each read of the version register returns the next character, so after a reset two
    // reset+read pairs must return the same (first) character.
    status = HalWriteSMBusValue(SMC_WRITE_ADDRESS, SMC_CMD_VERSION, FALSE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "reset SMC version index");
    ULONG first1 = 0, first2 = 0;
    status = HalReadSMBusValue(SMC_READ_ADDRESS, SMC_CMD_VERSION, FALSE, &first1);
    GEN_CHECK(status, STATUS_SUCCESS, "read first version character");
    HalWriteSMBusValue(SMC_WRITE_ADDRESS, SMC_CMD_VERSION, FALSE, 0);
    HalReadSMBusValue(SMC_READ_ADDRESS, SMC_CMD_VERSION, FALSE, &first2);
    GEN_CHECK(first1, first2, "same first character after each reset");
    // Leave the index reset for the next reader
    HalWriteSMBusValue(SMC_WRITE_ADDRESS, SMC_CMD_VERSION, FALSE, 0);

    // --- Word write to invalid address ---
    status = HalWriteSMBusValue(0xFE, 0x00, TRUE, 0x0000);
    GEN_CHECK(status != STATUS_SUCCESS, TRUE, "word write invalid fails");

    // --- LED writes ---
    // SKIP: the LED sequence/mode cannot be read back, so the previous state could not be restored.

    // --- Write to EEPROM address ---
    // SKIP: Writing to EEPROM (0xA8) would modify persistent Xbox settings
    // (video region, encryption keys, etc.). This is destructive and
    // irreversible without a backup. Never test EEPROM writes.

    // --- Write to fan speed ---
    // SKIP: Writing to fan speed register (0x06) could damage hardware if
    // set too low on real hardware. Only safe in emulators.

    TEST_END();
}
