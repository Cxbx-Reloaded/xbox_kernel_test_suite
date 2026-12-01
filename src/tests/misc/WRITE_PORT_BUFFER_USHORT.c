#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(WRITE_PORT_BUFFER_USHORT)
{
    TEST_BEGIN();

    // No I/O port is known that is both harmless to write with a 16-bit access and reads the value
    // back: a 16-bit write to 0x20/0x21 would send a command byte to the PIC, and partial writes
    // around 0xCF8 can reach the reset control register at 0xCF9. A write to the POST port 0x80
    // could not be checked, so the test is skipped rather than passed without a check.
    TEST_SKIP_END("no harmless read-back port for 16-bit writes");
}
