#ifndef TREK_LISTS_H
#define TREK_LISTS_H

/** @brief Links one payload into a singly linked list. */
struct ListNode {
    void *data;
    void *reserved_04;
    ListNode *next;
};

typedef int (*ListCompare)(const ListNode *, const ListNode *);
typedef void (*ListRelease)(void *);

void lists_2adfc();
void lists_2ae75();
ListNode *lists_2b000();
void lists_validate_pools();
void lists_2b1e3(ListNode *node);
void lists_2b318();
void *lists_push_front(void *head, void *data);
void *lists_append(void *head, void *data);
ListNode *lists_insert_after(ListNode *after, void *data);
void *lists_2b5a2(void *first, void *second);
void lists_for_each(void *head, ListRelease release);
ListNode *lists_nth(void *head, int index);
int lists_2b6da(void *head);
int lists_2b71a(void *head, void *data);
void *lists_find_prev(void *head, void *data);
void *lists_find_node(void *head, void *data);
ListNode *lists_find_matching(ListNode *head, void *key, int (*compare)(void *, void *));
ListNode *lists_2b8a7(const ListNode *node);
ListNode *lists_2b8eb(ListNode **head, ListCompare compare);

#endif
