/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef SEMANTIC_H_
#define SEMANTIC_H_

#include <symtab/symtab.h>

/* Fast AST analysis */
#include <csa/ast/ast_walker.h>
#include <csa/ast/visitors/checkers.h>

/* HIR based analysis (deep static analysis) */
#include <hir/cfg.h>

#include <csa/hir/hir_walker.h>
#include <csa/hir/visitors/checkers.h>

#define DEF_CONF (csa_conf_t) { .l_conf = { .provide_files = 1, .provide_lines = 1, .provide_rows = 1 } }

int SEM_perform_ast_check(ast_ctx_t* actx, sym_table_t* smt, csa_conf_t conf);
int SEM_perform_hir_check(cfg_ctx_t* ctx, dag_ctx_t* dctx, sym_table_t* smt, csa_conf_t conf);

#endif