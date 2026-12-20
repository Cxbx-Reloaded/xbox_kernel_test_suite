#include <xboxkrnl/xboxkrnl.h>
#include <stdlib.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(RtlCaptureStackBackTrace)
{
    TEST_BEGIN();

    ULONG frame_size = 10;
    PULONG frames_expected = (PULONG)malloc(frame_size * sizeof(ULONG));
    PULONG frames_test = (PULONG)malloc(frame_size * sizeof(ULONG));

    // First, we need to collect frames_expected to perform later tests.
    frame_size = RtlWalkFrameChain((PVOID*)frames_expected, frame_size, 0);
    if (!frame_size) {
        // If we are not getting any return size, force fail.
        GEN_CHECK(frame_size, ==, 1, "frame_size");
    }
    else {
        // Check all frames capture without any skip.
        ULONG frames_skip = 1; // We want to skip at least one due to the fact it point to first call within kernel.
        ULONG frames_capture = frame_size - 1;

        ULONG frames_hash_expected = 0, frames_hash_test = 0;
        USHORT frames_count = RtlCaptureStackBackTrace(frames_skip, frames_capture, (PVOID*)frames_test, &frames_hash_test);

        GEN_CHECK(frames_count, ==, frames_capture, "frames_count1");

        PULONG frames_expected_offset = frames_expected + frames_skip;
        GEN_CHECK_ARRAY(frames_test, ==, frames_expected_offset, frames_count, "frames1");

        for (unsigned i = frames_skip; i < frames_skip + frames_count; i++) {
            frames_hash_expected += frames_expected[i];
        }
        GEN_CHECK(frames_hash_test, ==, frames_hash_expected, "frames_hash1");

        // Choose specific portion of the frames we want to check against.
        frames_skip = frame_size / 2;
        frames_capture = frame_size / 2;

        frames_hash_expected = frames_hash_test = 0;
        frames_count = RtlCaptureStackBackTrace(frames_skip, frames_capture, (PVOID*)frames_test, &frames_hash_test);

        GEN_CHECK(frames_count, ==, frames_capture, "frames_count2");

        frames_expected_offset = frames_expected + frames_skip;
        GEN_CHECK_ARRAY(frames_test, ==, frames_expected_offset, frames_count, "frames2");

        for (unsigned i = frames_skip; i < frames_skip + frames_count; i++) {
            frames_hash_expected += frames_expected[i];
        }
        GEN_CHECK(frames_hash_test, ==, frames_hash_expected, "frames_hash2");

        // Choose specific portion of the frames we want to check against.
        frames_skip = frame_size / 2;
        frames_capture = frames_skip / 2;

        frames_hash_expected = frames_hash_test = 0;
        frames_count = RtlCaptureStackBackTrace(frames_skip, frames_capture, (PVOID*)frames_test, &frames_hash_test);

        GEN_CHECK(frames_count, ==, frames_capture, "frames_count3");

        frames_expected_offset = frames_expected + frames_skip;
        GEN_CHECK_ARRAY(frames_test, ==, frames_expected_offset, frames_count, "frames3");

        for (unsigned i = frames_skip; i < frames_skip + frames_count; i++) {
            frames_hash_expected += frames_expected[i];
        }
        GEN_CHECK(frames_hash_test, ==, frames_hash_expected, "frames_hash3");
    }

    free(frames_expected);
    free(frames_test);

    TEST_END();
}

void stub_RtlGetCallersAddress(PVOID* CallerAddress_test, PVOID* CallersCaller_test, PULONG CallerAddress_expected)
{
    *CallerAddress_expected = (ULONG)__builtin_return_address(0);
    RtlGetCallersAddress(CallerAddress_test, CallersCaller_test);
}

TEST_FUNC(RtlGetCallersAddress)
{
    TEST_BEGIN();

    ULONG CallerAddress_test, CallersCaller_test, CallerAddress_expected;
    ULONG CallersCaller_expected = (ULONG)__builtin_return_address(0);

    stub_RtlGetCallersAddress((PVOID*)&CallerAddress_test, (PVOID*)&CallersCaller_test, &CallerAddress_expected);

    GEN_CHECK(CallerAddress_test, ==, CallerAddress_expected, "CallerAddress");

    GEN_CHECK(CallersCaller_test, ==, CallersCaller_expected, "CallersCaller");

    TEST_END();
}

// Global rather than on the stack, so the walks cannot pick up copies of each other.
#define WALK_COUNT 20
static ULONG walk_callers[WALK_COUNT];
static ULONG walk_stub_callers[WALK_COUNT];
static ULONG walk_test_callers[WALK_COUNT]; // reused by tests #2, #4 and #5

// stack calls to see how RtlWalkFrameChain work internally.
static ULONG stub_RtlWalkFrameChain4of4(PVOID* Callers, ULONG Count)
{
    return RtlWalkFrameChain(Callers, Count, 0/*Flags parameter is unused*/);
}
static ULONG stub_RtlWalkFrameChain3of4(PVOID* Callers, ULONG Count)
{
    return stub_RtlWalkFrameChain4of4(Callers, Count);
}
static ULONG stub_RtlWalkFrameChain2of4(PVOID* Callers, ULONG Count)
{
    return stub_RtlWalkFrameChain3of4(Callers, Count);
}
static ULONG stub_RtlWalkFrameChain1of4(PVOID* Callers, ULONG Count)
{
    return stub_RtlWalkFrameChain2of4(Callers, Count);
}

