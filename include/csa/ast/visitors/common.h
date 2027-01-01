/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef AST_VISITORS_COMMON_H_
#define AST_VISITORS_COMMON_H_

#include <limits.h>
#include <stdio.h>

#include <std/set.h>
#include <prep/token_types.h>

#include <csa/ast/ast_walker.h>
#include <csa/misc/restore.h>
#include <csa/misc/trace.h>

#define ASTVIS_WARNING(ctx, loc, fmt, ...) do {                                                                            \
        ast_visitor_t* __visitor = ASTWLK_visitor((ctx));                                                                  \
        trace_t __trace;                                                                                                   \
        TRACE_init_trace(&__trace, TO_TRACE_CONF((ctx)->config));                                                          \
        TRACE_create_root(&__trace, TRACE_SEVERITY_WARNING, (loc), "%s: " fmt, __visitor ? __visitor->name : "", ##__VA_ARGS__); \
        TRACE_print_and_free_trace(&__trace);                                                                              \
} while (0)

#define ASTVIS_ERROR(ctx, loc, fmt, ...) do {                                                                              \
        ast_visitor_t* __visitor = ASTWLK_visitor((ctx));                                                                  \
        trace_t __trace;                                                                                                   \
        TRACE_init_trace(&__trace, TO_TRACE_CONF((ctx)->config));                                                          \
        TRACE_create_root(&__trace, TRACE_SEVERITY_ERROR, (loc), "%s: " fmt, __visitor ? __visitor->name : "", ##__VA_ARGS__); \
        TRACE_print_and_free_trace(&__trace);                                                                              \
} while (0)

#define ASTVIS_INFO(ctx, loc, fmt, ...) do {                                                                               \
        ast_visitor_t* __visitor = ASTWLK_visitor((ctx));                                                                  \
        trace_t __trace;                                                                                                   \
        TRACE_init_trace(&__trace, TO_TRACE_CONF((ctx)->config));                                                          \
        TRACE_create_root(&__trace, TRACE_SEVERITY_INFO, (loc), "%s: " fmt, __visitor ? __visitor->name : "", ##__VA_ARGS__); \
        TRACE_print_and_free_trace(&__trace);                                                                              \
} while (0)

#define REBUILD_CODE_0TRG(nd) do {             \
        set_t __s;                             \
        set_init(&__s, SET_NO_CMP);            \
        RST_restore_code(stdout, nd, &__s, 0); \
        set_free(&__s);                        \
} while (0)

#define REBUILD_CODE_1TRG(nd, trg) do {        \
        set_t __s;                             \
        set_init(&__s, SET_NO_CMP);            \
        set_add(&__s, trg);                    \
        RST_restore_code(stdout, nd, &__s, 0); \
        set_free(&__s);                        \
} while (0)

#define REBUILD_CODE_2TRG(nd, ftrg, strg) do { \
        set_t __s;                             \
        set_init(&__s, SET_NO_CMP);            \
        set_add(&__s, ftrg);                   \
        set_add(&__s, strg);                   \
        RST_restore_code(stdout, nd, &__s, 0); \
        set_free(&__s);                        \
} while (0)

char* ASTVIS_HELPERS_fmt_tkn_op(token_type_t t);
char* ASTVIS_HELPERS_fmt_type_size(type_size_t s);
token_t* ASTVIS_HELPERS_get_base_type_token(ast_node_t* nd, int* ptr);
list_t* ASTVIS_HELPERS_call_args(ast_node_t* nd);
ast_node_t* ASTVIS_HELPERS_call_callee(ast_node_t* nd);
int ASTVIS_HELPERS_has_parent_token(ast_node_t* nd, token_type_t t);
type_size_t ASTVIS_HELPERS_get_token_bitness(token_t* tkn);
token_t* ASTVIS_HELPERS_get_token_from_type_id(symbol_id_t t_id, typetab_ctx_t* tctx);
token_t* ASTVIS_HELPERS_get_token_from_ast(ast_node_t* n, int* ptr, sym_table_t* smt);
int ASTVIS_HELPERS_check_assign_types(char* msg, ast_node_t* l, ast_node_t* r, ast_walker_t* ctx);
int ASTVIS_HELPERS_search_term_node(ast_node_t* nd, int* found, int* type);
int ASTVIS_HELPERS_check_return_statement(char* fname, ast_node_t* nd, token_t* rtype, ast_walker_t* ctx);

#endif
