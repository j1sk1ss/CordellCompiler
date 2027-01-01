/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef SAVEREG_H_
#define SAVEREG_H_

#include <hir/cfg.h>

typedef struct {
    int (*save_registers)(cfg_ctx_t*, sym_table_t*);
} register_saver_t;

int LIR_save_registers(cfg_ctx_t* cctx, sym_table_t* smt, register_saver_t* selector);

#endif