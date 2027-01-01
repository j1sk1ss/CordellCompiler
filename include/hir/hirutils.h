/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_UTILS_H_
#define HIR_UTILS_H_

#include <utils.h>
#include <hir/hir.h>
#include <symtab/symtab.h>

status_code_t HIR_try_get_value_from_subject(hir_subject_t* s, big_int_t* val, sym_table_t* smt);

#endif