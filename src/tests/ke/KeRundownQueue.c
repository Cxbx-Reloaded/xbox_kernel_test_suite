#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeRundownQueue)
{
    TEST_BEGIN();

    KQUEUE queue;
    LIST_ENTRY entry1, entry2, entry3;
    LARGE_INTEGER zero = {0};

    // --- Empty queue: returns NULL ---
    KeInitializeQueue(&queue, 1);
    PLIST_ENTRY list = KeRundownQueue(&queue);
    GEN_CHECK(list == NULL, TRUE, "empty queue returns NULL");

    // --- Rundown returns the remaining entries as a list without the head ---
    KeInitializeQueue(&queue, 1);
    KeInsertQueue(&queue, &entry1);
    KeInsertQueue(&queue, &entry2);
    KeInsertQueue(&queue, &entry3);
    // Associate this thread with the queue (KeRemoveQueue) so rundown has a thread to detach
    PLIST_ENTRY removed = KeRemoveQueue(&queue, KernelMode, &zero);
    GEN_CHECK(removed, &entry1, "entry1 removed");
    GEN_CHECK(KeGetCurrentThread()->Queue, &queue, "thread associated with queue");

    list = KeRundownQueue(&queue);
    GEN_CHECK(list, &entry2, "first remaining entry returned");
    // The list head is unlinked: the remaining entries form their own circular list
    GEN_CHECK(entry2.Flink, &entry3, "entry2.Flink");
    GEN_CHECK(entry3.Flink, &entry2, "entry3.Flink");
    GEN_CHECK(entry2.Blink, &entry3, "entry2.Blink");
    // Threads are detached from the queue
    GEN_CHECK(KeGetCurrentThread()->Queue == NULL, TRUE, "thread no longer associated");

    TEST_END();
}
