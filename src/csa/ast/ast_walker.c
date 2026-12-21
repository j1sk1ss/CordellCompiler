#include <csa/ast/ast_walker.h>

/* Init the walker context.
   Params:
       - `ctx` - Walker context.
       - `actx` - AST context.
       - `smt` - Symtable.
       - `conf` - Analyzer output configuration.

   Returns 1 if succeeds */
int ASTWLK_init_ctx(ast_walker_t* ctx, ast_ctx_t* actx, sym_table_t* smt, csa_conf_t conf) {
    str_memset(ctx, 0, sizeof(ast_walker_t));
    ctx->actx      = actx;
    ctx->smt       = smt;
    ctx->config    = conf;
    ctx->attention = CONF_get_attention_level();
    return list_init(&ctx->visitors);
}

/* Attach a checker to the walker.
   Params:
       - `ctx` - Walker context.
       - `visitor` - Checker descriptor.

   Returns 1 if succeeds */
int ASTWLK_attach_visitor(ast_walker_t* ctx, ast_visitor_t* visitor) {
    if (!ctx || !visitor) return 0;
    if (!CSA_attention_enabled(ctx->attention, visitor->level)) return 1;
    return list_add(&ctx->visitors, visitor);
}

ast_visitor_t* ASTWLK_visitor(ast_walker_t* ctx) {
    return ctx ? ctx->current_visitor : NULL;
}

/* Get a node type based on the provided token type.
   Params:
       - `tkn` - Token type.

   Returns a node type */
static ast_node_type_t _get_ast_node_type(token_type_t tkn) {
    switch (tkn) {
        case CONVERT_TOKEN:        return CAST_NODE;
        case REF_TYPE_TOKEN:       return REF_NODE;
        case BREAK_TOKEN:          return BREAK_NODE;
        case DEFAULT_TOKEN:
        case CASE_TOKEN:           return CASE_NODE;
        case SWITCH_TOKEN:         return SWITCH_NODE;
        case RETURN_TOKEN:
        case EXIT_TOKEN:           return TERM_NODE;
        case IF_TOKEN:             return IF_NODE;
        case LOOP_TOKEN:           return LOOP_NODE;
        case WHILE_TOKEN:          return WHILE_NODE;
        case START_TOKEN:          return START_NODE;
        case CALLING_TOKEN:
        case ADDR_CALL_TOKEN:      return CALL_NODE;
        case FUNC_TOKEN:           return FUNCTION_NODE;
        case CONTAINER_TOKEN:      return CONTAINER_NODE;
        case MEMBER_ACCESS_TOKEN:  return MEMBER_NODE;
        case INDEXATION_TOKEN:     return INDEX_NODE;
        case ARR_VARIABLE_TOKEN:   return DEF_ARRAY_NODE;
        case CUSTOM_VARIABLE_TOKEN:
        case GENERIC_VARIABLE_TOKEN:
        case CHAR_VALUE_TOKEN:
        case STRING_VALUE_TOKEN:
        case I0_VARIABLE_TOKEN:
        case I8_VARIABLE_TOKEN:
        case U8_VARIABLE_TOKEN:
        case I16_VARIABLE_TOKEN:
        case U16_VARIABLE_TOKEN:
        case I32_VARIABLE_TOKEN:
        case U32_VARIABLE_TOKEN:
        case F32_VARIABLE_TOKEN:
        case I64_VARIABLE_TOKEN:
        case U64_VARIABLE_TOKEN:
        case F64_VARIABLE_TOKEN:   return VARIABLE_NODE;
        case I0_TYPE_TOKEN:
        case CUSTOM_TYPE_TOKEN:
        case GENERIC_TYPE_TOKEN:
        case F64_TYPE_TOKEN:
        case F32_TYPE_TOKEN:
        case I64_TYPE_TOKEN:
        case I32_TYPE_TOKEN:
        case I16_TYPE_TOKEN:
        case I8_TYPE_TOKEN:
        case U64_TYPE_TOKEN:
        case U32_TYPE_TOKEN:
        case U16_TYPE_TOKEN:
        case U8_TYPE_TOKEN:
        case SIGNATURE_TOKEN:
        case ARRAY_TYPE_TOKEN:     return DECLARATION_NODE;
        case ASSIGN_TOKEN:
        case ADDASSIGN_TOKEN:
        case SUBASSIGN_TOKEN:
        case MULASSIGN_TOKEN:
        case DIVASSIGN_TOKEN:
        case BITORASSIGN_TOKEN:
        case MODULOASSIGN_TOKEN:
        case BITANDASSIGN_TOKEN:
        case BITXORASSIGN_TOKEN:   return ASSIGN_NODE;
        case OR_TOKEN:
        case AND_TOKEN:
        case PLUS_TOKEN:
        case BITOR_TOKEN:
        case LOWER_TOKEN:
        case MINUS_TOKEN:
        case LARGER_TOKEN:
        case DIVIDE_TOKEN:
        case MODULO_TOKEN:
        case BITAND_TOKEN:
        case BITXOR_TOKEN:
        case LOWEREQ_TOKEN:
        case COMPARE_TOKEN:
        case MULTIPLY_TOKEN:
        case NCOMPARE_TOKEN:
        case LARGEREQ_TOKEN:
        case RTAKE_BIT_TOKEN:
        case BITMOVE_LEFT_TOKEN:
        case BITMOVE_RIGHT_TOKEN:  return EXPRESSION_NODE;
        default: break;
    }

    return UNKNOWN_NODE;
}

