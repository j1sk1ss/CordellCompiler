/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef STACKMAP_H_
#define STACKMAP_H_

#include <std/str.h>

#define STACK_CELL_SIZE 8
#define STACK_MAP_DEFAULT   8196
#define CELLS_PER_BLOCK (sizeof(unsigned long) * 8)

typedef struct {
    unsigned long* bitmap;
    int            bsize;
    long           offset;
    long           last_offset;
    long           base_offset;
} stack_map_t;

int stack_map_init(int offset, stack_map_t* smap);
int stack_map_destroy(stack_map_t* smap);
int stack_map_set_base(int offset, stack_map_t* smap);
int stack_map_alloc(int n, stack_map_t* smap);
int stack_map_free(int offset, int n, stack_map_t* smap);

#endif