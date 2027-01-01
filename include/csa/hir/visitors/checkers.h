/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_VISITORS_MODULES_H_
#define HIR_VISITORS_MODULES_H_

#include <csa/hir/syscall.h>
#include <csa/hir/visitors/common.h>

hir_visitor_t* HIRVIS_CONSTANT_IF_get_visitor();
hir_visitor_t* HIRVIS_WRONG_ARG_TYPE_get_visitor();
hir_visitor_t* HIRVIS_UNUSED_RTYPE_get_visitor();
hir_visitor_t* HIRVIS_REF_TO_EXPRESSION_get_visitor();
hir_visitor_t* HIRVIS_DIVISION_BY_ONE_get_visitor();
hir_visitor_t* HIRVIS_ILLEGAL_STORE_get_visitor();
hir_visitor_t* HIRVIS_SYSCALL_get_visitor();
hir_visitor_t* HIRVIS_NORET_ASSIGN_get_visitor();
hir_visitor_t* HIRVIS_NULL_GDREF_get_visitor();
hir_visitor_t* HIRVIS_LDREF_get_visitor();
hir_visitor_t* HIRVIS_NULL_NOTNULL_get_visitor();
hir_visitor_t* HIRVIS_BAD_BUFFER_MOVE_get_visitor();
hir_visitor_t* HIRVIS_DIVISION_BY_ZERO_get_visitor();
hir_visitor_t* HIRVIS_GLIBC_get_visitor();

#endif