/* Update the walker flag.
   Params:
       - `nd` - Current node under consideration.
       - `f` - Flags to update.
       - `s` - Flags value.

   Returns 1 if succeeds */
static int _update_flags(ast_node_t* nd, walker_flags_t* f, int s) {
    if (nd->t) switch (_get_ast_node_type(nd->t->t_type)) {
        case IF_NODE:       f->in_if = MAX(f->in_if + s, 0);         break;
        case LOOP_NODE:     f->in_loop = MAX(f->in_loop + s, 0);     break;
        case WHILE_NODE:    f->in_while = MAX(f->in_while + s, 0);   break;
        case FUNCTION_NODE: f->in_func = MAX(f->in_func + s, 0);     break;
        case START_NODE:    f->in_start = MAX(f->in_start + s, 0);   break;
        case SWITCH_NODE:   f->in_switch = MAX(f->in_switch + s, 0); break;
        case CASE_NODE:     f->in_case = MAX(f->in_case + s, 0);     break;
        default: break;
    }

    return 1;
}

/* Dispatch the node to the attached checkers.
   Params:
       - `nd` - AST node.
       - `ctx` - Walker context.

   Returns -1 if a blocking checker fails, otherwise non-negative. */
static int _dispatch_node(ast_node_t* nd, ast_walker_t* ctx) {
    if (!nd->t) return 1;

    ast_node_type_t type = _get_ast_node_type(nd->t->t_type);
    foreach (ast_visitor_t* v, &ctx->visitors) {
        if (!(v->trg & type)) continue;

        ctx->current_visitor = v;
        if (!v->perform(nd, ctx) && v->level == ATTENTION_BLOCK_LEVEL) return -1;
    }

    return 1;
}

static int _walk_node(ast_node_t* nd, ast_walker_t* ctx);

static int _walk_child(ast_node_t* child, ast_node_t* parent, ast_walker_t* ctx) {
    child->p = parent;
    return _walk_node(child, ctx) != -1;
}

/* Perform a walk thru the AST. This is a DFS approach, that allows us
   to use a analytic symtables for the complex static analysis.
   Params:
       - `nd` - AST node.
       - `ctx` - Walker context.

   Returns 1 on success, otherwise 0 */
static int _walk_node(ast_node_t* nd, ast_walker_t* ctx) {
    if (!nd) return 0;

    /* Parent flags setup */
    _update_flags(nd, &ctx->flags, 1);
    if (!AST_visit_node(nd, _walk_child, nd, ctx)) return 0;

    /* Parent flags update */
    _update_flags(nd, &ctx->flags, -1);
    return _dispatch_node(nd, ctx);
}

int ASTWLK_walk(ast_walker_t* ctx) {
    if (!ctx || !ctx->actx) return 0;
    return _walk_node(ctx->actx->r, ctx);
}

int ASTWLK_unload_ctx(ast_walker_t* ctx) {
    list_free(&ctx->visitors);
    return 1;
}
