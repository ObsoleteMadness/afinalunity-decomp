#ifndef TREK_LISTS_H
#define TREK_LISTS_H

/** @brief Links one payload into a singly linked list. */
struct ListNode {
    void *data;
    void *extra;            /**< +0x04 a second value of the entry: the transporter keeps a sprite or a slot here */
    ListNode *next;
};

typedef int (*ListCompare)(const ListNode *, const ListNode *);
typedef void (*ListRelease)(void *);

void lists_free_pools();
void lists_add_pool();
ListNode *lists_alloc_node();
void lists_validate_pools();
void lists_free_node(ListNode *node);
void lists_compact_pools();
ListNode *lists_push_front(ListNode *head, void *data);
ListNode *lists_append(ListNode *head, void *data);
ListNode *lists_insert_after(ListNode *after, void *data);
ListNode *lists_concat(ListNode *first, ListNode *second);
void lists_free(ListNode *head, ListRelease release);
ListNode *lists_nth(ListNode *head, int index);
int lists_count(ListNode *head);
int lists_index_of(ListNode *head, void *data);
ListNode *lists_remove(ListNode *head, void *data);
ListNode *lists_find_node(ListNode *head, void *data);
ListNode *lists_find_matching(ListNode *head, void *key, int (*compare)(void *, void *));
ListNode *lists_copy_node(const ListNode *node);
ListNode *lists_sort(ListNode **head, ListCompare compare);

#endif
