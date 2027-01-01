/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef AST_VISITORS_MODULES_H_
#define AST_VISITORS_MODULES_H_

#include <csa/ast/visitors/common.h>
#include <csa/ast/visitors/cpllib_db.h>

ast_visitor_t* ASTVIS_VALID_FUNCTION_NAME_get_visitor();
ast_visitor_t* ASTVIS_DUPLICATED_BRANCHES_get_visitor();
ast_visitor_t* ASTVIS_INEFFICIENT_WHILE_get_visitor();
ast_visitor_t* ASTVIS_INEFFICIENT_SWITCH_get_visitor();
ast_visitor_t* ASTVIS_NON_IDIOMATIC_CAST_get_visitor();
ast_visitor_t* ASTVIS_NON_IDIOMATIC_EXIT_get_visitor();
ast_visitor_t* ASTVIS_SELF_INIT_get_visitor();
ast_visitor_t* ASTVIS_RTYPE_ASSIGN_get_visitor();
ast_visitor_t* ASTVIS_NOT_INIT_get_visitor();
ast_visitor_t* ASTVIS_INCORRECT_ALIGN_get_visitor();
ast_visitor_t* ASTVIS_WRONG_RTYPE_get_visitor();
ast_visitor_t* ASTVIS_DEADCODE_get_visitor();
ast_visitor_t* ASTVIS_BREAK_WITHOUT_STATEMENT_get_visitor();
ast_visitor_t* ASTVIS_WRONG_ARG_TYPE_get_visitor();
ast_visitor_t* ASTVIS_RO_ASSIGN_get_visitor();
ast_visitor_t* ASTVIS_NO_EXIT_get_visitor();
ast_visitor_t* ASTVIS_WRONG_EXIT_get_visitor();
ast_visitor_t* ASTVIS_MISSING_CPLLIB_INCLUDE_get_visitor();

#endif
