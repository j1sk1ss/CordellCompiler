#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (!HIRVIS_HELPERS_is_direct_call_to(b, NO_SYMBOL_ID)) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(b->sarg->storage.str.s_id, &fi, &ctx->smt->f) || !fi.args) {
        return 1;
    }

    int arg_index = 0;
    fn_iterate_args (&fi) {
        if (arg->t->t_type == VAR_ARGUMENTS_TOKEN) break;

        variable_info_t formal;
        if (HIRVIS_HELPERS_formal_argument_is_not_null(arg, ctx->smt, &formal)) {
            hir_subject_t* actual = HIRVIS_HELPERS_get_call_arg_at(b, arg_index);
            if (actual) {
                char error[192] = { 0 };
                snprintf(
                    error, sizeof(error),
                    "not_null argument violation in call to '%s': argument #%i ('%s') can be NULL",
                    fi.name ? fi.name->body : "function", arg_index + 1, formal.name ? formal.name->body : "argument"
                );
                HIR_SEM_check_subject_value_and_provide_trace_ex(
                    b, bb, actual, ctx->smt, ctx, 0, "NULL", HIR_VALUE_TRACE_POSSIBLE, error
                );
            }
        }

        arg_index++;
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.null_notnull",
    .trg     = CALL_INST | RET_CALL_INST,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_NULL_NOTNULL_get_visitor() {
    return &_visitor;
}
