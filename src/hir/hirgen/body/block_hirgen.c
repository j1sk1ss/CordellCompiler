#include <hir/hirgens/hirgens.h>

/* Generation element handler. The main purpose is handling of the 'return' AST nodes.
Note: The 'return' AST node is a node that returns something. For instance:
        1. function call
        2. syscall
        3. operands
        4. store operations
        -> are the 'return' nodes.
Note 2: If the provided AST node doesn't return anything (for example a syscall without value saving),
        this function will return the 'NULL' value.
Note 3: Typically this is a 'slave' AST node.
Params:
    - `node` - Input AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns generated value from the AST node or the 'NULL' value. */
static hir_subject_t* _generation_handler(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt, int ret) {    
    hir_subject_t* res = NULL;
    switch (node->t->t_type) {
        case PLACE_TOKEN:                 res = HIR_generate_place(node, ctx, smt);              break;
        case CALLING_TOKEN:               res = HIR_generate_funccall(node, ctx, smt, 1);        break;
        case SIZEOF_TOKEN:                res = HIR_generate_sizeof(node, ctx, smt);             break;
        case SYSCALL_TOKEN:               res = HIR_generate_syscall(node, ctx, smt, 1);         break;
        case CONVERT_TOKEN:               res = HIR_generate_explconv(node, ctx, smt);           break;
        case NEGATIVE_TOKEN:              res = HIR_generate_unary(node, ctx, HIR_NEG, smt);     break;
        case NOT_TOKEN:                   res = HIR_generate_unary(node, ctx, HIR_NOT, smt);     break;
        case REF_TYPE_TOKEN:              res = HIR_generate_ref(node, ctx, smt);                break;
        case DREF_TYPE_TOKEN:             res = HIR_generate_dref(node, ctx, smt, NULL);         break;
        case INDEXATION_TOKEN:            res = HIR_generate_load_indexation(node, ctx, smt);    break;
        case MEMBER_ACCESS_TOKEN:         res = HIR_generate_load_member_access(node, ctx, smt); break;
        case LAMBDA_FUNCTION_TOKEN:       res = HIR_generate_lambda(node, ctx, smt, 1);          break;
        /* We skip assign nodes above given the next logic, 
           where we generate the special load sequence */
        case CALL_ADDR_TOKEN:
        case I0_VARIABLE_TOKEN:
        case I8_VARIABLE_TOKEN:  case U8_VARIABLE_TOKEN:
        case I16_VARIABLE_TOKEN: case U16_VARIABLE_TOKEN:
        case I32_VARIABLE_TOKEN: case U32_VARIABLE_TOKEN: case F32_VARIABLE_TOKEN:
        case I64_VARIABLE_TOKEN: case U64_VARIABLE_TOKEN: case F64_VARIABLE_TOKEN:
        case ARR_VARIABLE_TOKEN:
        case STRING_VALUE_TOKEN:
        case CUSTOM_VARIABLE_TOKEN:
        case UNKNOWN_NUMERIC_TOKEN:
        case GENERIC_VARIABLE_TOKEN:
        case UNKNOWN_I8NUMERIC_TOKEN: 
        case UNKNOWN_U8NUMERIC_TOKEN: 
        case UNKNOWN_I16NUMERIC_TOKEN:
        case UNKNOWN_I32NUMERIC_TOKEN:
        case UNKNOWN_I64NUMERIC_TOKEN:
        case UNKNOWN_U16NUMERIC_TOKEN:
        case UNKNOWN_U32NUMERIC_TOKEN:
        case UNKNOWN_U64NUMERIC_TOKEN:
        case UNKNOWN_FLOAT_NUMERIC_TOKEN: res = HIR_generate_load(node, ctx, smt);               break;
        default: break;
    }

    if (TKN_is_update_operator(node->t)) res = HIR_generate_update_block(node, ctx, smt, 1);
    else if (TKN_is_operand(node->t))    res = HIR_generate_operand(node, ctx, smt);

    if (!ret && res) {
        HIR_BLOCK1(ctx, HIR_VRUSE, res);
        return 1;
    }

    return res;
}

hir_subject_t* HIR_generate_elem(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    if (!node || !node->t) return NULL;
    return _generation_handler(node, ctx, smt, 1);
}

