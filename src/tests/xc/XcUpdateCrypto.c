#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"
#include "assertions/xc.h"

TEST_FUNC(XcUpdateCrypto)
{
    TEST_BEGIN();

    // XcUpdateCrypto installs the non-NULL entries of pNewVector into the kernel's crypto function
    // table and returns the ROM (default) table in pROMVector (Cxbx-R EmuKrnlXc.cpp, nboxkrnl
    // xc/crypto.cpp). pNewVector is dereferenced unconditionally there, so it must not be NULL:
    // pass an all-NULL vector, which replaces nothing.
    CRYPTO_VECTOR no_change;
    memset(&no_change, 0, sizeof(no_change));
    CRYPTO_VECTOR rom_vector;
    memset(&rom_vector, 0, sizeof(rom_vector));
    XcUpdateCrypto(&no_change, &rom_vector);

    // Restore the table from the ROM vector at once, in case a kernel copied the NULL entries.
    // Nothing replaced the table before this test, so the ROM vector is the current table.
    CRYPTO_VECTOR rom_vector2;
    memset(&rom_vector2, 0, sizeof(rom_vector2));
    if (rom_vector.pXcSHAInit && rom_vector.pXcSHAUpdate && rom_vector.pXcSHAFinal) {
        XcUpdateCrypto(&rom_vector, &rom_vector2);
    }

    // ROM vector should have valid function pointers
    GEN_CHECK(rom_vector.pXcSHAInit != NULL, TRUE, "ROM SHAInit not NULL");
    GEN_CHECK(rom_vector.pXcSHAUpdate != NULL, TRUE, "ROM SHAUpdate not NULL");
    GEN_CHECK(rom_vector.pXcSHAFinal != NULL, TRUE, "ROM SHAFinal not NULL");
    GEN_CHECK(rom_vector.pXcRC4Key != NULL, TRUE, "ROM RC4Key not NULL");
    GEN_CHECK(rom_vector.pXcRC4Crypt != NULL, TRUE, "ROM RC4Crypt not NULL");
    GEN_CHECK(rom_vector.pXcHMAC != NULL, TRUE, "ROM HMAC not NULL");
    GEN_CHECK(memcmp(&rom_vector, &rom_vector2, sizeof(rom_vector)) == 0, TRUE, "ROM vector stable");

    // The crypto exports must still work after the no-op update.
    // SHA-1("abc") = A9993E36 4706816A BA3E2571 7850C26C 9CD0D89D (FIPS 180-1)
    UCHAR expected_abc[] = {
        0xA9, 0x99, 0x3E, 0x36, 0x47, 0x06, 0x81, 0x6A, 0xBA, 0x3E,
        0x25, 0x71, 0x78, 0x50, 0xC2, 0x6C, 0x9C, 0xD0, 0xD8, 0x9D
    };
    if (rom_vector.pXcSHAInit && rom_vector.pXcSHAUpdate && rom_vector.pXcSHAFinal) {
        assert_hashed_result((PUCHAR)"abc", 3, expected_abc, "SHA1(abc) after update");
    }

    // Replacing the table with custom functions is not tested: it would affect every later crypto
    // operation of the kernel.

    TEST_END();
}
