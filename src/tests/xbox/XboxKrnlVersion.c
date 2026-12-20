#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"
#include "util/misc.h"

// Kernel builds known from BIOS images. Sources: https://xboxdevwiki.net/Hardware_Revisions (kernel
// version per board revision) and https://xboxdevwiki.net/BIOS (adds 4134 and 5530).
static const USHORT known_builds[] = {
    3944, 4034, 4036, 4134, 4627, 4817, 4972, 5101, 5530, 5713, 5838,
};

TEST_FUNC(XboxKrnlVersion)
{
    TEST_BEGIN();

    // NOTE: main() prints the full version at the start of each run. No public source lists the Qfe
    // values, so Qfe is not checked.

    // Test #1: every original Xbox kernel is version 1.0.
    GEN_CHECK(XboxKrnlVersion.Major, ==, 1, "major");
    GEN_CHECK(XboxKrnlVersion.Minor, ==, 0, "minor");

    // Test #2: the build number is set.
    GEN_CHECK(XboxKrnlVersion.Build, !=, 0, "build");

    // Test #3: the build is one of the known kernel builds. An unknown build is not a failure, as
    // the list may be incomplete (debug kernels in particular); it is reported so it can be added.
    BOOL known = FALSE;
    for (ULONG i = 0; i < ARRAY_SIZE(known_builds); i++) {
        known |= (XboxKrnlVersion.Build == known_builds[i]);
    }
    if (known) {
        GEN_CHECK(known, ==, TRUE, "known_build");
    }
    else {
        TEST_SKIP_OPT("unknown kernel build, please report it with this log");
    }

    TEST_END();
}