/* Select the generator depends on the provided node's type.
Note: Typically this is a 'master' AST node.
Params:
    - `node` - AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns 1 on success, otherwise 0. */
static int _navigation_handler(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    switch (node->t->t_type) {
        case IF_TOKEN:              return HIR_generate_if_block(node, ctx, smt);
        case ASM_TOKEN:             return HIR_generate_asmblock(node, ctx, smt);
        case FUNC_TOKEN:            return HIR_generate_function_block(node, NO_SYMBOL_ID, ctx, smt);
        case EXIT_TOKEN:            return HIR_generate_exit_block(node, ctx, smt);
        case DEFER_TOKEN:           return HIR_generate_defer_block(node, ctx, smt);
        case CALLING_TOKEN:         return HIR_generate_funccall(node, ctx, smt, 0) == NULL;
        case LOOP_TOKEN:            return HIR_generate_loop_block(node, ctx, smt);
        case BREAK_TOKEN:           return HIR_generate_break_block(node, ctx);
        case WHILE_TOKEN:           return HIR_generate_while_block(node, ctx, smt);
        case START_TOKEN:           return HIR_generate_start_block(node, ctx, smt);
        case SWITCH_TOKEN:          return HIR_generate_switch_block(node, ctx, smt);
        case RETURN_TOKEN:          return HIR_generate_return_block(node, ctx, smt);
        case EXTERN_TOKEN:          return HIR_generate_extern_block(node, ctx);
        case ASSIGN_TOKEN:          return HIR_generate_assignment_block(node, ctx, smt);
        case SYSCALL_TOKEN:         return HIR_generate_syscall(node, ctx, smt, 0) == NULL;
        case BREAKPOINT_TOKEN:      return HIR_generate_breakpoint_block(node, ctx);
        case LAMBDA_FUNCTION_TOKEN: return HIR_generate_lambda(node, ctx, smt, 0) == NULL;
        default: break;
    }

    if (
        TKN_is_builtin_type(node->t) ||
        node->t->t_type == CUSTOM_TYPE_TOKEN
    ) return HIR_generate_declaration_block(node, ctx, smt);
    if (TKN_is_update_operator(node->t)) return HIR_generate_update_block(node, ctx, smt, 0) == NULL;
    return _generation_handler(node, ctx, smt, 0) != NULL;
}

/* We need to save scopes from the AST.
Fot this purpose we create a scope command when we've met a scope AST node.
Note: If the provided AST node isn't a scope node, 
      this function wont create a scope HIR command.
Params:
    - `t` - AST node.
    - `ctx` - HIR context.
    - `op` - 'HIR_MKSCOPE' or 'HIR_ENDSCOPE' command. */
static inline void _insert_scope(ast_node_t* t, hir_ctx_t* ctx, hir_operation_t op) {
    if (t->t && t->t->t_type == SCOPE_TOKEN) HIR_BLOCK0(ctx, op);
}

static status_code_t _generate_block(list_t* body, hir_ctx_t* ctx, sym_table_t* smt) {
    if (!body || !body->h) return 0;
    ast_node_t* first = list_get_head(body);
    HIR_SET_CURRENT_POS(ctx, first);
    foreach (ast_node_t* t, body) {
        if (!t || !t->t) continue;
        if (TKN_is_block(t->t) && t->t->t_type != START_TOKEN) {
            _insert_scope(t, ctx, HIR_MKSCOPE);
            _generate_block(&t->scope_node.body, ctx, smt);
            _insert_scope(t, ctx, HIR_ENDSCOPE);
        }

        _navigation_handler(t, ctx, smt);
    }

    return 1;
}

status_code_t HIR_generate_block(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    if (!node) return 0;
    HIR_SET_CURRENT_POS(ctx, node);
    if (TKN_is_block(node->t) && (!node->t || node->t->t_type != START_TOKEN)) {
        _insert_scope(node, ctx, HIR_MKSCOPE);
        _generate_block(&node->scope_node.body, ctx, smt);
        _insert_scope(node, ctx, HIR_ENDSCOPE);
    }

    if (!node->t) return 1;
    return _navigation_handler(node, ctx, smt);
}
