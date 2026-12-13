#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (
        !ctx->flags.in_loop  &&
        !ctx->flags.in_while &&
        !ctx->flags.in_switch
    ) {
        ASTVIS_WARNING(ctx, &nd->t->finfo, "The 'break' statement is not inside a loop or switch.");
        REBUILD_CODE_1TRG(nd->p, nd);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.break_without_statement",
    .trg     = BREAK_NODE,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_BREAK_WITHOUT_STATEMENT_get_visitor() {
    return &_visitor;
}
