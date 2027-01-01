/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef REGALLOC_H_
#define REGALLOC_H_

#include <utils.h>
#include <std/map.h>
#include <symtab/symtab.h>
#include <hir/cfg.h>
#include <lir/regalloc/ra.h>

/* Allocate registers for variables with the provided strategy.
   Params:
       - `cctx` - CFG context.
       - `smt` - Symtable.
       - `colors` - Colors map.
       - `allocator` - Allocator strategy.
   
   Returns 1 if succeeds. */
status_code_t LIR_regalloc(cfg_ctx_t* cctx, sym_table_t* smt, map_t* colors);

#endif