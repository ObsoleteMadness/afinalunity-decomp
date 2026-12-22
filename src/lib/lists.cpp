#include "platform.h"
#include "diff.h"
#include "lists.h"
#include "trace.h"
#include <stddef.h>

extern "C" void *_ncalloc(unsigned bytes, const char *tag, const char *file, int line);
void sprite_free(void *data, const char *file, int line);

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
static const char list_file[] = "lists.cpp";
enum { list_reclaim_line = 0x175 };
#else
undefined4 config_error_exit_code();
void sttng_fatal_error(undefined4 code, char *message, undefined4 unused);
static const char list_file[] = "..\\lib\\lists.cpp";
enum { list_reclaim_line = 0x174 };
#endif

enum { list_pool_slots = 512, list_slot_free = 0x52464545, list_slot_used = 0x53554445 };

/** @brief Holds a list node and its allocation guard tag. */
struct ListSlot {
    dword tag;
    ListNode node;
};

/** @brief Owns a block of list nodes and links it into the allocator's pool chain. */
struct ListPool {
    ListSlot slots[list_pool_slots];
    int cursor; // Index where the next free-slot scan starts.
    int free_count;
    int reclaimable; // Allows this pool to be freed once all its nodes are returned.
    dword last_tick;
    dword first_node;
    dword end_node; // Exclusive upper bound for node addresses in the pool.
    ListPool *next;
    ListPool *previous;
};

typedef char ListSlotLayout[sizeof(ListSlot) == 0x10 && offsetof(ListSlot, node) == 4 ? 1 : -1];
typedef char ListPoolLayout[sizeof(ListPool) == 0x2020 && offsetof(ListPool, cursor) == 0x2000 ? 1 : -1];

/** @brief Pool selected for the next node allocation.
 *  @note [data] DOS 0x20fb8c, Mac 0x10003584. */
static ListPool *current_pool;

/** @brief Finds the head of the pool chain from the current pool. */
static inline ListPool *first_pool()
{
    ListPool *pool = current_pool;
    if (pool != 0) {
        while (pool->previous != 0)
            pool = pool->previous;
    }
    return pool;
}

/** @brief Releases every list pool during shutdown.
 *  @note [dec] DOS 0x2adfc, Mac 0x189288. */
void lists_2adfc()
{
    ListPool *pool = first_pool();
    while (pool != 0) {
        ListPool *next = pool->next;
        sprite_free(pool, list_file, 0x99);
        pool = next;
    }
    current_pool = 0;
}

/** @brief Allocates a pool and appends it to the pool chain.
 *  @note [dec] DOS 0x2ae75, Mac 0x189314. */
void lists_2ae75()
{
    ListPool *pool = (ListPool *)_ncalloc(sizeof(ListPool), "LIST_MEM", list_file, 0xaa);
    if (pool == 0) {
#if defined(PLATFORM_MAC)
        mac_fatal_error(1, "No memory for list pool.");
#else
        trace("%s\n", "No memory for list pool.");
        trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", list_file, 0xad);
        sttng_fatal_error(0, "No memory for list pool.", config_error_exit_code());
#endif
    }
    ListPool *tail = current_pool;
    if (tail != 0) {
        while (tail->next != 0)
            tail = tail->next;
        tail->next = pool;
        tail->reclaimable = 1;
    }
    pool->previous = tail;
    pool->next = 0;
    pool->reclaimable = 0;
    pool->free_count = list_pool_slots;
    pool->cursor = 0;
    pool->last_tick = diff_game_clock();
    pool->first_node = (dword)&pool->slots[0].node;
    pool->end_node = pool->first_node + sizeof(pool->slots);
    for (int index = 0; index < list_pool_slots; ++index)
        pool->slots[index].tag = list_slot_free;
    current_pool = pool;
}

/** @brief Reserves one node and stamps the pool with the game clock.
 *  @note [dec] DOS 0x2b000, Mac 0x189474. */
ListNode *lists_2b000()
{
    if (current_pool == 0)
        lists_2ae75();
    ListSlot *slot;
    do {
        if (current_pool->free_count < 0x14 || current_pool->cursor > 0x1ec)
            lists_2b318();
        slot = &current_pool->slots[current_pool->cursor];
        ++current_pool->cursor;
    } while (slot->tag != list_slot_free);
    slot->tag = list_slot_used;
    current_pool->last_tick = diff_game_clock();
    --current_pool->free_count;
    return &slot->node;
}

/** @brief Walks every allocated list pool and prints diagnostics to the mono monitor for any slot
 *  whose guard tag is neither @c list_slot_free ('EEFR') nor @c list_slot_used ('EDUS').
 *  @note [dec] DOS 0x2b0a4, 319 bytes. The original binary passes only the slot address to the
 *  two-specifier "Unit Address: %x index: %d\n" format string; preserved for exact codegen. */
