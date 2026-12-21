#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* type  = nd->conv_node.type;
    ast_node_t* value = nd->conv_node.value;
    if (
        type && type->t && value && value->t &&
        TKN_is_builtin_type(type->t) &&
        !type->t->flags.ptr          &&
        value->t->t_type == UNKNOWN_NUMERIC_TOKEN
    ) {
        ASTVIS_WARNING(
            ctx, &nd->t->finfo,
            "Non-idiomatic cast of '%s'; use '%s%s' instead.",
            value->t->body->body,
            value->t->body->body, type->t->body->body
        );
        REBUILD_CODE_1TRG(nd, nd);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.non_idiomatic_cast",
    .trg     = CAST_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_NON_IDIOMATIC_CAST_get_visitor() {
    return &_visitor;
}
