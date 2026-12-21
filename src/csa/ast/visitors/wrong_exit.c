#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;

    long f_id = 0;
    if (nd->t->t_type == START_TOKEN) f_id = nd->sinfo.v_id;
    else if (nd->function_node.name)  f_id = nd->function_node.name->sinfo.v_id;

    func_info_t fi;
    if (
        !FNTB_get_info_id(f_id, &fi, &ctx->smt->f) || 
        !fi.flags.entry
    ) return 1;

    int f = 0, t = 0;
    ast_node_t* body = nd->t->t_type == START_TOKEN ? nd->start_node.body : nd->function_node.body;
    ASTVIS_HELPERS_search_term_node(body, &f, &t);
    if (f && t == 2) {
        ASTVIS_INFO(
            ctx, &nd->t->finfo,
            "Function '%s' is an entry point. Use 'exit' instead of 'return'.",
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
