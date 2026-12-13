#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* fname = nd->c;
    if (!fname) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(fname->sinfo.v_id, &fi, &ctx->smt->f)) return 0;
    if (!fi.rtype) {
        ASTVIS_INFO(
            ctx, &nd->t->finfo,
            "Consider to add a return type to the '%s' function! It can be performed with '-> type' lexem and "
            "will provide to the compiler and the static analyzer all essential information for work.",
            fname->t->body->body
        );
        return 1;
    }

    return ASTVIS_HELPERS_check_return_statement(fi.name->body, nd->c, fi.rtype->t, ctx);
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
