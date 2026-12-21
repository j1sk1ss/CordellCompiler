#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* parent = nd->p;
    if (!parent || !parent->t || parent->t->t_type != SCOPE_TOKEN) return 1;

    ast_node_t* next = NULL;
    int seen = 0;
    foreach (ast_node_t* child, &parent->scope_node.body) {
        if (seen) {
            next = child;
            break;
        }

        if (child == nd) seen = 1;
    }

    if (next) {
        ASTVIS_WARNING(ctx, &nd->t->finfo, "Dead code after the termination statement.");
        REBUILD_CODE_1TRG(parent, next);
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
