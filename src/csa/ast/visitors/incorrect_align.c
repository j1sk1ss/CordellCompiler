#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* name = nd->var_decl_node.name;
    if (!name) return 1;
    variable_info_t vi;
    if (!VRTB_get_info_id(name->sinfo.v_id, &vi, &ctx->smt->v)) return 0;
    if (vi.vmi.align % 2 != 0) {
        ASTVIS_WARNING(
            ctx, &nd->t->finfo,
            "Variable '%s' has an odd alignment ('%i' %% 2 != 0).",
            vi.name->body, vi.vmi.align
        );
        REBUILD_CODE_1TRG(nd, nd);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.incorrect_align",
    .trg     = DECLARATION_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_INCORRECT_ALIGN_get_visitor() {
    return &_visitor;
}
