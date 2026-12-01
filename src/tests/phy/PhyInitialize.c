#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(PhyInitialize)
{
    TEST_BEGIN();

    // PhyInitialize(TRUE, ...) resets the ethernet PHY; that is not done here.
    // Without forceReset it only updates the link state if the PHY was initialized already, else it
    // waits (bounded, a few seconds) for auto-negotiation and records the link state
    // (Cxbx-R EmuKrnlPhy.cpp). It returns NETERR_HARDWARE only when the MDIO access fails.
    NTSTATUS status = PhyInitialize(FALSE, NULL);
    BOOL valid = NT_SUCCESS(status);
    GEN_CHECK(valid, TRUE, "PhyInitialize(FALSE, NULL) succeeds");

    TEST_END();
}