TEST_FUNC(RtlWalkFrameChain)
{
    TEST_BEGIN();

    // NOTE: the Flags parameter is unused; the kernel walks the same frames whatever its value (see Test #5).

    // Test #1: walk from this function first; the walks below are compared with it.
    memset(walk_callers, 0, sizeof(walk_callers));
    ULONG total = RtlWalkFrameChain((PVOID*)walk_callers, WALK_COUNT, 0/*Flags parameter is unused*/);
    GEN_CHECK(total, !=, 0, "total");
    // The walk stops at the start of the thread, a few frames up (6 on retail hardware). It must leave
    // room for the four stub frames of Test #3; a walk that runs on to the buffer end is a kernel flaw.
    GEN_CHECK(total, <=, WALK_COUNT - 4, "total");
    for (ULONG i = 0; i < WALK_COUNT; i++) {
        if (i < total) {
            GEN_CHECK_ARRAY_DIRECT(walk_callers[i], !=, 0, "walk_callers", i);
        }
        else {
            GEN_CHECK_ARRAY_DIRECT(walk_callers[i], ==, 0, "walk_callers", i);
        }
    }

    // Test #2: a count of zero returns zero and writes nothing.
    memset(walk_test_callers, 0, sizeof(walk_test_callers));
    ULONG total_zero = RtlWalkFrameChain((PVOID*)walk_test_callers, 0, 0/*Flags parameter is unused*/);
    GEN_CHECK(total_zero, ==, 0, "total_zero");
    for (ULONG i = 0; i < WALK_COUNT; i++) {
        GEN_CHECK_ARRAY_DIRECT(walk_test_callers[i], ==, 0, "walk_zero_callers", i);
    }

    // Test #3: walk through four stub calls.
    memset(walk_stub_callers, 0, sizeof(walk_stub_callers));
    ULONG total_stub = stub_RtlWalkFrameChain1of4((PVOID*)walk_stub_callers, WALK_COUNT);

    // The walk goes on past this function up to the start of the thread, so its length depends
    // on the callers of this test; from the stubs it must be exactly the four stub frames longer.
    GEN_CHECK(total_stub, ==, total + 4, "total_stub");

    // We are checking for child calls in this function for verification.
    GEN_CHECK_RANGE(walk_stub_callers[0], (ULONG)(PVOID)stub_RtlWalkFrameChain4of4, 0x50, "walk_stub_callers[0]");
    GEN_CHECK_RANGE(walk_stub_callers[1], (ULONG)(PVOID)stub_RtlWalkFrameChain3of4, 0x30, "walk_stub_callers[1]");
    GEN_CHECK_RANGE(walk_stub_callers[2], (ULONG)(PVOID)stub_RtlWalkFrameChain2of4, 0x30, "walk_stub_callers[2]");
    GEN_CHECK_RANGE(walk_stub_callers[3], (ULONG)(PVOID)stub_RtlWalkFrameChain1of4, 0x30, "walk_stub_callers[3]");

    // We don't check test_RtlWalkFrameChain as it can change at any time, but past it
    // both walks must see the same frames.
    for (ULONG i = 1; i < total && i + 4 < WALK_COUNT; i++) {
        GEN_CHECK_ARRAY_DIRECT(walk_stub_callers[i + 4], ==, walk_callers[i], "walk_stub_callers", i + 4);
    }

    // Test #4: a count smaller than the depth returns that count and writes only that many frames.
    ULONG count_short = 3;
    memset(walk_test_callers, 0, sizeof(walk_test_callers));
    ULONG total_short = stub_RtlWalkFrameChain1of4((PVOID*)walk_test_callers, count_short);
    GEN_CHECK(total_short, ==, count_short, "total_short");
    for (ULONG i = 0; i < WALK_COUNT; i++) {
        if (i < count_short) {
            GEN_CHECK_ARRAY_DIRECT(walk_test_callers[i], ==, walk_stub_callers[i], "walk_stub_short_callers", i);
        }
        else {
            GEN_CHECK_ARRAY_DIRECT(walk_test_callers[i], ==, 0, "walk_stub_short_callers", i);
        }
    }

    // Test #5: flags 1 walks the same frames as flags 0.
    // On NT, Flags = 1 asks RtlWalkFrameChain to walk the user-mode stack instead of the kernel
    // stack. The Xbox kernel has no user mode and ignores Flags: with 1 it walks the same frames
    // as with 0. This is the only check that shows it.
    memset(walk_test_callers, 0, sizeof(walk_test_callers));
    ULONG total_flags = RtlWalkFrameChain((PVOID*)walk_test_callers, WALK_COUNT, 1);
    GEN_CHECK(total_flags, ==, total, "total_flags");
    for (ULONG i = 1; i < total; i++) {
        GEN_CHECK_ARRAY_DIRECT(walk_test_callers[i], ==, walk_callers[i], "walk_flags_callers", i);
    }

    TEST_END();
}
