#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* fname = nd->function_node.name;
    if (!fname) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(fname->sinfo.v_id, &fi, &ctx->smt->f)) return 0;
    if (!fi.rtype) {
        ASTVIS_INFO(
            ctx, &nd->t->finfo,
            "Consider adding a return type to function '%s'. Use the '-> type' syntax to provide the compiler "
            "and the static analyzer with the necessary information.",
            fname->t->body->body
        );
        return 1;
    }

    return ASTVIS_HELPERS_check_return_statement(fi.name->body, nd->function_node.body, fi.rtype->t, ctx);
}

static ast_visitor_t _visitor = {
    .name    = "ast.wrong_rtype",
    .trg     = FUNCTION_NODE,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_WRONG_RTYPE_get_visitor() {
    return &_visitor;
}
