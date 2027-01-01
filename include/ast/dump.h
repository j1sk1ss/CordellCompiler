/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef AST_DUMP_H_
#define AST_DUMP_H_

#include <stdio.h>
#include <string.h>
#include <ast/ast.h>

const char* DUMP_format_token_type(token_type_t t);
const char* DUMP_format_token(token_t* t);
int         DUMP_format_astctx(ast_ctx_t* ctx, FILE* output);

#endif