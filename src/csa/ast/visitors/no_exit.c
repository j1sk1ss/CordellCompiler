#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    int has_ret = 0;
    ASTVIS_HELPERS_search_term_node(nd->c, &has_ret, NULL);
    if (!has_ret) {
        SEMANTIC_WARNING(" %s Start doesn't have the 'exit' keyword on all paths!", FMT_LOC(&nd->t->finfo));
        REBUILD_CODE_1TRG(nd, NULL);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.no_exit",
    .trg     = START_NODE,
    .level   = ATTENTION_BLOCK_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_NO_EXIT_get_visitor() {
    return &_visitor;
}
