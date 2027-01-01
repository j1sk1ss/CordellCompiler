/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef LIST_H_
#define LIST_H_

#include <std/mm.h>

typedef struct list_node {
    void*             data;
    struct list_node* n;
    struct list_node* p;
} list_node_t;

typedef struct {
    int               s;
    list_node_t*      h;
    list_node_t*      t;
} list_t;

typedef struct {
    list_node_t*      curr;
} list_iter_t;

int    list_init(list_t* l);
int    list_iter_hinit(list_t* l, list_iter_t* it);
int    list_iter_tinit(list_t* l, list_iter_t* it);

int    list_size(list_t* l);

int    list_add(list_t* l, void* data);
int    list_replace(list_t* l, void* prev, void* curr);
int    list_insert(list_t* l, void* data, void* before);
int    list_iter_set(list_iter_t* it, void* data);
int    list_push_back(list_t* l, void* data);
int    list_push_front(list_t* l, void* data);
void*  list_pop_front(list_t* l);
int    list_remove(list_t* l, void* data);
int    list_copy(list_t* src, list_t* dst);

void*  list_iter_current(list_iter_t* it);
int    list_iter_next(list_iter_t* it, void** d);
void*  list_iter_next_top(list_iter_t* it);
void*  list_iter_prev(list_iter_t* it);
void*  list_iter_prev_top(list_iter_t* it);

void*  list_get_head(list_t* l);
void*  list_get_tail(list_t* l);

int    list_free(list_t* l);
int    list_free_force(list_t* l);
int    list_free_force_op(list_t* l, int (*op)(void*));

void** list_flatten(list_t* l);

#define CONCAT2(a,b) a##b
#define CONCAT(a,b)  CONCAT2(a,b)

#define foreach(v, lst)                                                                  \
    list_iter_t CONCAT(__it_, __LINE__);                                                 \
    list_iter_hinit((lst), &CONCAT(__it_, __LINE__));                                    \
    void* CONCAT(__val_, __LINE__);                                                      \
    int CONCAT(__ok_, __LINE__);                                                         \
    while ((CONCAT(__ok_, __LINE__) = list_iter_next(&CONCAT(__it_, __LINE__),           \
                                                    (void**)&CONCAT(__val_, __LINE__)))) \
        for (v = CONCAT(__val_, __LINE__); CONCAT(__ok_, __LINE__);                      \
             CONCAT(__ok_, __LINE__) = 0)

#endif