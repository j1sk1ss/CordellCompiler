/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef PEEPHOLE_X86_64_GNU_NASM_
#define PEEPHOLE_X86_64_GNU_NASM_

#include <hir/cfg.h>
#include <lir/lirgen.h>
#include <lir/peephole/peephole.h>

int x86_64_gnu_nasm_peephole_optimization(cfg_ctx_t* cctx);

#endif