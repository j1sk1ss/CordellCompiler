#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* larg = nd->c;
    if (!larg) return 1;
    ast_node_t* rarg = larg->siblings.n;
    if (!rarg) return 1;

    if (larg->t->flags.ro) {
        SEMANTIC_ERROR(" %s Read-only variable '%s' is used to store a value!", FMT_LOC(&larg->t->finfo), larg->t->body->body);
        REBUILD_CODE_2TRG(nd, larg, rarg);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.ro_assign",
    .trg     = ASSIGN_NODE,
    .level   = ATTENTION_BLOCK_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_RO_ASSIGN_get_visitor() {
    return &_visitor;
}
