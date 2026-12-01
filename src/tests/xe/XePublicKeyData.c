#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(XePublicKeyData)
{
    TEST_BEGIN();

    // XePublicKeyData is the 284-byte RSA public key blob used to verify XBE signatures. Every known
    // key (retail, debug, Chihiro; see Cxbx-R EmuKrnlXe.cpp) starts with the same 20-byte header:
    // magic "RSA1", blob size 0x108, bit length 2048, max data length 255, public exponent 65537,
    // followed by the 256-byte modulus.
    static const UCHAR expected_header[20] = {
        0x52, 0x53, 0x41, 0x31, // "RSA1"
        0x08, 0x01, 0x00, 0x00, // 0x108
        0x00, 0x08, 0x00, 0x00, // 2048 bits
        0xFF, 0x00, 0x00, 0x00, // 255
        0x01, 0x00, 0x01, 0x00, // 65537
    };
    GEN_CHECK_ARRAY(XePublicKeyData, expected_header, sizeof(expected_header), "key header");

    // The modulus must not be empty
    BOOL modulus_nonzero = FALSE;
    for (ULONG i = sizeof(expected_header); i < sizeof(expected_header) + 256; i++) {
        if (XePublicKeyData[i] != 0) {
            modulus_nonzero = TRUE;
            break;
        }
    }
    GEN_CHECK(modulus_nonzero, TRUE, "modulus not all zeros");

    // Which key the console has (retail modulus starts d3 d7 4e e5, debug 9b 83 d4 d5)
    GEN_INFO(*(ULONG*)&XePublicKeyData[20], "modulus first dword");

    TEST_END();
}
