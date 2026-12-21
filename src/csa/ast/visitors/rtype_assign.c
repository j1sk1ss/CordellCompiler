#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    
    ast_node_t *larg = NULL, *rarg = NULL;
    if (TKN_is_operand(nd->t)) {
        larg = nd->binary_node.left;
        rarg = nd->binary_node.right;
    }
    else {
        larg = nd->var_decl_node.name;
        rarg = nd->var_decl_node.init;
    }

    if (!larg || !rarg || !rarg->t || rarg->t->t_type != CALLING_TOKEN) return 1;

    func_info_t fi;
    ast_node_t* callee = rarg->call_node.callee;
    if (!callee || !FNTB_get_info_id(callee->sinfo.v_id, &fi, &ctx->smt->f)) return 1;
    if (!fi.rtype) return 1;

    int ptr = 0;
    token_t* ltype = ASTVIS_HELPERS_get_token_from_ast(larg, &ptr, ctx->smt);
    if (!ltype) return 1;
    if (TKN_variable_bitness(fi.rtype->t, 1) != MAX(TKN_variable_bitness(ltype, 1), (type_size_t)ptr)) {
        ASTVIS_WARNING(
            ctx, &larg->t->finfo,
            "Function '%s' returns '%s', which does not match the %s type '%s'.",
            fi.name->body, RST_restore_type(fi.rtype->t), ASTVIS_HELPERS_fmt_tkn_op(nd->t->t_type), RST_restore_type(ltype)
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
