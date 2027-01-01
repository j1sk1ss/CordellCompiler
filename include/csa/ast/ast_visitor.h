/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef AST_VISITOR_H_
#define AST_VISITOR_H_

#include <ast/ast.h>
#include <csa/misc/warns.h>

typedef struct ast_walker ast_walker_t;

/* A single AST checker. Instances live in static module tables. */
typedef struct {
    char*             name;                                          /* Stable identifier, e.g. "ast.self_init" */
    unsigned int      trg;                                           /* Bitmask of ast_node_type_t values       */
    attention_level_t level;                                         /* Checker attention level                 */
    int               (*perform)(ast_node_t* nd, ast_walker_t* ctx); /* Checker implementation                  */
    void*             data;                                          /* Optional checker parameters             */
} ast_visitor_t;

#define AST_VISITOR_ARGS     ast_node_t* nd, ast_walker_t* ctx
#define AST_VISITOR_ARGS_USE (void)nd; (void)ctx;

#endif