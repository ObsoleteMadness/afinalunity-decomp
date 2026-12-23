#include "platform.h"
#include "diff.h"
#include "lists.h"
#include "trace.h"
#include <stddef.h>

extern "C" void *mem_alloc(unsigned bytes, const char *tag, const char *file, int line);
void mem_free(void *data, const char *file, int line);

#if defined(PLATFORM_MAC)
void mac_fatal_error(int code, char *message);
static const char list_file[] = "lists.cpp";
enum { list_reclaim_line = 0x175 };
#else
int config_error_exit_code();
void sttng_fatal_error(int code, char *message, int unused);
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
 *  @note [asm] DOS 0x2adfc, Mac 0x189288. */
void lists_free_pools()
{
  ListPool *pool;
  ListPool *next;
  if (current_pool != 0) {
    pool = current_pool;
    while (pool->previous != 0) {
      ;
      pool = pool->previous;
    }
    while (pool != 0) {
      next = pool->next;
      mem_free(pool, (char *)list_file, 0x99);
      pool = next;
    }
    current_pool = 0;
  }
}

/** @brief Allocates a pool, appends it to the pool chain and makes it current.
 *  @note [asm] DOS 0x2ae75, Mac 0x189314. */
void lists_add_pool()
{
    int index;
    ListPool *pool;
    ListPool *tail;

    pool = 0;
    tail = 0;
    pool = (ListPool *)mem_alloc(sizeof(ListPool), "LIST_MEM", list_file, 0xaa);
    if (pool == 0) {
#if defined(PLATFORM_MAC)
        mac_fatal_error(1, "No memory for list pool.");
#else
        trace("%s\n", "No memory for list pool.");
        trace("*FATAL ERROR IN FILE: %s  LINE: %d\n", list_file, 0xad);
        sttng_fatal_error(0, "No memory for list pool.", config_error_exit_code());
#endif
    }
    if (current_pool != 0) {
        tail = current_pool;
        while (tail->next != 0)
            tail = tail->next;
        tail->next = pool;
        pool->previous = tail;
        pool->next = 0;
        tail->reclaimable = 1;
    }
    else {
        pool->next = 0;
        pool->previous = 0;
    }
    pool->reclaimable = 0;
    pool->free_count = list_pool_slots;
    pool->cursor = 0;
    pool->last_tick = g_game_clock;
    pool->first_node = (dword)&pool->slots[0].node;
    pool->end_node = (dword)&pool->slots[list_pool_slots].node;
    for (index = 0; index < list_pool_slots; index++)
        pool->slots[index].tag = list_slot_free;
    current_pool = pool;
}

/** @brief Reserves one node and stamps the pool with the game clock.
 *  @note [dec] DOS 0x2b000, Mac 0x189474. */
ListNode *lists_alloc_node()
{
    if (current_pool == 0)
        lists_add_pool();
    ListSlot *slot;
    do {
        if (current_pool->free_count < 0x14 || current_pool->cursor > 0x1ec)
            lists_compact_pools();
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
                trace("user: %x\n", pool->slots[slot_index].node.extra);
                trace("next: %x\n", pool->slots[slot_index].node.next);
            }
        }
    }
}

/** @brief Returns a node to its pool and clears its fields.
 *  @note [dec] DOS 0x2b1e3, Mac 0x189550. The recovered body checks
 *  pool bounds and slot alignment before reading the tag. */
void lists_free_node(ListNode *node)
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
            slot->node.extra = 0;
            slot->node.next = 0;
            found = 1;
            break;
        }
        pool = pool->next;
    } while (pool != 0 && found == 0);
    if (found == 0)
        trace("ERROR: %s\nFILE: %s\nLINE: %d\n",
              "Couldn't find list in allocation table\n", list_file, 0x147);
}

/** @brief Frees pools that are empty and no longer the newest, and selects the pool with clearly the most free nodes for the next allocation.
 *  @note [asm] DOS 0x2b318, Mac 0x18966c. */
void lists_compact_pools()
{
    int pool_count;
    int used;
    ListPool *other;
    ListPool *pool;

    pool_count = 0;
    used = 0;
    pool = 0;
    for (other = current_pool; other != 0; other = other->previous)
        pool = other;
    if (pool == 0) {
        current_pool->cursor = 0;
        return;
    }
    do {
        if (pool->free_count == list_pool_slots && pool->reclaimable) {
            if (pool->previous != 0)
                pool->previous->next = pool->next;
            if (pool->next != 0)
                pool->next->previous = pool->previous;
            used += list_pool_slots - pool->free_count;
            if (pool->previous != 0)
                other = pool->previous;
            else
                other = pool->next;
            if (current_pool == pool)
                current_pool = other;
            mem_free(pool, (char *)list_file, list_reclaim_line);
            pool = other;
        }
        else {
            if (pool->free_count > current_pool->free_count + 0x40)
                current_pool = pool;
            used += list_pool_slots - pool->free_count;
            pool = pool->next;
        }
    } while (pool != 0);
    if (current_pool == 0 || current_pool->free_count < 0x40)
        lists_add_pool();
    current_pool->cursor = 0;
}

