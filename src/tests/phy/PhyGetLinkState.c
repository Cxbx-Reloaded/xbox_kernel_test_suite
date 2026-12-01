#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(PhyGetLinkState)
{
    TEST_BEGIN();

    // PhyGetLinkState returns XNET_ETHERNET_LINK_* flags (nxdk xboxkrnl.h). The value depends on the
    // cable, so it is reported; what is checked is that an active link reports exactly one speed and
    // exactly one duplex mode (Cxbx-R EmuKrnlPhy.cpp PhyUpdateLinkState derives both from the
    // negotiated abilities).
    const DWORD known = XNET_ETHERNET_LINK_ACTIVE | XNET_ETHERNET_LINK_100MBPS | XNET_ETHERNET_LINK_10MBPS |
                        XNET_ETHERNET_LINK_FULL_DUPLEX | XNET_ETHERNET_LINK_HALF_DUPLEX;
    DWORD states[2];
    states[0] = PhyGetLinkState(FALSE); // cached state
    states[1] = PhyGetLinkState(TRUE);  // re-read from the PHY
    GEN_INFO(states[0], "PhyGetLinkState(FALSE)");
    GEN_INFO(states[1], "PhyGetLinkState(TRUE)");

    for (unsigned i = 0; i < 2; i++) {
        DWORD state = states[i];
        GEN_CHECK(state & ~known, 0, "no unknown flags");
        if (state & XNET_ETHERNET_LINK_ACTIVE) {
            DWORD speed = state & (XNET_ETHERNET_LINK_100MBPS | XNET_ETHERNET_LINK_10MBPS);
            DWORD duplex = state & (XNET_ETHERNET_LINK_FULL_DUPLEX | XNET_ETHERNET_LINK_HALF_DUPLEX);
            GEN_CHECK(speed == XNET_ETHERNET_LINK_100MBPS || speed == XNET_ETHERNET_LINK_10MBPS, TRUE,
                      "active link has one speed");
            GEN_CHECK(duplex == XNET_ETHERNET_LINK_FULL_DUPLEX || duplex == XNET_ETHERNET_LINK_HALF_DUPLEX, TRUE,
                      "active link has one duplex mode");
        }
    }

    TEST_END();
}
