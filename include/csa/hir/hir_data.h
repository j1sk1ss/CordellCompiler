/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_DATA_H_
#define HIR_DATA_H_

typedef enum {
    SETPOS_INST   = 1 << 0,
    IF_INST       = 1 << 1,
    LDREF_INST    = 1 << 2,
    GDREF_INST    = 1 << 3,
    REF_INST      = 1 << 4,
    PHI_INST      = 1 << 5,
    CALL_INST     = 1 << 6,
    RET_CALL_INST = 1 << 7,
    STMT_INST     = 1 << 8,
    DECL_INST     = 1 << 9,
    UNKNOWN_INST  = 1 << 10,
} hir_instruction_type_t;

#endif
