#include <csa/ast/visitors/checkers.h>

static int _is_self_init(ast_node_t* root, symbol_id_t self, ast_node_t** self_node);

static int _is_self_init_child(ast_node_t* child, symbol_id_t self, ast_node_t** self_node) {
    _is_self_init(child, self, self_node);
    return *self_node == NULL;
}

static int _is_self_init(ast_node_t* root, symbol_id_t self, ast_node_t** self_node) {
    if (!root || *self_node) return 0;
    if (
        root->t &&
        TKN_is_variable(root->t) &&
        root->sinfo.v_id == self
    ) {
        *self_node = root;
        return 1;
    }

    AST_visit_node(root, _is_self_init_child, self, self_node);
    return *self_node != NULL;
}

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t *self = nd->var_decl_node.name, *self_node = NULL;
    if (!self) return 1;
    if (_is_self_init(nd->var_decl_node.init, self->sinfo.v_id, &self_node) || self_node) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));
        trace_id_t trace_id = TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &nd->t->finfo,
            "%s: Found self initialization! The variable '%s' has been initialized with a "
            "value from itself. It will lead to UB! Consider to delete the variable.",
            ASTWLK_visitor(ctx)->name, self->t->body->body
        );
        if (self_node) TRACE_add_note(&trace, trace_id, &self_node->t->finfo, "The variable is used here");
        TRACE_print_and_free_trace(&trace);
        REBUILD_CODE_1TRG(nd, self_node);
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.self_init",
    .trg     = DECLARATION_NODE,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_SELF_INIT_get_visitor() {
    return &_visitor;
}
