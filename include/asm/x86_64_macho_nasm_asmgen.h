/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef X86_64_MACHO_NASM_ASM_GENERATOR_H_
#define X86_64_MACHO_NASM_ASM_GENERATOR_H_

#include <std/str.h>
#include <asm/formatters/nasm_formatter.h>
#include <hir/hir.h>
#include <hir/cfg.h>
#include <lir/lirgen.h>

/* Main generator script. Generation based on linear LIR instead of LIR CFG.
   Params:
   - `cctx` - CFG context.
   - `smt` - Symtable.
   - `output` - Output location for generated ASM.
   
   Returns 1 on success, otherwise 0. */
int x86_64_macho_nasm_generate_asm(cfg_ctx_t* cctx, sym_table_t* smt, FILE* output);

#define NO_FLAG    0
#define LEA_FLAG   1
#define LDREF_FLAG 2

/* Format input subject and return char*.
   Params:
   - `v` - LIR subject for formatting.
   - `smt` - Symtable.
   - `flag` - Special flag for instruction emit.
   
   Returns 1 on success, otherwise 0. */
const char* x86_64_macho_nasm_format_lir_subject(lir_subject_t* v, sym_table_t* smt, int flag);

#endif
