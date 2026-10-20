#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "queue.h"

/* Create an empty queue */
struct list_head *q_new()
{
    struct list_head
        *ptr;  // This is a dummy head! (Similar to kobject in Linux Kernel)

    ptr = (struct list_head *) malloc(sizeof(struct list_head));
    if (ptr)
        INIT_LIST_HEAD(ptr);

    return ptr;
}

/* Free all storage used by queue */
void q_free(struct list_head *head)
{
    struct list_head *node, *ptr_safe;

    if (!head)
        return;

    list_for_each_safe(node, ptr_safe, head) {
        list_del(node);
        free(list_entry(node, element_t, list)->value);
        free(list_entry(node, element_t, list));
    }
    free(head);
}

bool q_copy_string_to_element(element_t *new_element, char *s)
{
    size_t s_len;

    // Forbid NULL pointer sent into strlen()
    if (!s) {
        printf("queue.c ERROR: input string cannot be NULL!");
        return false;
    }

    // Do not forget '\0'
    s_len = strlen(s) + 1;
    new_element->value = (char *) malloc(s_len * sizeof(char));
    if (!new_element->value)
        return false;

    // Length set ref: https://hackmd.io/@unknowntpo/strncpy
    // Will auto pacth '\0'
    const char *ret = strncpy(new_element->value, s, s_len);
    if (!ret) {
        printf("queue.c ERROR: strncpy() returns NULL pointer!");
        return false;
    }

    return true;
}

/* Insert an element at head of queue */
bool q_insert_head(struct list_head *head, char *s)
{
    element_t *new_element = (element_t *) malloc(sizeof(element_t));
    if (!new_element)
        return false;

    if (!q_copy_string_to_element(new_element, s)) {
        free(new_element);
        return false;
    }

    list_add(&new_element->list, head);

    return true;
}

/* Insert an element at tail of queue */
bool q_insert_tail(struct list_head *head, char *s)
{
    element_t *new_element = (element_t *) malloc(sizeof(element_t));
    if (!new_element)
        return false;

    if (!q_copy_string_to_element(new_element, s)) {
        free(new_element);
        return false;
    }

    list_add_tail(&new_element->list, head);

    return true;
}

/* Remove an element from head of queue */
element_t *q_remove_head(struct list_head *head, char *sp, size_t bufsize)
{
    element_t *element;

    if (!head || list_empty(head))
        return NULL;

    element = list_first_entry(head, element_t, list);

    // Copy content
    if (sp) {
        strncpy(sp, element->value, bufsize - 1);
        *(sp + bufsize - 1) = '\0';  // Edit end-of-string
    }

    // Unlink Node
    list_del_init(&element->list);

    return element;
}

/* Remove an element from tail of queue */
element_t *q_remove_tail(struct list_head *head, char *sp, size_t bufsize)
{
    element_t *element;

    if (!head || list_empty(head))
        return NULL;

    element = list_last_entry(head, element_t, list);

    // Copy content
    if (sp) {
        strncpy(sp, element->value, bufsize - 1);
        *(sp + bufsize - 1) = '\0';  // Edit end-of-string
    }

    // Unlink Node
    list_del_init(&element->list);

    return element;
}

/* Return number of elements in queue */
int q_size(struct list_head *head)
{
    // TODO: Use atomic_int to implemnet O(1) q_size get?
    struct list_head *node;
    int queue_size = 0;

    if (!head)
        goto ret;

    list_for_each(node, head)
        queue_size++;

ret:
    return queue_size;
}

/* Delete the middle node in queue */
bool q_delete_mid(struct list_head *head)
{
    // https://leetcode.com/problems/delete-the-middle-node-of-a-linked-list/
    struct list_head *left, *right;
    element_t *entry_to_del;

    if (!head || list_empty(head))
        return false;

    left = head->next;
    right = head->prev;

    // Looking for middle node by sandwich method
    while (left != right) {
        if (left->next == right)
            break;

        left = left->next;
        right = right->prev;
    }

    entry_to_del = list_entry(right, element_t, list);
    list_del(&entry_to_del->list);
    free(entry_to_del->value);
    free(entry_to_del);

    return true;
}


/*  Helper of comparing two strings
    Return 1: s1 > s2, Return 0: s1 = s2, Return -1: s1 < s2, Return -2: input
   null pointer*/
int q_util_string_compare(char *s1, char *s2)
{
    size_t s1_len, s2_len;
    int ret;

    if (!s1 || !s2)
        return -2;

    s1_len = strlen(s1);
    s2_len = strlen(s2);

    // if (s1_len > s2_len)
    //     return 1;
    if (s1_len < s2_len)
        s1_len = s2_len;
    // return -1;

    ret = strncmp(s1, s2, s1_len);

    if (ret > 0)
        return 1;
    else if (ret < 0)
        return -1;
    else
        return 0;
}

