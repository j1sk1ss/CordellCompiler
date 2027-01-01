/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef QUEUE_H_
#define QUEUE_H_

#include <std/mm.h>

#define QUEUE_INITIAL_CAPACITY 16

typedef struct {
    void* data;
} queue_entry_t;

typedef struct {
    int            size;
    struct {
        int        head;
        int        tail;
        int        count;
    } meta;
    queue_entry_t* body;
} queue_t;

int queue_init(queue_t* q);
int queue_size(queue_t* q);
int queue_push(queue_t* q, void* d);
int queue_isempty(queue_t* q);
int queue_pop(queue_t* q, void** d);
int queue_free(queue_t* q);
int queue_free_force(queue_t* q);
int queue_free_force_op(queue_t* q, int (*fop)(void*));

#endif