void lists_validate_pools()
{
    ListPool *pool = 0;
    ListPool *head_pool = 0;
    unsigned int slot_index;

    if (current_pool == 0)
        return;
    for (pool = current_pool; pool != 0; pool = head_pool->previous)
        head_pool = pool;
    for (pool = head_pool; pool != 0; pool = pool->next) {
        for (slot_index = 0; slot_index < list_pool_slots; slot_index++) {
            if (pool->slots[slot_index].tag != list_slot_free && pool->slots[slot_index].tag != list_slot_used) {
                trace("ERROR: Possible overwrite in lists.");
                trace("Unit Address: %x index: %d\n", &pool->slots[slot_index]);
                trace("------------------------------------------\n");
                trace("node: %x\n", pool->slots[slot_index].node.data);
                trace("user: %x\n", pool->slots[slot_index].node.reserved_04);
                trace("next: %x\n", pool->slots[slot_index].node.next);
            }
        }
    }
}

/** @brief Returns a node to its pool and clears its fields.
 *  @note [dec] DOS 0x2b1e3, Mac 0x189550. The recovered body checks
 *  pool bounds and slot alignment before reading the tag. */
void lists_2b1e3(ListNode *node)
{
    int found;
    ListSlot *slot;
    ListPool *it;
    ListPool *pool;
    found = 0;
    it = 0;
    pool = 0;
    for (it = current_pool; it != 0; it = pool->previous)
        pool = it;
    if (pool == 0) {
        trace("Error freeing list structure.\n");
        return;
    }
    slot = (ListSlot *)((char *)node - 4);
    if (slot->tag != list_slot_used) {
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n",
              "Free of a corrupt list node from allocation table.", list_file, 0x12a);
        return;
    }
    do {
        if ((dword)node >= pool->first_node && (dword)node < pool->end_node) {
            ++pool->free_count;
            slot->tag = list_slot_free;
            slot->node.data = 0;
            slot->node.reserved_04 = 0;
            slot->node.next = 0;
            found = 1;
        }
        pool = pool->next;
    } while (pool != 0 && found == 0);
    if (found == 0)
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n",
              "Couldn’t find list in allocation table\n", list_file, 0x147);
}

/** @brief Reclaims empty older pools and selects a pool for the next allocation.
 *  @note [dec] DOS 0x2b318, Mac 0x18966c. The empty-chain case follows
 *  the Mac implementation and allocates the initial pool. */
void lists_2b318()
{
    ListPool *pool = first_pool();
    while (pool != 0) {
        if (pool->free_count == list_pool_slots && pool->reclaimable) {
            ListPool *previous = pool->previous;
            ListPool *next = pool->next;
            if (previous != 0)
                previous->next = next;
            if (next != 0)
                next->previous = previous;
            ListPool *resume = previous == 0 ? next : previous;
            if (current_pool == pool)
                current_pool = resume;
            sprite_free(pool, list_file, list_reclaim_line);
            pool = resume;
        } else {
            if (pool->free_count > current_pool->free_count + 0x40)
                current_pool = pool;
            pool = pool->next;
        }
    }
    if (current_pool == 0 || current_pool->free_count < 0x40)
        lists_2ae75();
    current_pool->cursor = 0;
}

/** @brief Prepends a node and returns the new head.
 *  @note [dec] DOS 0x2b4c5, Mac 0x1897e8. */
void *lists_push_front(void *head, void *data)
{
    ListNode *node = lists_2b000();
    node->data = data;
    node->next = (ListNode *)head;
    return node;
}

/** @brief Appends a new node and returns the head.
 *  @note [dec] DOS 0x2b4fa, Mac 0x189830. */
void *lists_append(void *head, void *data)
{
    ListNode *node = lists_2b000();
    node->data = data;
    node->next = 0;
    if (head == 0)
        return node;
    ListNode *tail = (ListNode *)head;
    while (tail->next != 0)
        tail = tail->next;
    tail->next = node;
    return head;
}

/** @brief Allocates a list node, links it immediately after @p after, and returns @p after.
 *  @param after  existing node to insert after.
 *  @param data   payload pointer stored in the new node.
 *  @note [dec] DOS 0x2b561, 65 bytes. */
ListNode *lists_insert_after(ListNode *after, void *data)
{
    ListNode *node = lists_2b000();
    node->data = data;
    node->next = after->next;
    after->next = node;
    return after;
}

/** @brief Concatenates two chains and returns the resulting head.
 *  @note [dec] DOS 0x2b5a2, Mac 0x1898b4. */
