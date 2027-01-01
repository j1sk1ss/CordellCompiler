/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef IRGEN_H_
#define IRGEN_H_

#include <symtab/symtab.h>
#include <hir/cfg.h>
#include <lir/lirgens/lirgens.h>

/*
Generate the LIR.
Params:
    - cctx - Input CFG with the HIR.
    - ctx - LIR context.
    - smt - Symtable.

Returns 1 on success, otherwise 0.
*/
int LIR_generate(cfg_ctx_t* cctx, lir_ctx_t* ctx, sym_table_t* smt);

/*
Grab the next lir block from the LIR. 
Params:
    - c - Current LIR block.
    - exit - The exit LIR statement. 
             If this function reaches the exit statement, it will return NULL.
    - skip - The number of blocks that must be skipped by function.

Returns the next LIR block.
*/
lir_block_t* LIR_get_next(lir_block_t* c, lir_block_t* exit, int skip);

#endif
