/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef LIR_CONSTFOLD_H_
#define LIR_CONSTFOLD_H_

#include <hir/cfg.h>
#include <lir/lirgen.h>

int LIR_apply_sparse_const_propagation(cfg_ctx_t* cctx, sym_table_t* smt);

#endif