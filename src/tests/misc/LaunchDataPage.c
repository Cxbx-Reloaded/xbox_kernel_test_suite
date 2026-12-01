#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(LaunchDataPage)
{
    TEST_BEGIN();

    // LaunchDataPage is a pointer to LAUNCH_DATA_PAGE
    // It may be NULL if no launch data was passed, or valid if launched from dashboard
    if (LaunchDataPage != NULL) {
        BOOLEAN is_valid = MmIsAddressValid(LaunchDataPage);
        GEN_CHECK(is_valid, TRUE, "LaunchDataPage address valid");
    }
    // needs hardware: whether the page exists depends on how the XBE was launched
    GEN_INFO((ULONG)LaunchDataPage, "LaunchDataPage");

    TEST_END();
}
