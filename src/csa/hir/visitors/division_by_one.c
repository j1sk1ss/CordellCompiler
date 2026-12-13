#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (b->op != HIR_iDIV && b->op != HIR_iMOD) return 1;
    if (!HIR_SEM_check_subject_value_and_provide_trace_ex(
        b, bb, b->targ, ctx->smt, ctx, 1, NULL, HIR_VALUE_TRACE_EXACT,
        "Division by one: this expression does not change anything."
    )) return 0;
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.division_by_one",
    .trg     = STMT_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_DIVISION_BY_ONE_get_visitor() {
    return &_visitor;
}