/* Delete all nodes that have duplicate string */
bool q_delete_dup(struct list_head *head)
{
    // https://leetcode.com/problems/remove-duplicates-from-sorted-list-ii/
    struct list_head *node_curr, *node_next, *node_new_next;
    element_t *e_curr, *e_next;

    if (!head || list_empty(head))
        return false;

    node_curr = head->next;
    node_next = head->next->next;

    while (node_curr != head && node_next != head) {
        e_curr = list_entry(node_curr, element_t, list);
        char *str_chk = e_curr->value;
        bool need_rm = false;

        node_new_next = node_next;
        while (node_new_next != head) {
            e_next = list_entry(node_new_next, element_t, list);
            if (q_util_string_compare(str_chk, e_next->value) != 0)
                break;

            need_rm = true;

            // Move to next new node
            node_new_next = node_new_next->next;

            // Delete e_next
            list_del(&e_next->list);
            free(e_next->value);
            free(e_next);
        }

        if (need_rm) {
            // Delete e_curr
            list_del(&e_curr->list);
            free(e_curr->value);
            free(e_curr);
            node_next = node_new_next;
        }

        node_curr = node_next;
        node_next = node_next->next;
    }

    return true;
}

/* Swap every two adjacent nodes */
void q_swap(struct list_head *head)
{
    // https://leetcode.com/problems/swap-nodes-in-pairs/
    struct list_head *node_a, *node_b;

    for (node_a = head->next; node_a != head; node_a = node_a->next) {
        node_b = node_a->next;

        if (node_b == head)
            break;

        // Outer link modify
        node_a->prev->next = node_b;
        node_b->next->prev = node_a;

        node_a->next = node_b->next;
        node_b->next = node_a;

        node_b->prev = node_a->prev;
        node_a->prev = node_b;
    }
}

/* Reverse elements in queue */
void q_reverse(struct list_head *head)
{
    struct list_head *ptr_curr, *ptr_next;
    struct list_head *ptr_temp;

    ptr_curr = head;
    do {
        ptr_next = ptr_curr->next;

        // Curr node 'prev' & 'next' swap
        ptr_temp = ptr_curr->prev;
        ptr_curr->prev = ptr_curr->next;
        ptr_curr->next = ptr_temp;

        ptr_curr = ptr_next;
    } while (ptr_curr != head);
}

/* Reverse the nodes of the list k at a time */
void q_reverseK(struct list_head *head, int k)
{
    // https://leetcode.com/problems/reverse-nodes-in-k-group/
    struct list_head *sublist_head, *sublist_tail;
    LIST_HEAD(dummy_head);

    struct list_head *ptr_lprev, *ptr_lnext;
    int i;

    if (!head || list_empty(head))
        return;

    sublist_head = head->next;
    while (sublist_head != head) {
        // Determine sublist head node and tail node
        sublist_tail = sublist_head;
        for (i = 1; i < k; i++) {
            printf("%s ", list_entry(sublist_tail, element_t, list)->value);
            sublist_tail = sublist_tail->next;
            if (sublist_tail == head)
                return;
        }

        // Determine outer node which needs to be concatenated after reversed
        ptr_lprev = sublist_head->prev;
        ptr_lnext = sublist_tail->next;

        // Break link and make sublist
        sublist_head->prev = &dummy_head;
        dummy_head.next = sublist_head;

        sublist_tail->next = &dummy_head;
        dummy_head.prev = sublist_tail;

        // Reverse sublist
        q_reverse(&dummy_head);

        // Concatenate back to original list
        // Should complete all ops by dummy_head!
        ptr_lprev->next = dummy_head.next;
        ptr_lnext->prev = dummy_head.prev;
        dummy_head.next->prev = ptr_lprev;
        dummy_head.prev->next = ptr_lnext;

        // Move to next possible sublist
        sublist_head = ptr_lnext;
    }
}

