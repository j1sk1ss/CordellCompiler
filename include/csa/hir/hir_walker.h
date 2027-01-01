/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_WALKER_H_
#define HIR_WALKER_H_

#include <std/list.h>
#include <std/map.h>
#include <std/set.h>
#include <symtab/symtab.h>

#include <hir/hir.h>
#include <hir/cfg.h>
#include <hir/dag.h>
#include <hir/z3_wrapper.h>

#include <csa/misc/config.h>
#include <csa/misc/warns.h>
#include <csa/hir/hir_data.h>
#include <csa/hir/hir_visitor.h>

/* Common HIR analyzer context. Every checker receives it as `this`. */
struct hir_walker {
    cfg_ctx_t*      cctx;             /* CFG context                                        */
    sym_table_t*    smt;              /* Symbol table                                       */
    dag_ctx_t*      dctx;             /* DAG context                                        */
    z3_analyzer_t*  z3;               /* Z3 analyzer                                        */
    map_t           definitions;      /* map of id:list, possible definitions of a variable */
    file_position_t curr_location;    /* Current source position                            */
    csa_conf_t      config;           /* Output configuration                               */
    int             attention;        /* Cached CONF_get_attention_level()                  */
    int             acceptable_level; /* Cached CONF_get_acceptance_level()                 */
    list_t          visitors;         /* hir_visitor_t*                                     */
    hir_visitor_t*  current_visitor;  /* Checker being dispatched                           */
};

/* Init the walker context.
   Params:
       - `ctx` - Walker context.
       - `dctx` - DAG context.
       - `smt` - Symtable.
       - `conf` - Analyzer output configuration.

   Returns 1 if succeeds. */
int HIRWLK_init_ctx(hir_walker_t* ctx, dag_ctx_t* dctx, sym_table_t* smt, csa_conf_t conf);

/* Attach a checker to the walker.
   Params:
       - `ctx` - Walker context.
       - `visitor` - Checker descriptor.

   Returns 1 if succeeds. */
int HIRWLK_attach_visitor(hir_walker_t* ctx, hir_visitor_t* visitor);

/* Perform the main walker routine.
   Params:
       - `cctx` - CFG context.
       - `ctx` - Walker context.

   Returns 1 on success, -1 if a blocking checker fails, otherwise 0. */
int HIRWLK_walk(cfg_ctx_t* cctx, hir_walker_t* ctx);

/* Release the walker resources. The context itself is not freed.
   Params:
       - `ctx` - Walker context.

   Returns 1 if succeeds. */
int HIRWLK_unload_ctx(hir_walker_t* ctx);

/* Get the checker which is being dispatched.
   Params:
       - `ctx` - Walker context.

   Returns the current checker. */
hir_visitor_t* HIRWLK_visitor(hir_walker_t* ctx);

#endif
