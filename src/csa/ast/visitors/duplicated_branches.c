#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* lbranch = nd->c->siblings.n;
    if (!lbranch) return 1;
    ast_node_t* rbranch = lbranch->siblings.n;
    if (!rbranch) return 1;
    
    if (AST_hash_node(lbranch) == AST_hash_node(rbranch)) {
        SEMANTIC_WARNING(
            " Possible branch duplication! The branch at %s is similar to the branch at %s! "
            "Consider to refactor the logic and delete the copied branch. If this isn't possible, "
            "ignore this warning.",
            FMT_LOC(&lbranch->t->finfo), FMT_LOC(&rbranch->t->finfo)
        );
        REBUILD_CODE_2TRG(nd, lbranch, rbranch);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.duplicated_branches",
    .trg     = IF_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_DUPLICATED_BRANCHES_get_visitor() {
    return &_visitor;
}
