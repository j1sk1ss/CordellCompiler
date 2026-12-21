#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    int has_ret = 0;
    ASTVIS_HELPERS_search_term_node(nd->start_node.body, &has_ret, NULL);
    if (!has_ret) {
        ASTVIS_WARNING(ctx, &nd->t->finfo, "The start block does not have an 'exit' statement on all paths.");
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
