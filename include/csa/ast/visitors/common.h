#ifndef AST_VISITORS_COMMON_H_
#define AST_VISITORS_COMMON_H_

#include <stdio.h>
#include <limits.h>

#include <std/set.h>
#include <std/str.h>
#include <prep/token_types.h>

#include <csa/ast/ast_walker.h>
#include <csa/misc/restore.h>

#define SEMANTIC_ERROR(message, ...)   fprintf(stdout, "[ERROR]  " message "\n", ##__VA_ARGS__)
#define SEMANTIC_WARNING(message, ...) fprintf(stdout, "[WARNING]" message "\n", ##__VA_ARGS__)
#define SEMANTIC_INFO(message, ...)    fprintf(stdout, "[INFO]   " message "\n", ##__VA_ARGS__)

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

/* Format a source location according to the analyzer configuration.
   Params:
       - `p` - Source position.
       - `ctx` - Walker context.

   Returns the formatted location. */
char* ASTVIS_format_location(ast_walker_t* ctx, file_position_t* p);

#define FMT_LOC(p) ASTVIS_format_location(ctx, p)

char* ASTVIS_HELPERS_fmt_tkn_op(token_type_t t);
char* ASTVIS_HELPERS_fmt_type_size(type_size_t s);
token_t* ASTVIS_HELPERS_get_base_type_token(ast_node_t* nd, int* ptr);
ast_node_t* ASTVIS_HELPERS_call_args(ast_node_t* nd);
ast_node_t* ASTVIS_HELPERS_call_callee(ast_node_t* nd);
int ASTVIS_HELPERS_has_parent_token(ast_node_t* nd, token_type_t t);
type_size_t ASTVIS_HELPERS_get_token_bitness(token_t* tkn);
token_t* ASTVIS_HELPERS_get_token_from_type_id(symbol_id_t t_id, typetab_ctx_t* tctx);
token_t* ASTVIS_HELPERS_get_token_from_ast(ast_node_t* n, int* ptr, sym_table_t* smt);
int ASTVIS_HELPERS_check_assign_types(char* msg, ast_node_t* l, ast_node_t* r, ast_walker_t* ctx);
int ASTVIS_HELPERS_search_term_node(ast_node_t* nd, int* found, int* type);
int ASTVIS_HELPERS_check_return_statement(char* fname, ast_node_t* nd, token_t* rtype, ast_walker_t* ctx);

#endif
