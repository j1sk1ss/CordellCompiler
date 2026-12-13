#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (
        TKN_is_builtin_type(nd->c->t) &&
        !nd->c->t->flags.ptr          &&
        nd->c->siblings.n->t->t_type == UNKNOWN_NUMERIC_TOKEN
    ) {
        ASTVIS_WARNING(
            ctx, &nd->t->finfo,
            "Non-idiomatic cast found for '%s'. Use '%s%s' instead.",
            nd->c->siblings.n->t->body->body,
            nd->c->siblings.n->t->body->body, nd->c->t->body->body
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