void *lists_2b5a2(void *first, void *second)
{
    ListNode *tail;
    if (first == 0)
        return second;
    if (second == 0)
        return first;
    for (tail = (ListNode *)first; tail->next != 0; tail = tail->next)
        ;
    tail->next = (ListNode *)second;
    return first;
}

/** @brief Calls an optional payload callback and releases every node.
 *  @note [dec] DOS 0x2b5fd, Mac 0x1898f8. */
void lists_for_each(void *head, ListRelease release)
{
    ListNode *node = (ListNode *)head;
    if (node == 0)
        return;
    ListNode *next = node->next;
    while (next != 0) {
        if (release != 0)
            release(node->data);
        node->next = 0;
        lists_2b1e3(node);
        node = next;
        next = node->next;
    }
    if (release != 0)
        release(node->data);
    node->next = 0;
    lists_2b1e3(node);
}

/** @brief Returns the node at the given zero-based index.
 *  @note [dec] DOS 0x2b68e, Mac 0x1899b0. */
ListNode *lists_nth(void *head, int index)
{
    ListNode *node = (ListNode *)head;
    for (int step = 0; step < index && node != 0; ++step)
        node = node->next;
    return node;
}

/** @brief Counts the nodes in a chain.
 *  @note [dec] DOS 0x2b6da, Mac 0x1899ec. */
int lists_2b6da(void *head)
{
    int count = 0;
    for (ListNode *node = (ListNode *)head; node != 0; node = node->next)
        ++count;
    return count;
}

/** @brief Returns the index of a payload or -1 if it is absent.
 *  @note [dec] DOS 0x2b71a, Mac 0x189a20. */
int lists_2b71a(void *head, void *data)
{
    int index = 0;
    for (ListNode *node = (ListNode *)head; node != 0; node = node->next, ++index) {
        if (node->data == data)
            return index;
    }
    return -1;
}

/** @brief Removes the first node containing the given payload and returns the head.
 *  @note [dec] DOS 0x2b76f, Mac 0x189a68. The payload remains owned by the caller. */
void *lists_find_prev(void *head, void *data)
{
    ListNode *prev;
    ListNode *node;
    if (head == 0)
        return 0;
    prev = 0;
    node = (ListNode *)head;
    while (node != 0 && node->data != data) {
        prev = node;
        node = node->next;
    }
    if (node == 0)
        return head;
    if (prev == 0)
        head = ((ListNode *)head)->next;
    else
        prev->next = node->next;
    node->next = 0;
    lists_2b1e3(node);
    return head;
}

/** @brief Returns the first node containing the given payload.
 *  @note [dec] DOS 0x2b80e, Mac 0x189b20. */
void *lists_find_node(void *head, void *data)
{
    ListNode *node = (ListNode *)head;
    while (node != 0 && node->data != data)
        node = node->next;
    return node;
}

/** @brief Searches @p head for a node whose payload satisfies @p compare(node->data, key) == 0.
 *  @param head     first node of the list to scan.
 *  @param key      caller-supplied key passed as the second argument to @p compare.
 *  @param compare  predicate returning 0 on match.
 *  @return The original @p head pointer if any node matches, or 0 if none does (matching the original binary).
 *  @note [dec] DOS 0x2b856, 81 bytes. */
ListNode *lists_find_matching(ListNode *head, void *key, int (*compare)(void *, void *))
{
    ListNode *orig_head = head;
    for (; head != 0; head = head->next) {
        if (compare(head->data, key) == 0)
            return orig_head;
    }
    return 0;
}

/** @brief Copies one node without linking it to the original chain.
 *  @note [dec] DOS 0x2b8a7, Mac 0x189b58. */
ListNode *lists_2b8a7(const ListNode *original)
{
    ListNode *node = lists_2b000();
    node->next = 0;
    node->data = original->data;
    node->reserved_04 = original->reserved_04;
    return node;
}

/** @brief Orders list nodes in place using the supplied comparison.
 *  @note [dec] DOS 0x2b8eb, Mac 0x189bac. Both exchange links in
 *  the same order, including the special case for adjacent nodes. */
ListNode *lists_2b8eb(ListNode **head, ListCompare compare)
{
    ListNode **first;
    ListNode **next;
    for (first = head; *first != 0; first = &(*first)->next) {
        for (next = &(*first)->next; *next != 0; next = &(*next)->next) {
            if (compare(*first, *next) > 0) {
                ListNode *a;
                ListNode *b;
                ListNode *c;
                ListNode *d;
                a = *first;
                b = (*first)->next;
                c = *next;
                d = (*next)->next;
                (*first)->next = d;
                *first = c;
                if (c == b) {
                    (*first)->next = a;
                    next = &(*first)->next;
                } else {
                    (*next)->next = b;
                    *next = a;
                }
            }
        }
    }
    return *head;
}
