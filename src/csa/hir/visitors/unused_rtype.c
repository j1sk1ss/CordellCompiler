#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;

    func_info_t fi;
    if (
        (!b->sarg || b->sarg->t != HIR_FNAME) ||
        !FNTB_get_info_id(b->sarg->storage.str.s_id, &fi, &ctx->smt->f)
    ) return 1;

    if (fi.name && fi.name->requals(fi.name, "syscall")) return 1;

    if (fi.rtype && fi.rtype->t->t_type != I0_TYPE_TOKEN) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

        char rtype[64];
        HIRVIS_HELPERS_create_type_name(HIR_get_tmptype_tkn(fi.rtype->t, 0), fi.rtype->t->flags.ptr, rtype, sizeof(rtype));
        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
            "%s: Function '%s' returns '%s', but the call does not store the result.", HIRWLK_visitor(ctx)->name,
            fi.name->body, rtype
        );

        TRACE_print_and_free_trace(&trace);
        return 0;
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.unused_rtype",
    .trg     = CALL_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_UNUSED_RTYPE_get_visitor() {
    return &_visitor;
}
