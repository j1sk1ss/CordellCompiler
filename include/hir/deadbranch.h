/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef DEAD_BRANCH_H_
#define DEAD_BRANCH_H_

#include <symtab/symtab.h>
#include <hir/hir.h>
#include <hir/hirutils.h>
#include <hir/z3_wrapper.h>

int FUNC_HIR_deadbranch(cfg_ctx_t* cctx, sym_table_t* smt);
int FUNC_HIR_Z3OP_deadbranch(cfg_ctx_t* cctx, sym_table_t* smt);

#endif