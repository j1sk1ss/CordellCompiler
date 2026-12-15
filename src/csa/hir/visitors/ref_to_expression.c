#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;

    trace_t trace;
    TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

    if (HIR_is_tmptype(b->sarg->t)) {
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
            "%s: Dangerous reference to a temporary value. Reference a variable with this value instead.", HIRWLK_visitor(ctx)->name
        );
    }

    TRACE_print_and_free_trace(&trace);
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.ref_to_expression",
    .trg     = REF_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_REF_TO_EXPRESSION_get_visitor() {
    return &_visitor;
}