/** @brief Prepends a node and returns the new head.
 *  @note [dec] DOS 0x2b4c5, Mac 0x1897e8. */
ListNode *lists_push_front(void *head, void *data)
{
    ListNode *node = lists_alloc_node();
    node->data = data;
    node->next = (ListNode *)head;
    return node;
}

/** @brief Appends a new node and returns the head.
 *  @note [asm] DOS 0x2b4fa, Mac 0x189830. */
ListNode *lists_append(void *head, void *data)
{
    ListNode *node;
    ListNode *tail;

    node = lists_alloc_node();
    node->data = data;
    node->next = 0;
    if (head == 0) {
        head = node;
    }
    else {
        for (tail = (ListNode *)head; tail->next != 0; tail = tail->next)
            ;
        tail->next = node;
    }
    return (ListNode *)head;
}

/** @brief Allocates a list node, links it immediately after @p after, and returns @p after.
 *  @param after  existing node to insert after.
 *  @param data   payload pointer stored in the new node.
 *  @note [dec] DOS 0x2b561, 65 bytes. */
ListNode *lists_insert_after(ListNode *after, void *data)
{
    ListNode *node = lists_alloc_node();
    node->data = data;
    node->next = after->next;
    after->next = node;
    return after;
}

/** @brief Concatenates two chains and returns the resulting head.
 *  @note [dec] DOS 0x2b5a2, Mac 0x1898b4. */
ListNode *lists_concat(void *first, void *second)
{
    ListNode *tail;
    if (first == 0)
        return (ListNode *)second;
    if (second == 0)
        return (ListNode *)first;
    for (tail = (ListNode *)first; tail->next != 0; tail = tail->next)
        ;
    tail->next = (ListNode *)second;
    return (ListNode *)first;
}

/** @brief Releases every node of a chain, passing each payload to @p release first when it is given.
 *  @note [asm] DOS 0x2b5fd, Mac 0x1898f8. */
void lists_free(void *head, ListRelease release)
{
    ListNode *node;
    ListNode *next;

    if (head != 0) {
        node = (ListNode *)head;
        next = ((ListNode *)head)->next;
        while (next != 0) {
            if (release != 0)
                release(node->data);
            node->next = 0;
            lists_free_node(node);
            node = next;
            next = next->next;
        }
        if (release != 0)
            release(node->data);
        node->next = 0;
        lists_free_node(node);
    }
}

/** @brief Returns the node at the given zero-based index, or 0 when the chain is shorter.
 *  @note [asm] DOS 0x2b68e, Mac 0x1899b0. */
ListNode *lists_nth(void *head, int index)
{
    int step;
    ListNode *node;

    node = (ListNode *)head;
    for (step = 0; step < index && node != 0; step++)
        node = node->next;
    return node;
}

/** @brief Counts the nodes in a chain.
 *  @note [asm] DOS 0x2b6da, Mac 0x1899ec. */
int lists_count(void *head)
{
    ListNode *node;
    int count;

    count = 0;
    for (node = (ListNode *)head; node != 0; count++, node = node->next)
        ;
    return count;
}

/** @brief Returns the index of a payload or -1 if it is absent.
 *  @note [asm] DOS 0x2b71a, Mac 0x189a20. */
int lists_index_of(void *head, void *data)
{
    ListNode *node;
    int index;

    index = 0;
    for (node = (ListNode *)head; node != 0; index++, node = node->next) {
        if (node->data == data)
            return index;
    }
    return -1;
}

/** @brief Removes the first node containing the given payload and returns the head.
 *  @note [dec] DOS 0x2b76f, Mac 0x189a68. The payload remains owned by the caller. */
ListNode *lists_remove(void *head, void *data)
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
        return (ListNode *)head;
    if (prev == 0)
        head = ((ListNode *)head)->next;
    else
        prev->next = node->next;
    node->next = 0;
    lists_free_node(node);
    return (ListNode *)head;
}

/** @brief Returns the first node containing the given payload.
 *  @note [asm] DOS 0x2b80e, Mac 0x189b20. */
ListNode *lists_find_node(void *head, void *data)
{
    ListNode *node;

    for (node = (ListNode *)head; node != 0; node = node->next) {
        if (node->data == data)
            return node;
    }
    return 0;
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
ListNode *lists_copy_node(const ListNode *original)
{
    ListNode *node = lists_alloc_node();
    node->next = 0;
    node->data = original->data;
    node->extra = original->extra;
    return node;
}

/** @brief Orders list nodes in place using the supplied comparison.
 *  @note [dec] DOS 0x2b8eb, Mac 0x189bac. Both exchange links in
 *  the same order, including the special case for adjacent nodes. */
ListNode *lists_sort(ListNode **head, ListCompare compare)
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
