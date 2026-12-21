#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "util/misc.h"
#include "assertions/defines.h"

TEST_FUNC(InterlockedCompareExchange)
{
    TEST_BEGIN();

    typedef struct _cmpxchg_test {
        LONG initial;
        LONG exchange;
        LONG comparand;
        LONG expected_return;
        LONG expected_dest;
    } cmpxchg_test;

    cmpxchg_test tests[] = {
        // Match: comparand == initial, so exchange happens
        { .initial = 5, .exchange = 10, .comparand = 5, .expected_return = 5, .expected_dest = 10 },
        // No match: comparand != initial, so no exchange
        { .initial = 5, .exchange = 10, .comparand = 3, .expected_return = 5, .expected_dest = 5 },
        // Zero case
        { .initial = 0, .exchange = 1, .comparand = 0, .expected_return = 0, .expected_dest = 1 },
        // Negative values
        { .initial = -1, .exchange = 42, .comparand = -1, .expected_return = -1, .expected_dest = 42 },
        { .initial = -1, .exchange = 42, .comparand = 0, .expected_return = -1, .expected_dest = -1 },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedCompareExchange(&dest, tests[i].exchange, tests[i].comparand);
        GEN_CHECK(ret, ==, tests[i].expected_return, "return value");
        GEN_CHECK(dest, ==, tests[i].expected_dest, "destination");
    }

    TEST_END();
}

TEST_FUNC(InterlockedDecrement)
{
    TEST_BEGIN();

    typedef struct _dec_test {
        LONG initial;
        LONG expected_return;
    } dec_test;

    dec_test tests[] = {
        { .initial = 1, .expected_return = 0 },
        { .initial = 0, .expected_return = -1 },
        { .initial = -1, .expected_return = -2 },
        { .initial = 100, .expected_return = 99 },
        { .initial = (LONG)0x80000000, .expected_return = 0x7FFFFFFF }, // Underflow wrap
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedDecrement(&dest);
        GEN_CHECK(ret, ==, tests[i].expected_return, "return value");
        GEN_CHECK(dest, ==, tests[i].expected_return, "destination");
    }

    TEST_END();
}

TEST_FUNC(InterlockedIncrement)
{
    TEST_BEGIN();

    typedef struct _inc_test {
        LONG initial;
        LONG expected_return;
    } inc_test;

    inc_test tests[] = {
        { .initial = 0, .expected_return = 1 },
        { .initial = -1, .expected_return = 0 },
        { .initial = 1, .expected_return = 2 },
        { .initial = 100, .expected_return = 101 },
        { .initial = 0x7FFFFFFF, .expected_return = (LONG)0x80000000 }, // Overflow wrap
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedIncrement(&dest);
        GEN_CHECK(ret, ==, tests[i].expected_return, "return value");
        GEN_CHECK(dest, ==, tests[i].expected_return, "destination");
    }

    TEST_END();
}

TEST_FUNC(InterlockedExchange)
{
    TEST_BEGIN();

    typedef struct _xchg_test {
        LONG initial;
        LONG new_value;
        LONG expected_return;
    } xchg_test;

    xchg_test tests[] = {
        { .initial = 0, .new_value = 5, .expected_return = 0 },
        { .initial = 5, .new_value = 0, .expected_return = 5 },
        { .initial = -1, .new_value = 42, .expected_return = -1 },
        { .initial = 0x12345678, .new_value = (LONG)0xDEADBEEF, .expected_return = 0x12345678 },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedExchange(&dest, tests[i].new_value);
        GEN_CHECK(ret, ==, tests[i].expected_return, "return value");
        GEN_CHECK(dest, ==, tests[i].new_value, "destination");
    }

    TEST_END();
}

