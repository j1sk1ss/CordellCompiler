#ifndef AST_WALKER_H_
#define AST_WALKER_H_

#include <symtab/symtab.h>
#include <std/math.h>
#include <std/mem.h>
#include <std/list.h>

#include <ast/ast.h>
#include <ast/astgen.h>

#include <csa/misc/warns.h>
#include <csa/misc/config.h>
#include <csa/ast/ast_data.h>
#include <csa/ast/ast_visitor.h>

/* Common AST analyzer context. Every checker receives it as `this`. */
struct ast_walker {
    ast_ctx_t*     actx;            /* AST context                       */
    sym_table_t*   smt;             /* Symbol table                      */
    walker_flags_t flags;           /* Traversal state                   */
    csa_conf_t     config;          /* Output configuration              */
    int            attention;       /* Cached CONF_get_attention_level() */
    list_t         visitors;        /* ast_visitor_t*                    */
    ast_visitor_t* current_visitor; /* Checker being dispatched          */
};

/* Init the walker context.
   Params:
       - `ctx` - Walker context.
       - `actx` - AST context.
       - `smt` - Symtable.
       - `conf` - Analyzer output configuration.

   Returns 1 if succeeds. */
int ASTWLK_init_ctx(ast_walker_t* ctx, ast_ctx_t* actx, sym_table_t* smt, csa_conf_t conf);

/* Attach a checker to the walker.
   Params:
       - `ctx` - Walker context.
       - `visitor` - Checker descriptor.

   Returns 1 if succeeds. */
int ASTWLK_attach_visitor(ast_walker_t* ctx, ast_visitor_t* visitor);

/* Perform the main walker routine.
   Params:
       - `ctx` - Walker context.

   Returns 1 on success, -1 if a blocking checker fails, otherwise 0. */
int ASTWLK_walk(ast_walker_t* ctx);

/* Release the walker resources. The context itself is not freed.
   Params:
       - `ctx` - Walker context.

   Returns 1 if succeeds. */
int ASTWLK_unload_ctx(ast_walker_t* ctx);

/* Get the checker which is being dispatched.
   Params:
       - `ctx` - Walker context.

   Returns the current checker. */
ast_visitor_t* ASTWLK_visitor(ast_walker_t* ctx);

#endif
