/*
 * linked_list.c
 *
 * Authors: Mackenzie Nelson, Neha Valamkonda
 *
 * Generic doubly-linked list used as the job queue by every scheduler.
 *
 * A list can be unsorted or sorted:
 *   - Unsorted (compare == NULL): list_insert pushes at the head in O(1).
 *     Taking from the head gives LIFO order; taking from the tail gives FIFO.
 *   - Sorted (compare != NULL): list_insert walks the list and places the new
 *     node before the first element it compares less than. Equal elements keep
 *     their insertion order, so ties are broken by arrival (a stable insert).
 */

#include <stdlib.h>
#include "linked_list.h"

list_t* list_create(compare_fn compare)
{
    list_t* list = malloc(sizeof(list_t));
    if (list == NULL) {
        return NULL;
    }

    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    list->compare = compare;
    return list;
}

/* Frees every node and the list itself. The data pointers are not freed;
 * the caller owns whatever the nodes point to. */
void list_destroy(list_t* list)
{
    if (list == NULL) {
        return;
    }

    list_node_t* current = list->head;
    while (current != NULL) {
        list_node_t* next = current->next;
        free(current);
        current = next;
    }
    free(list);
}

list_node_t* list_head(list_t* list)    { return list->head; }
list_node_t* list_tail(list_t* list)    { return list->tail; }
list_node_t* list_next(list_node_t* node) { return node->next; }
list_node_t* list_prev(list_node_t* node) { return node->prev; }
void*        list_data(list_node_t* node) { return node->data; }
size_t       list_count(list_t* list)   { return list->count; }

/* The end-of-list marker is NULL, so iteration stops when next is NULL. */
list_node_t* list_end(list_t* list)
{
    (void)list;
    return NULL;
}

/* Returns the first node whose data pointer equals data, or NULL. */
list_node_t* list_find(list_t* list, void* data)
{
    for (list_node_t* current = list->head; current != NULL; current = current->next) {
        if (current->data == data) {
            return current;
        }
    }
    return NULL;
}

list_node_t* list_insert(list_t* list, void* data)
{
    list_node_t* new_node = malloc(sizeof(list_node_t));
    if (new_node == NULL) {
        return NULL;
    }

    new_node->data = data;
    new_node->next = NULL;
    new_node->prev = NULL;

    /* Unsorted list: push at the head. */
    if (list->compare == NULL) {
        new_node->next = list->head;
        if (list->head != NULL) {
            list->head->prev = new_node;
        } else {
            list->tail = new_node;
        }
        list->head = new_node;
        list->count++;
        return new_node;
    }

    /* Sorted list: insert before the first node that should come after us.
     * Using a strict < means equal elements stay in insertion order. */
    for (list_node_t* current = list->head; current != NULL; current = current->next) {
        if (list->compare(data, current->data) < 0) {
            new_node->next = current;
            new_node->prev = current->prev;

            if (current->prev != NULL) {
                current->prev->next = new_node;
            } else {
                list->head = new_node;
            }
            current->prev = new_node;
            list->count++;
            return new_node;
        }
    }

    /* Nothing compared greater, so this node goes at the tail. */
    new_node->prev = list->tail;
    if (list->tail != NULL) {
        list->tail->next = new_node;
    } else {
        list->head = new_node;
    }
    list->tail = new_node;
    list->count++;
    return new_node;
}

/* Unlinks node and frees it. The node's data is not freed. */
void list_remove(list_t* list, list_node_t* node)
{
    if (node == NULL || list == NULL) {
        return;
    }

    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        list->head = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    } else {
        list->tail = node->prev;
    }

    free(node);
    list->count--;
}
