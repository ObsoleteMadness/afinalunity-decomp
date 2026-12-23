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
ListNode *lists_push_front(void *head, void *data);
ListNode *lists_append(void *head, void *data);
ListNode *lists_insert_after(ListNode *after, void *data);
ListNode *lists_concat(void *first, void *second);
void lists_free(void *head, ListRelease release);
ListNode *lists_nth(void *head, int index);
int lists_count(void *head);
int lists_index_of(void *head, void *data);
ListNode *lists_remove(void *head, void *data);
ListNode *lists_find_node(void *head, void *data);
ListNode *lists_find_matching(ListNode *head, void *key, int (*compare)(void *, void *));
ListNode *lists_copy_node(const ListNode *node);
ListNode *lists_sort(ListNode **head, ListCompare compare);

#endif
