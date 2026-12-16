#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (b->op != HIR_GDREF) return 1;
    func_info_t fi;
    if (!FNTB_get_info_id(bb->pfunc->f_id, &fi, &ctx->smt->f)) {
        return 1;
    }

    if (fi.name && fi.name->requals(fi.name, "syscall")) return 1;

    return HIR_SEM_check_subject_value_and_provide_trace_ex(
        b, bb, b->sarg, ctx->smt, ctx, 0, "NULL", HIR_VALUE_TRACE_POSSIBLE, "NULL dereference."
    );
}

static hir_visitor_t _visitor = {
    .name    = "hir.null.gdref",
    .trg     = GDREF_INST | RET_CALL_INST | CALL_INST,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_NULL_GDREF_get_visitor() {
    return &_visitor;
}
