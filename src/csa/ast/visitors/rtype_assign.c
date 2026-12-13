#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    
    ast_node_t* larg = nd->c;
    if (!larg) return 1;
    ast_node_t* rarg = larg->siblings.n;
    if (!rarg || rarg->t->t_type != CALLING_TOKEN) return 1;

    func_info_t fi;
    if (!rarg->c || !FNTB_get_info_id(rarg->c->sinfo.v_id, &fi, &ctx->smt->f)) return 1;
    if (!fi.rtype) return 1;

    int ptr = 0;
    token_t* ltype = ASTVIS_HELPERS_get_token_from_ast(larg, &ptr, ctx->smt);
    if (!ltype) return 1;
    if (TKN_variable_bitness(fi.rtype->t, 1) != MAX(TKN_variable_bitness(ltype, 1), (type_size_t)ptr)) {
        SEMANTIC_WARNING(
            " %s Function '%s' has the '%s' return type, and it doesn't match to the %s type '%s'!", 
            FMT_LOC(&larg->t->finfo), fi.name->body,
            RST_restore_type(fi.rtype->t), ASTVIS_HELPERS_fmt_tkn_op(nd->t->t_type), RST_restore_type(ltype)
        );

        REBUILD_CODE_1TRG(nd, rarg);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.rtype_assign",
    .trg     = DECLARATION_NODE | ASSIGN_NODE | EXPRESSION_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_RTYPE_ASSIGN_get_visitor() {
    return &_visitor;
}
