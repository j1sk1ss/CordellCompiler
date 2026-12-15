#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (b->op == HIR_SYSC || b->op == HIR_STORE_SYSC) return 1;
    func_info_t fi = { .name = NULL };
    variable_info_t vi = { .v_id = NO_SYMBOL_ID };
    if (
        !FNTB_get_info_id(b->sarg->storage.str.s_id, &fi, &ctx->smt->f) &&
        (!HIR_is_vartype(b->sarg->t) || !VRTB_get_info_id(b->sarg->storage.var.v_id, &vi, &ctx->smt->v))
    ) return 1;

    if (fi.name && fi.name->requals(fi.name, "syscall")) return 1;
    
    list_t expected;
    list_init(&expected);

    type_info_t ti;
    if (
        vi.v_id != NO_SYMBOL_ID                                                         &&
        TPTB_get_info_id(TPTB_resolve_parent(vi.t_id, &ctx->smt->t), &ti, &ctx->smt->t) &&
        ti.t == TYPE_SIGNATURE
    ) {
        foreach (symbol_id_t t_id, &ti.body.signature.arg_types) {
            list_add(&expected, (void*)t_id);
        }
    }
    else {
        fn_iterate_args (&fi) {
            if (arg->t->t_type == VAR_ARGUMENTS_TOKEN) break;
            list_add(&expected, (void*)arg->sinfo.t_id);
        }
    }

    trace_t trace;
    TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

    int arg_index = 0;
    hir_subject_t** hir_args = (hir_subject_t**)list_flatten(&b->targ->storage.list.h);
    if (!hir_args) {
        list_free(&expected);
        TRACE_unload_trace(&trace);
        return 1;
    }

    trace_id_t trace_id = TRACE_NO_ID;
    foreach (symbol_id_t expected_id, &expected) {
        if (!HIRVIS_HELPERS_compare_expected_with_provided(expected_id, hir_args[arg_index], ctx->smt)) {
            char received[64], expected[64];
            HIRVIS_HELPERS_create_type_name_from_tid(expected_id, ctx->smt, expected, sizeof(expected));
            if (!HIR_is_vartype(hir_args[arg_index]->t))  HIRVIS_HELPERS_create_type_name(hir_args[arg_index]->t, hir_args[arg_index]->ptr, received, sizeof(received));
            else {
                variable_info_t vi;
                if (VRTB_get_info_id(hir_args[arg_index]->storage.var.v_id, &vi, &ctx->smt->v)) {
                    HIRVIS_HELPERS_create_type_name_from_tid(vi.t_id, ctx->smt, received, sizeof(received));
                }
            }
            
            if (trace_id == TRACE_NO_ID) {
                trace_id = TRACE_create_root(
                    &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
                    "%s: %s '%s' has arguments of the wrong type. Consider using the 'as' operator.", HIRWLK_visitor(ctx)->name,
                    fi.name ? "Function" : "Call of", fi.name ? fi.name->body : HIRVIS_HELPERS_resolve_variable_name(b->sarg->storage.var.v_id, ctx->smt)
                );
            }

            if (HIR_is_defined_type(hir_args[arg_index]->t)) {
                defined_variable_t di;
                if (!HIRVIS_HELPERS_resolve_subject_value(hir_args[arg_index], ctx->smt, &di)) continue;
                TRACE_add_note(
                    &trace, trace_id, &ctx->curr_location,
                    "Value '%ld' has type '%s'. Consider using 'as %s'.", di.const_value, received, expected
                );
            }
            else {
                variable_info_t vi;
                if (!VRTB_get_info_id(hir_args[arg_index]->storage.var.v_id, &vi, &ctx->smt->v)) continue;
                TRACE_add_note(
                    &trace, trace_id, &ctx->curr_location,
                    "Variable '%s' has type '%s'. Consider using 'as %s'.", vi.name->body, received, expected
                );

                file_position_t loc;
                HIRVIS_HELPERS_sparce_find_variable_define_location(b, hir_args[arg_index]->storage.var.v_id, &loc);
                TRACE_add_note(&trace, trace_id, &loc, "Variable '%s' is declared here.", vi.name->body);
            }

        }

        arg_index++;
    }

    mm_free(hir_args);
    TRACE_print_and_free_trace(&trace);
    list_free(&expected);
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.wrong_arg_type",
    .trg     = CALL_INST | RET_CALL_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_WRONG_ARG_TYPE_get_visitor() {
    return &_visitor;
}
