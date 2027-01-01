/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef MEMSEL_H_
#define MEMSEL_H_

#include <std/map.h>
#include <hir/cfg.h>

typedef struct {
    int (*select_memory)(cfg_ctx_t*, map_t*, sym_table_t*);
    int (*validate_memory)(cfg_ctx_t*, sym_table_t*);
} mem_selector_t;

int LIR_select_memory(cfg_ctx_t* cctx, map_t* colors, sym_table_t* smt, mem_selector_t* selector);
int LIR_validate_memory(cfg_ctx_t* cctx, sym_table_t* smt, mem_selector_t* selector);

#endif