#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (nd->t->t_type == ARRAY_TYPE_TOKEN) return 1;
    if (ASTVIS_HELPERS_has_parent_token(nd, CONTAINER_TOKEN)) return 1;

    ast_node_t* larg = nd->c;
    if (!larg) return 1;
    if (nd->t->t_type == CUSTOM_TYPE_TOKEN) return 1;
    if (
        nd->p &&      /* If we have a parent     */
        nd->p->p &&   /* The parent has a parent */
        (
            nd->p->p->t->t_type == FUNC_TOKEN ||  /* And this isn't a function              */
                                                  /* Note: We don't fire a warning          */
                                                  /*       if this is a argument from       */
                                                  /*       function's body                  */
                                                  /* Note 2: The function has a structure,  */
                                                  /*         that a arg has a parent,       */
                                                  /*         and this parent has a function */
                                                  /*         as a parent                    */
            nd->p->t->t_type == START_TOKEN ||
            nd->p->p->t->t_type == FUNC_PROT_TOKEN
        )
    ) return 1;

    foreach (annotation_t* annot, &nd->annots) {
        if (annot->t == POPARG_ANNOTATION) return 1;
    }

    variable_info_t vi;
    if (
        VRTB_get_info_id(larg->sinfo.v_id, &vi, &ctx->smt->v) && 
        vi.vmi.reg != NO_SYMBOL_ID
    ) return 1;

    ast_node_t* rarg = larg->siblings.n;
    if (!rarg) {
        ASTVIS_WARNING(
            ctx, &larg->t->finfo,
            "Variable '%s' doesn't have any initial value! If it used elsewhere below without store operation, "
            "it will cause the UB. Consider to init this variable with '0'.",
            larg->t->body->body
        );
        REBUILD_CODE_0TRG(nd);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.not_init",
    .trg     = DECLARATION_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_NOT_INIT_get_visitor() {
    return &_visitor;
}
