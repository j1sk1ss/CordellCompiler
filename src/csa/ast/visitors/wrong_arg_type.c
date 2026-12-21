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

        ASTVIS_ERROR(
            ctx, (callee && callee->t) ? &callee->t->finfo : &nd->t->finfo,
            "Function '%s' is not registered. Check previous logs.",
            (callee && callee->t && callee->t->body) ? callee->t->body->body : ""
        );

        return 0;
    }
    if (!fi.args) return 1;

    list_t* provided_args = ASTVIS_HELPERS_call_args(nd);
    list_t* expected_args = &fi.args->scope_node.body;
    if (!provided_args) return 1;

    list_iter_t pit, eit;
    list_iter_hinit(provided_args, &pit);
    list_iter_hinit(expected_args, &eit);
    ast_node_t *provided_arg = NULL, *expected_arg = NULL;
    while (
        list_iter_next(&pit, (void**)&provided_arg) &&
        list_iter_next(&eit, (void**)&expected_arg)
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
