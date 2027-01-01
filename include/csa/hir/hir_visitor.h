/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_VISITOR_H_
#define HIR_VISITOR_H_

#include <hir/hir.h>
#include <hir/cfg.h>
#include <csa/misc/warns.h>

typedef struct hir_walker hir_walker_t;

/* A single HIR checker. Instances live in static module tables. */
typedef struct {
    char*             name;                                                           /* Stable identifier, e.g. "hir.null_deref" */
    unsigned long     trg;                                                            /* Bitmask of hir_instruction_type_t values */
    attention_level_t level;                                                          /* Checker attention level                  */
    int               (*perform)(hir_block_t* b, cfg_block_t* bb, hir_walker_t* ctx); /* Checker implementation                   */
    void*             data;                                                           /* Optional checker parameters              */
} hir_visitor_t;

#define HIR_VISITOR_ARGS     hir_block_t* b, cfg_block_t* bb, hir_walker_t* ctx
#define HIR_VISITOR_ARGS_USE (void)b; (void)bb; (void)ctx;

#endif
