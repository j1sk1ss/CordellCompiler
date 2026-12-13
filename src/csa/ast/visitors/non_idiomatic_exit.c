#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (nd->t->t_type != EXIT_TOKEN) return 1;
    if (
        nd->c && nd->c->t && 
        !TKN_is_numeric(nd->c->t) && nd->c->t->body->to_ullong(nd->c->t->body, 10)
    ) {
        SEMANTIC_WARNING(
            " %s Non-idiomatic exit operation found. You can use 'exit' without any exit code.",
            FMT_LOC(&nd->t->finfo)
        );
        REBUILD_CODE_1TRG(nd, nd->c);
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.non_idiomatic_exit",
    .trg     = TERM_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_NON_IDIOMATIC_EXIT_get_visitor() {
    return &_visitor;
}
