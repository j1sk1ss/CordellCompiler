#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;

    long f_id = 0;
    if (nd->t->t_type == START_TOKEN) f_id = nd->sinfo.v_id;
    else f_id = nd->c->sinfo.v_id;

    func_info_t fi;
    if (
        !FNTB_get_info_id(f_id, &fi, &ctx->smt->f) || 
        !fi.flags.entry
    ) return 1;

    int f = 0, t = 0;
    ASTVIS_HELPERS_search_term_node(nd->c, &f, &t);
    if (f && t == 2) {
        ASTVIS_INFO(
            ctx, &nd->t->finfo,
            "The function '%s' is an entry point! Consider the usage of the 'exit' statement over the 'return' statement!",
            fi.name->body
        );

        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.wrong_exit",
    .trg     = START_NODE | FUNCTION_NODE,
    .level   = ATTENTION_BLOCK_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_WRONG_EXIT_get_visitor() {
    return &_visitor;
}
