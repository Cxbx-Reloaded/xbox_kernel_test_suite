#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(ExReadWriteRefurbInfo)
{
    TEST_BEGIN();

    // Read refurb info
    XBOX_REFURB_INFO refurb_info;
    RtlZeroMemory(&refurb_info, sizeof(refurb_info));

    NTSTATUS status = ExReadWriteRefurbInfo(&refurb_info, sizeof(refurb_info), FALSE); // FALSE = read
    GEN_CHECK(status, STATUS_SUCCESS, "read refurb info");

    // The write path is not tested: it rewrites the refurb sector of the hard disk with the signature
    // set, which creates a refurb record that was not there before when the read found none.
    TEST_SKIP_OPT("write path rewrites the hard disk refurb sector");

    TEST_END();
}
