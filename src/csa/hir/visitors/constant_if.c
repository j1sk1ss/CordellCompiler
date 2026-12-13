#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;

    func_info_t fi;
    if (!FNTB_get_info_id(bb->pfunc->f_id, &fi, &ctx->smt->f)) {
        return 1;
    }

    trace_t trace;
    TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));
    if (Z3_is_edge_feasible(ctx->z3, bb->pfunc, bb, bb->l) == Z3A_NO) {
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,
            "Can't reach the 'then' branch! Consider to refactor the code."
        );
    }
    else if (Z3_is_edge_feasible(ctx->z3, bb->pfunc, bb, bb->jmp) == Z3A_NO) {
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,
            "Can't reach the 'else' branch! Consider to refactor the code."
        );
    }

    defined_variable_t di;
    if (HIRVIS_HELPERS_resolve_subject_value(b->farg, ctx->smt, &di)) switch (di.defined_value) {
        case 1: {
            TRACE_create_root(
                &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,
                "'If' with a constant value '%s'!", di.const_value ? "true" : "false"
            );
            break;
        }
        case 2: {
            file_position_t loc;
            HIRVIS_HELPERS_sparce_find_variable_define_location(b, b->farg->storage.var.v_id, &loc);
            trace_id_t trace_id = TRACE_create_root(
                &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,
                "Condition with a constant value (variable '%s' is equals '%s' (%i))!",
                HIRVIS_HELPERS_resolve_variable_name(b->farg->storage.var.v_id, ctx->smt), di.const_value ? "true" : "false", di.const_value
            );
            TRACE_add_note(
                &trace, trace_id, &loc, "Variable '%s' declared as a constant here!",
                HIRVIS_HELPERS_resolve_variable_name(b->farg->storage.var.v_id, ctx->smt)
            );
            break;
        }
        default: break;
    }

    TRACE_print_and_free_trace(&trace);
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.constant_if",
    .trg     = IF_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_CONSTANT_IF_get_visitor() {
    return &_visitor;
}
