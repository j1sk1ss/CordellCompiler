/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef HIR_VISITORS_COMMON_H_
#define HIR_VISITORS_COMMON_H_

#include <csa/hir/hir_walker.h>
#include <csa/misc/trace.h>

typedef enum {
    HIR_VALUE_TRACE_POSSIBLE,
    HIR_VALUE_TRACE_EXACT
} hir_value_trace_mode_t;

/* Check whether a subject can be equal to a value and report an error trace
   when it can.
   Params:
       - `hb` - HIR block where the checked operation is performed.
       - `bb` - CFG block.
       - `s` - Checked subject.
       - `ctx` - HIR walker context.
       - `value` - Value to compare with.
       - `value_name` - User-facing value name. Pass NULL to use `value`.
       - `mode` - Whether possible equality is enough, or exact equality is required.
       - `error` - Error message prefix.

   Returns 1 if the check succeeds, otherwise 0. */
int HIR_SEM_check_subject_value_and_provide_trace_ex(
    hir_block_t* hb, cfg_block_t* bb, hir_subject_t* s, sym_table_t* smt, hir_walker_t* ctx,
    long long value, char* value_name, hir_value_trace_mode_t mode, char* error
);

int HIR_SEM_check_subject_value_and_provide_trace(
    hir_block_t* hb, cfg_block_t* bb, hir_subject_t* s, sym_table_t* smt, hir_walker_t* ctx,
    long long value, char* error
);


typedef struct {
    long long const_value;
    char      defined_value;
} defined_variable_t;

int HIRVIS_HELPERS_resolve_named_variable_info(symbol_id_t id, sym_table_t* smt, variable_info_t* out);
char* HIRVIS_HELPERS_resolve_variable_name(symbol_id_t id, sym_table_t* smt);
int HIRVIS_HELPERS_resolve_subject_value(hir_subject_t* s, sym_table_t* smt, defined_variable_t* out);
int HIRVIS_HELPERS_subject_is_statically_known_not_value(hir_subject_t* s, sym_table_t* smt, long long value);
int HIRVIS_HELPERS_sparce_find_variable_define_location(hir_block_t* b, symbol_id_t v_id, file_position_t* loc);
file_position_t HIRVIS_HELPERS_find_variable_define_location_or_current(hir_block_t* b, symbol_id_t v_id, file_position_t* current);
char* HIRVIS_HELPERS_value_name_or_numeric(long long value, char* value_name, char* buffer, int buffer_size);
symbol_id_t HIRVIS_HELPERS_get_parent_id(symbol_id_t v_id, sym_table_t* smt);
int HIRVIS_HELPERS_format_dag_subject_name_rec(hir_subject_t* s, sym_table_t* smt, dag_ctx_t* dctx, char* buff, int buff_size, int depth);
char* HIRVIS_HELPERS_format_subject_name(hir_subject_t* s, sym_table_t* smt, dag_ctx_t* dctx, char* buff, int buff_size);
file_position_t HIRVIS_HELPERS_find_instruction_location_or_current(hir_block_t* b, file_position_t* current);
hir_subject_t* HIRVIS_HELPERS_get_call_arg_at(hir_block_t* call, long index);
int HIRVIS_HELPERS_is_direct_call_to(hir_block_t* h, symbol_id_t f_id);
int HIRVIS_HELPERS_find_formal_argument_index(cfg_func_t* function, hir_subject_t* subject, long* index);
symbol_id_t HIRVIS_HELPERS_formal_argument_variable_id(ast_node_t* arg);
int HIRVIS_HELPERS_formal_argument_is_not_null(ast_node_t* arg, sym_table_t* smt, variable_info_t* out);
char* HIRVIS_HELPERS_z3_answer_phrase(int z3_answer);
int HIRVIS_HELPERS_raw_streq(char* a, char* b);
int HIRVIS_HELPERS_add_interprocedural_value_notes_rec(
    trace_t* trace, trace_id_t trace_id, cfg_block_t* bb, hir_subject_t* subject, sym_table_t* smt,
    hir_walker_t* ctx, long long value, char* value_repr, int depth
);
int HIRVIS_HELPERS_add_interprocedural_value_notes(
    trace_t* trace, trace_id_t trace_id, cfg_block_t* bb, hir_subject_t* subject, sym_table_t* smt,
    hir_walker_t* ctx, long long value, char* value_repr
);
int HIRVIS_HELPERS_create_type_name(hir_subject_type_t t, int ptr, char* buffer, int buffer_size);
int HIRVIS_HELPERS_create_type_name_from_tid(symbol_id_t t_id, sym_table_t* smt, char* buffer, int buffer_size);
int HIRVIS_HELPERS_compare_expected_with_provided(symbol_id_t t_id, hir_subject_t* provided, sym_table_t* smt);
int HIRVIS_HELPERS_is_library_syscall_call(hir_block_t* b, sym_table_t* smt);
int HIRVIS_HELPERS_resolve_array_source(hir_subject_t* subject, sym_table_t* smt, symbol_id_t* array_id, array_info_t* ai);
int HIRVIS_HELPERS_subject_can_be_ge_llong_at_block(
    z3_analyzer_t* z3, cfg_func_t* function, cfg_block_t* block, hir_subject_t* subject, sym_table_t* smt, long long value
);

#endif