void q_util_merge_list(struct list_head *head,
                       struct list_head *list_a,
                       struct list_head *list_b,
                       const bool descend)
{
    bool append_left = true;

    LIST_HEAD(head_merged);

    while (!list_empty(list_a) && !list_empty(list_b)) {
        // Determine source list of merging
        int ret = q_util_string_compare(
            list_entry(list_a->next, element_t, list)->value,
            list_entry(list_b->next, element_t, list)->value);
        switch (ret) {
        case 1:  // left > right
            if (descend)
                append_left = true;
            else
                append_left = false;
            break;
        case 0:  // left = right
            append_left = true;
            break;
        case -1:  // left < right
            if (descend)
                append_left = false;
            else
                append_left = true;
            break;
        default:
            break;
        };

        struct list_head *temp = append_left ? list_a->next : list_b->next;
        list_del(temp);
        list_add_tail(temp, &head_merged);
    }

    // Add remaining elements
    if (!list_empty(list_a)) {
        list_splice_tail_init(list_a, &head_merged);  // Front to rear
    } else if (!list_empty(list_b)) {
        list_splice_tail_init(list_b, &head_merged);  // Front to rear
    }

    list_splice_tail_init(&head_merged, head);  // Front to rear
}

void q_util_merge_sort(struct list_head *head, const bool descend)
{
    struct list_head *left, *right;

    if (!head || list_empty(head) || (head->prev == head->next))
        return;

    // Define and init list head for split lists
    LIST_HEAD(list_a);
    LIST_HEAD(list_b);
    LIST_HEAD(list_merged);

    // Seperation point lookup
    left = head->next;
    right = head->prev;
    while (left->next != right) {
        left = left->next;

        if (right->prev != left)
            right = right->prev;
    }

    // Divide the list
    list_cut_position(&list_a, head, left);
    list_splice_init(head, &list_b);  // Front to rear

    // List Conquer
    q_util_merge_sort(&list_a, descend);
    q_util_merge_sort(&list_b, descend);

    // List Combine: merge list a and b
    q_util_merge_list(&list_merged, &list_a, &list_b, descend);
    list_splice_tail_init(&list_merged, head);  // Front to rear
}

/* Sort elements of queue in ascending/descending order */
void q_sort(struct list_head *head, bool descend)
{
    if (!head || list_empty(head) || (head->prev == head->next))
        return;

    LIST_HEAD(sorted_head);
    list_splice_init(head, &sorted_head);
    // printf("%d | %d\n", q_size(head), q_size(&sorted_head));

    q_util_merge_sort(&sorted_head, descend);

    list_splice_init(&sorted_head, head);
    // printf("%d | %d\n", q_size(head), q_size(&sorted_head));
}

/* Remove every node which has a node with a strictly less value anywhere to
 * the right side of it */
int q_ascend(struct list_head *head)
{
    // https://leetcode.com/problems/remove-nodes-from-linked-list/
    element_t *curr, *safe, *prev;

    list_for_each_entry_safe(curr, safe, head, list) {
        if (curr->list.prev == head)
            continue;

        prev = list_entry(curr->list.prev, element_t, list);

        if (q_util_string_compare(prev->value, curr->value) == 1) {
            // Delete curr
            list_del(&curr->list);
            free(curr->value);
            free(curr);
        }
    }

    return q_size(head);
}

/* Remove every node which has a node with a strictly greater value anywhere to
 * the right side of it */
int q_descend(struct list_head *head)
{
    // https://leetcode.com/problems/remove-nodes-from-linked-list/
    struct list_head *curr, *prev;
    element_t *e_curr, *e_prev;

    for (curr = head->prev; curr != head; curr = prev) {
        prev = curr->prev;
        if (curr->next == head)
            continue;

        e_curr = list_entry(curr, element_t, list);
        e_prev = list_entry(curr->next, element_t, list);

        if (q_util_string_compare(e_prev->value, e_curr->value) == 1) {
            // Delete curr
            list_del(&e_curr->list);
            free(e_curr->value);
            free(e_curr);
        }
    }

    return q_size(head);
}

/* Merge all the queues into one sorted queue, which is in ascending/descending
 * order */
int q_merge(struct list_head *head, bool descend)
{
    // https://leetcode.com/problems/merge-k-sorted-lists/
    struct list_head *ptr_curr;
    queue_contex_t *qa;
    int total_sz = 0;

    LIST_HEAD(merged_list);
    LIST_HEAD(merged_temp);

    list_for_each(ptr_curr, head) {
        qa = list_entry(ptr_curr, queue_contex_t, chain);
        total_sz += qa->size;

        if (ptr_curr->prev == head) {
            list_splice_tail_init(qa->q, &merged_list);  // Front to rear
            continue;
        }

        list_splice_tail_init(&merged_list, &merged_temp);  // Front to rear
        q_util_merge_list(&merged_list, &merged_temp, qa->q, descend);
    }

    qa = list_entry(head->next, queue_contex_t, chain);
    list_splice_tail_init(&merged_list, qa->q);  // Front to rear

    return total_sz;
}
