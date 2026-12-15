#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (
        b->op != HIR_SYSC && b->op != HIR_STORE_SYSC &&
        !HIRVIS_HELPERS_is_library_syscall_call(b, ctx->smt)
    ) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(bb->pfunc->f_id, &fi, &ctx->smt->f)) {
        return 1;
    }

    hir_subject_t* number = list_get_head(&b->targ->storage.list.h);
    defined_variable_t di;
    if (!HIRVIS_HELPERS_resolve_subject_value(number, ctx->smt, &di) || di.defined_value == 3) {
        return 1;
    }

    trace_t trace;
    TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

    int table_size = -1;
    syscall_t* table = NULL;
    hir_subject_t** flatten_input = (hir_subject_t**)list_flatten(&b->targ->storage.list.h);
    if (!flatten_input) goto _force_exit_syscall_checker;
    switch (CONF_get_system_type()) {
        case MACHO64: {
            table_size = SYSCHECK_get_macoh_x86_64_syscall_table(&table);
            di.const_value -= 0x2000000;
            break;
        }
        case LINUX64: table_size = SYSCHECK_get_linux_x86_64_syscall_table(&table); break;
        default: goto _force_exit_syscall_checker;
    }

    if (di.const_value >= table_size || di.const_value < 0) {
        trace_id_t trace_id = TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
            "%s: The selected architecture has no registered syscall for value %li.", HIRWLK_visitor(ctx)->name, di.const_value
        );
        if (di.defined_value == 2) {
            file_position_t loc;
            HIRVIS_HELPERS_sparce_find_variable_define_location(b, number->storage.var.v_id, &loc);
            TRACE_add_note(
                &trace, trace_id, &loc, "Variable '%s' is assigned this value here.",
                HIRVIS_HELPERS_resolve_variable_name(number->storage.var.v_id, ctx->smt)
            );
        }
        goto _force_exit_syscall_checker;
    }

    syscall_t syscall = table[di.const_value];
    if (syscall.security > ctx->acceptable_level) {
        TRACE_create_root(
            &trace, TRACE_SEVERITY_ERROR, &ctx->curr_location, 
            "%s: Syscall %i (%s, %s) has security level %i, which exceeds the acceptance level (%i). Consider removing this call or raising the acceptance level.", HIRWLK_visitor(ctx)->name,
            di.const_value, syscall.name, syscall.description, syscall.security, ctx->acceptable_level
        );
        goto _force_exit_syscall_checker;
    }

    trace_id_t wrong_args_trace_id = TRACE_NO_ID;
    for (int arg_index = 1; arg_index < syscall.argc && arg_index < list_size(&b->targ->storage.list.h); arg_index++) {
        int sarg_index = arg_index - 1;
        if (
            HIR_get_tmp_type(flatten_input[arg_index]->t) != syscall.types[sarg_index].t ||
            flatten_input[arg_index]->ptr != syscall.types[sarg_index].ptr
        ) {
            char received[64] = { 0 }, expected[64] = { 0 };
            HIRVIS_HELPERS_create_type_name(syscall.types[sarg_index].t, syscall.types[sarg_index].ptr, expected, sizeof(expected));
            HIRVIS_HELPERS_create_type_name(flatten_input[arg_index]->t, flatten_input[arg_index]->ptr, received, sizeof(received));
            if (wrong_args_trace_id == TRACE_NO_ID) {
                wrong_args_trace_id = TRACE_create_root(
                    &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
                    "%s: Syscall (%s, %s) with number %i has arguments of the wrong type. This can lead to undefined behavior; consider casting them:", HIRWLK_visitor(ctx)->name,
                    syscall.name, syscall.description, di.const_value
                );
            }
            TRACE_add_note(
                &trace, wrong_args_trace_id, &ctx->curr_location,
                "Argument %i (%s, %s) must have type '%s', but '%s' was provided. Consider casting it with 'as %s'.",
                arg_index + 1, syscall.types[sarg_index].name, syscall.types[sarg_index].description, expected, received, expected
            );

            if (!HIR_is_defined_type(flatten_input[arg_index]->t)) {
                file_position_t loc;
                HIRVIS_HELPERS_sparce_find_variable_define_location(b, flatten_input[arg_index]->storage.var.v_id, &loc);
                TRACE_add_note(&trace, wrong_args_trace_id, &loc, "The variable is defined here!");
            }
        }

        z3_result_t is_null = Z3_check_subject_eq_llong(ctx->z3, bb->pfunc, flatten_input[arg_index], 0);
        if (syscall.types[sarg_index].dereference && is_null != Z3A_NO && is_null != Z3A_UNKNOWN) {
            char _[64] = { 0 };
            char* source = HIRVIS_HELPERS_format_subject_name(flatten_input[arg_index], ctx->smt, ctx->dctx, _, sizeof(_));
            TRACE_create_root(
                &trace, is_null == Z3A_YES ? TRACE_SEVERITY_ERROR : TRACE_SEVERITY_WARNING, &ctx->curr_location,  
                "%s: Syscall dereferences argument %i, but %s %s NULL.", HIRWLK_visitor(ctx)->name,
                sarg_index + 1, source, is_null == Z3A_YES ? "is" : "can be"
            );
        }
    }

_force_exit_syscall_checker: {}
    if (flatten_input) mm_free(flatten_input);
    TRACE_print_and_free_trace(&trace);
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.syscall",
    .trg     = CALL_INST | RET_CALL_INST,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_SYSCALL_get_visitor() {
    return &_visitor;
}
