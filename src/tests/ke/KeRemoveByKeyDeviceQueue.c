#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeRemoveByKeyDeviceQueue)
{
    TEST_BEGIN();

    KDEVICE_QUEUE queue;
    KDEVICE_QUEUE_ENTRY entry1, entry2, entry3;

    KeInitializeDeviceQueue(&queue);
    KeInsertByKeyDeviceQueue(&queue, &entry1, 0); // starts device
    KeInsertByKeyDeviceQueue(&queue, &entry2, 100);
    KeInsertByKeyDeviceQueue(&queue, &entry3, 200);

    // Remove by key: the first entry whose SortKey >= the given key (NT semantics)
    PKDEVICE_QUEUE_ENTRY removed = KeRemoveByKeyDeviceQueue(&queue, 150);
    GEN_CHECK(removed, &entry3, "first entry with key >= 150");
    GEN_CHECK(entry3.Inserted, FALSE, "removed entry not inserted");

    // No entry has a key >= 150 any more: the head entry is returned
    removed = KeRemoveByKeyDeviceQueue(&queue, 150);
    GEN_CHECK(removed, &entry2, "no key >= 150: head entry");

    // Empty: returns NULL and the queue is no longer busy
    removed = KeRemoveByKeyDeviceQueue(&queue, 0);
    GEN_CHECK(removed == NULL, TRUE, "empty returns NULL");
    GEN_CHECK(queue.Busy, FALSE, "busy cleared");

    TEST_END();
}
