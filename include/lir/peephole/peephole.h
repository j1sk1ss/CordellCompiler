/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef PEEPHOLE_H_
#define PEEPHOLE_H_

#include <std/math.h>
#include <hir/cfg.h>
#include <lir/lirgen.h>

/* Peek the previous instruction.
   Params:
       - c - Current LIR block.
       - exit - The exit LIR statement. 
                If this function reaches the exit statement, it will return NULL.
       - skip - The number of blocks that must be skipped by function.
   
   Returns the next LIR block. */
lir_block_t* LIR_get_back_instruction(lir_block_t* c, lir_block_t* exit, int skip);

/* Peek the next instruction.
   Note: Not the same logic with the 'LIR_get_next'.
   Params:
       - c - Current LIR block.
       - exit - The exit LIR statement. 
                If this function reaches the exit statement, it will return NULL.
       - skip - The number of blocks that must be skipped by function.
   
   Returns the next LIR block. */
lir_block_t* LIR_get_near_instruction(lir_block_t* c, lir_block_t* exit, int skip);

/* Convert the LIR subject to long number.
   Note: This function works only with a const/number subject.
   Params:
       - `s` - The LIR subject.
   
   Returns the long number represented by this subject. */
long LIR_peephole_get_long_number(lir_subject_t* s);

/* Get the sqrt from the LIR subject.
   Note: This function works only with a const/number subject.
   Params:
       - `s` - The LIR subject.
   
   Returns the integer square root of this subject. */
long LIR_peephole_get_sqrt_number(lir_subject_t* s);

/* Get the log2 from the LIR subject.
   Note: This function works only with a const/number subject.
   Params:
       - `s` - The LIR subject.
   
   Returns the integer log2 of this subject. */
long LIR_peephole_get_log2_number(lir_subject_t* s);

typedef struct {
    int (*perform_peephole)(cfg_ctx_t*);
} peephole_t;

/* The first peephole optimization pass. This pass mainly focuses on pattern matching and basic cleanup.
   Note: This phase must be generated with PTRN DSL application.
   Params:
       - `bb` - Basic block.
   
   Returns 1 if the phase optimizes something. */
int peephole_first_pass(cfg_block_t* bb);

/* Proceed the LIR peephole optimization.
   This optimization devided into a three steps:
   - first pass (see peephole_first_pass)
   - second pass - Cleaning phase.
                   This phase will remove all redundant movs,
                   that are rewritten with further movs.
                   Example:
                       mov rax, 10
                       ... ; <- No RAX usage
                       mov rax, rcx
   
   Params:
       - `cctx` - CFG with the HIR and the LIR.
       - `peephole` - Architecture dependent peephole second phase implementation.
   
   Returns 1 if optimization succeeds, otherwise 0. */
int LIR_peephole_optimization(cfg_ctx_t* cctx, peephole_t* peephole);

#endif
