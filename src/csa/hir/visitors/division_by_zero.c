#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (b->op != HIR_iDIV && b->op != HIR_iMOD) return 1;
    char* zero_error = b->op == HIR_iDIV ? "Division by zero." : "Modulo by zero.";
    if (!HIR_SEM_check_subject_value_and_provide_trace_ex(
            b, bb, b->targ, ctx->smt, ctx, 0, NULL, HIR_VALUE_TRACE_EXACT, zero_error
    )) {
        return 0;
    }

    if (b->op == HIR_iDIV) {
        HIR_SEM_check_subject_value_and_provide_trace_ex(
            b, bb, b->sarg, ctx->smt, ctx, 0, NULL, HIR_VALUE_TRACE_EXACT,
            "Division of zero: this expression returns 0."
        );
    }

    if (
        !HIRVIS_HELPERS_subject_is_statically_known_not_value(b->targ, ctx->smt, 0) &&
        Z3_check_subject_eq_llong_at_block(ctx->z3, bb->pfunc, bb, b->targ, 0) == Z3A_MAYBE
    ) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,  "%s: Possible %s by zero: %s can be zero.", HIRWLK_visitor(ctx)->name,
            b->op == HIR_iDIV ? "division" : "modulo",
            HIR_is_vartype(b->targ->t) ? HIRVIS_HELPERS_resolve_variable_name(b->targ->storage.var.v_id, ctx->smt) : "Value"
        );
        TRACE_print_and_free_trace(&trace);
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.division_by_zero",
    .trg     = STMT_INST,
    .level   = ATTENTION_BLOCK_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_DIVISION_BY_ZERO_get_visitor() {
    return &_visitor;
}
