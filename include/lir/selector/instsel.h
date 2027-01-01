/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef INSTSEL_H_
#define INSTSEL_H_

#include <hir/cfg.h>

typedef struct {
    int (*select_instructions)(cfg_ctx_t*, sym_table_t*);
} inst_selector_t;

int LIR_select_instructions(cfg_ctx_t* cctx, sym_table_t* smt, inst_selector_t* selector);

#endif