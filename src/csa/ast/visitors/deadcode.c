#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (nd->siblings.n) {
        SEMANTIC_WARNING(" %s 'Dead Code' after the termination statement!", FMT_LOC(&nd->t->finfo));
        REBUILD_CODE_1TRG(nd->p, nd->siblings.n);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.deadcode",
    .trg     = TERM_NODE,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_DEADCODE_get_visitor() {
    return &_visitor;
}
