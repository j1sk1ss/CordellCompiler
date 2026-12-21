#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* lbranch = nd->if_node.then_branch;
    if (!lbranch) return 1;
    ast_node_t* rbranch = nd->if_node.else_branch;
    if (!rbranch) return 1;
    
    if (AST_hash_node(lbranch) == AST_hash_node(rbranch)) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));
        trace_id_t trace_id = TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &lbranch->t->finfo,
            "%s: Possible branch duplication! Consider to refactor the logic and delete the copied branch.",
            ASTWLK_visitor(ctx)->name
        );
        TRACE_add_note(&trace, trace_id, &rbranch->t->finfo, "The similar branch is here");
        TRACE_print_and_free_trace(&trace);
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
