#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;

    func_info_t fi;
    ast_node_t* callee = ASTVIS_HELPERS_call_callee(nd);
    if (!callee || !FNTB_get_info_id(callee->sinfo.v_id, &fi, &ctx->smt->f)) {
        if (
            !callee || !callee->t ||
            (
                callee->t->t_type != FUNC_NAME_TOKEN &&
                callee->t->t_type != CALL_ADDR_TOKEN
            )
        ) return 1;

        SEMANTIC_ERROR(
            " %s Function '%s' isn't registered for some reason! Check previous logs!",
            FMT_LOC((callee && callee->t) ? &callee->t->finfo : &nd->t->finfo),
            (callee && callee->t && callee->t->body) ? callee->t->body->body : ""
        );

        return 0;
    }
    if (!fi.args) return 1;

    ast_node_t* provided_arg = ASTVIS_HELPERS_call_args(nd);
    ast_node_t* expected_arg = fi.args->c;
    for (
        ; provided_arg && expected_arg && expected_arg->t && expected_arg->t->t_type != SCOPE_TOKEN; 
        provided_arg = provided_arg->siblings.n, expected_arg = expected_arg->siblings.n
    ) {
        if (!ASTVIS_HELPERS_check_assign_types("Illegal argument", expected_arg, provided_arg, ctx)) {
            REBUILD_CODE_1TRG(nd, provided_arg);
        }
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.wrong_arg_type",
    .trg     = CALL_NODE,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_WRONG_ARG_TYPE_get_visitor() {
    return &_visitor;
}
