#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* cond = nd->c;
    if (!cond || !TKN_is_unknown_numeric(cond->t->t_type)) return 0;
    if (cond->t->body->to_llong(cond->t->body)) {
        SEMANTIC_INFO(
            " %s Consider to use a 'loop' statement instead of the 'while 1;'! It is more efficient and won't create additional compare", 
            FMT_LOC(&nd->t->finfo)
        );
        REBUILD_CODE_1TRG(nd, cond);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.inefficient_while",
    .trg     = WHILE_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_INEFFICIENT_WHILE_get_visitor() {
    return &_visitor;
}
