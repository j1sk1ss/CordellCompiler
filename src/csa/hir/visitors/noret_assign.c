#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;

    if (b->op == HIR_SYSC || b->op == HIR_STORE_SYSC) return 1;
    func_info_t fi;
    if (
        b->sarg->t != HIR_FNAME ||
        !FNTB_get_info_id(b->sarg->storage.str.s_id, &fi, &ctx->smt->f)
    ) return 1;

    if (
        !fi.rtype ||
        (fi.rtype->t->t_type == I0_TYPE_TOKEN && !fi.rtype->t->flags.ptr)
    ) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
            "%s: Function '%s' does not return a value, but its result is used. Consider changing the return type.", HIRWLK_visitor(ctx)->name,
            fi.name->body
        );

        TRACE_print_and_free_trace(&trace);
        return 0;
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.noret_assign",
    .trg     = RET_CALL_INST,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_NORET_ASSIGN_get_visitor() {
    return &_visitor;
}