TEST_FUNC(InterlockedExchangeAdd)
{
    TEST_BEGIN();

    typedef struct _xchgadd_test {
        LONG initial;
        LONG addend;
        LONG expected_return;
        LONG expected_dest;
    } xchgadd_test;

    xchgadd_test tests[] = {
        { .initial = 0, .addend = 5, .expected_return = 0, .expected_dest = 5 },
        { .initial = 10, .addend = -3, .expected_return = 10, .expected_dest = 7 },
        { .initial = -5, .addend = -5, .expected_return = -5, .expected_dest = -10 },
        { .initial = 0x7FFFFFFF, .addend = 1, .expected_return = 0x7FFFFFFF, .expected_dest = (LONG)0x80000000 },
    };

    for (unsigned i = 0; i < ARRAY_SIZE(tests); i++) {
        LONG dest = tests[i].initial;
        LONG ret = InterlockedExchangeAdd(&dest, tests[i].addend);
        GEN_CHECK(ret, ==, tests[i].expected_return, "return value");
        GEN_CHECK(dest, ==, tests[i].expected_dest, "destination");
    }

    TEST_END();
}

TEST_FUNC(InterlockedFlushSList)
{
    TEST_BEGIN();

    // Initialize an SList head
    SLIST_HEADER list_head;
    list_head.Alignment = 0; // Initializes Depth=0, Next.Next=NULL

    // Flushing an empty list should return NULL
    PSINGLE_LIST_ENTRY result = InterlockedFlushSList(&list_head);
    GEN_CHECK(result, ==, NULL, "flush empty list");

    // Push some entries then flush
    SLIST_ENTRY entry1, entry2, entry3;
    InterlockedPushEntrySList(&list_head, &entry1);
    InterlockedPushEntrySList(&list_head, &entry2);
    InterlockedPushEntrySList(&list_head, &entry3);

    // Flush should return pointer to first (most recently pushed) entry
    result = InterlockedFlushSList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry3, "flush returns head");

    // After flush, list should be empty
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, NULL, "list empty after flush");

    TEST_END();
}

TEST_FUNC(InterlockedPopEntrySList)
{
    TEST_BEGIN();

    SLIST_HEADER list_head;
    list_head.Alignment = 0;

    // Pop from empty list returns NULL
    PSINGLE_LIST_ENTRY result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, NULL, "pop empty list");

    // Push one entry and pop it
    SLIST_ENTRY entry1;
    InterlockedPushEntrySList(&list_head, &entry1);
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry1, "pop single entry");

    // List should now be empty again
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, NULL, "pop after single removed");

    // Push multiple, pop in LIFO order
    SLIST_ENTRY entry2, entry3;
    InterlockedPushEntrySList(&list_head, &entry1);
    InterlockedPushEntrySList(&list_head, &entry2);
    InterlockedPushEntrySList(&list_head, &entry3);

    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry3, "LIFO pop 1");
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry2, "LIFO pop 2");
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry1, "LIFO pop 3");

    TEST_END();
}

TEST_FUNC(InterlockedPushEntrySList)
{
    TEST_BEGIN();

    SLIST_HEADER list_head;
    list_head.Alignment = 0;

    SLIST_ENTRY entry1, entry2, entry3;

    // Push onto empty list returns NULL (previous head)
    PSINGLE_LIST_ENTRY result = InterlockedPushEntrySList(&list_head, &entry1);
    GEN_CHECK(result, ==, NULL, "push to empty list");

    // Push second entry returns previous head (entry1)
    result = InterlockedPushEntrySList(&list_head, &entry2);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry1, "push returns prev head 1");

    // Push third entry returns previous head (entry2)
    result = InterlockedPushEntrySList(&list_head, &entry3);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry2, "push returns prev head 2");

    // Verify LIFO order by popping
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry3, "verify LIFO 1");
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry2, "verify LIFO 2");
    result = InterlockedPopEntrySList(&list_head);
    GEN_CHECK(result, ==, (PSINGLE_LIST_ENTRY)&entry1, "verify LIFO 3");

    TEST_END();
}
