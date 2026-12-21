#include <csa/ast/visitors/common.h>

char* ASTVIS_HELPERS_fmt_tkn_op(token_type_t t) {
    switch (t) {
        case CUSTOM_TYPE_TOKEN:
        case I0_TYPE_TOKEN:
        case F64_TYPE_TOKEN: case I64_TYPE_TOKEN: case U64_TYPE_TOKEN:
        case F32_TYPE_TOKEN: case I32_TYPE_TOKEN: case U32_TYPE_TOKEN:
        case I16_TYPE_TOKEN: case U16_TYPE_TOKEN:
        case I8_TYPE_TOKEN:  case U8_TYPE_TOKEN:
        case ARRAY_TYPE_TOKEN:    return "declaration";

        case BITORASSIGN_TOKEN:   return "|=";
        case MODULOASSIGN_TOKEN:  return "%%=";
        case BITANDASSIGN_TOKEN:  return "&=";
        case BITXORASSIGN_TOKEN:  return "^=";

        case ASSIGN_TOKEN:        return "=";
        case ADDASSIGN_TOKEN:     return "+=";
        case SUBASSIGN_TOKEN:     return "-=";
        case MULASSIGN_TOKEN:     return "*=";
        case DIVASSIGN_TOKEN:     return "/=";

        case OR_TOKEN:            return "||";
        case AND_TOKEN:           return "&&";
        case PLUS_TOKEN:          return "+";
        case BITOR_TOKEN:         return "|";
        case RTAKE_BIT_TOKEN:     return "|~";
        case LOWER_TOKEN:         return "<";
        case MINUS_TOKEN:         return "-";
        case LARGER_TOKEN:        return ">";
        case DIVIDE_TOKEN:        return "/";
        case MODULO_TOKEN:        return "%%";
        case BITAND_TOKEN:        return "&";
        case BITXOR_TOKEN:        return "^";
        case LOWEREQ_TOKEN:       return "<=";
        case COMPARE_TOKEN:       return "==";
        case MULTIPLY_TOKEN:      return "*";
        case NCOMPARE_TOKEN:      return "!=";
        case LARGEREQ_TOKEN:      return ">=";
        case BITMOVE_LEFT_TOKEN:  return "<<";
        case BITMOVE_RIGHT_TOKEN: return ">>";
        default: break;
    }

    return "";
}

char* ASTVIS_HELPERS_fmt_type_size(type_size_t s) {
    switch (s) {
        case TYPE_FULL_SIZE:    return "max";
        case TYPE_HALF_SIZE:    return "max/2";
        case TYPE_QUARTER_SIZE: return "max/4";
        default:                return "max/8";
    }
}

token_t* ASTVIS_HELPERS_get_base_type_token(ast_node_t* nd, int* ptr) {
    switch (nd->t->t_type) {
        case REF_TYPE_TOKEN: if (ptr) *ptr = TYPE_FULL_SIZE; 
                             __attribute__((fallthrough));
        case NOT_TOKEN:
        case NEGATIVE_TOKEN:
        case DREF_TYPE_TOKEN: {
            ast_node_t* operand = nd->unary_node.operand;
            return operand && operand->t ? operand->t : nd->t;
        }
        case CONVERT_TOKEN: {
            ast_node_t* type = nd->conv_node.type;
            return type && type->t ? type->t : nd->t;
        }
        default: break;
    }

    return nd->t;
}

list_t* ASTVIS_HELPERS_call_args(ast_node_t* nd) {
    if (!nd || !nd->t || nd->t->t_type != CALLING_TOKEN) return NULL;
    ast_node_t* args = nd->call_node.args;
    return args ? &args->call_args_node.args : NULL;
}

ast_node_t* ASTVIS_HELPERS_call_callee(ast_node_t* nd) {
    if (!nd) return NULL;
    return nd->t && nd->t->t_type == CALLING_TOKEN ? nd->call_node.callee : nd;
}

int ASTVIS_HELPERS_has_parent_token(ast_node_t* nd, token_type_t t) {
    for (ast_node_t* p = nd ? nd->p : NULL; p; p = p->p) {
        if (p->t && p->t->t_type == t) return 1;
    }

    return 0;
}

type_size_t ASTVIS_HELPERS_get_token_bitness(token_t* tkn) {
    if (!TKN_is_numeric(tkn)) return TKN_variable_bitness(tkn, 1);
    else {
        long long val = tkn->body->to_llong(tkn->body);
        if (val <= UCHAR_MAX)      return TYPE_EIGHTH_SIZE;
        else if (val <= USHRT_MAX) return TYPE_QUARTER_SIZE;
        else if (val <= UINT_MAX)  return TYPE_HALF_SIZE;
        return TYPE_FULL_SIZE;
    }
}

token_t* ASTVIS_HELPERS_get_token_from_type_id(symbol_id_t t_id, typetab_ctx_t* tctx) {
    type_info_t ti;
    if (t_id == NO_SYMBOL_ID || !TPTB_get_info_id(t_id, &ti, tctx)) return NULL;

    static token_t tokens[32];
    static int index = 0;
    token_t* t = &tokens[index++ % 32];
    str_memset(t, 0, sizeof(token_t));
    switch (ti.t) {
        case TYPE_GENERICS:  t->t_type = ti.body.generic.token;   break;
        case TYPE_CUSTOM:    t->t_type = CUSTOM_TYPE_TOKEN;       break;
        case TYPE_METHOD:    t->t_type = FUNC_TOKEN;              break;
        case TYPE_ARRAY:     t->t_type = ARRAY_TYPE_TOKEN;        break;
        case TYPE_SIGNATURE: t->t_type = SIGNATURE_TOKEN;         break;
        case TYPE_PRIMITIVE: t->t_type = ti.body.primitive.token; break;
        default:             t->t_type = UNKNOWN_STRING_TOKEN;    break;
    }
    
    t->body      = ti.name;
    t->flags.ptr = ti.ptr;
    return t;
}

token_t* ASTVIS_HELPERS_get_token_from_ast(ast_node_t* n, int* ptr, sym_table_t* smt) {
    if (!n || !n->t) return NULL;
    if (n->t->t_type == CALLING_TOKEN) {
        ast_node_t* callee = n->call_node.callee;
        func_info_t fi;
        if (
            callee &&
            FNTB_get_info_id(callee->sinfo.v_id, &fi, &smt->f) &&
            fi.rtype
        ) return fi.rtype->t;

        return NULL;
    }

    if (
        n->sinfo.t_id != NO_SYMBOL_ID &&
        (
            n->t->t_type == MEMBER_ACCESS_TOKEN ||
            n->t->t_type == INDEXATION_TOKEN
        )
    ) return ASTVIS_HELPERS_get_token_from_type_id(n->sinfo.t_id, &smt->t);

    if (TKN_is_operand(n->t)) {
        int lptr = 0, rptr = 0;
        token_t* l = ASTVIS_HELPERS_get_token_from_ast(n->binary_node.left, &lptr, smt);
        token_t* r = ASTVIS_HELPERS_get_token_from_ast(n->binary_node.right, &rptr, smt);

        if (!l && !r) return NULL;
        else if (!l) return r;
        else if (!r) return l;

        if (MAX(ASTVIS_HELPERS_get_token_bitness(l), (type_size_t)lptr) < MAX(ASTVIS_HELPERS_get_token_bitness(r), (type_size_t)rptr)) return r;
        return l;
    }

    return ASTVIS_HELPERS_get_base_type_token(n, ptr);
}

int ASTVIS_HELPERS_check_assign_types(char* msg, ast_node_t* l, ast_node_t* r, ast_walker_t* ctx) {
    if (
        !l || !r || 
        l->t->t_type == VAR_ARGUMENTS_TOKEN || r->t->t_type == VAR_ARGUMENTS_TOKEN
    ) return 1;

    int ltptr = 0, rtptr = 0;
    token_t* lt = ASTVIS_HELPERS_get_token_from_ast(l, &ltptr, ctx->smt);
    token_t* rt = ASTVIS_HELPERS_get_token_from_ast(r, &rtptr, ctx->smt);
    if (!lt || !rt || !lt->body || !rt->body) return 1;

    type_size_t lb = l->t->t_type == DREF_TYPE_TOKEN ? TKN_variable_bitness(lt, 0) : ASTVIS_HELPERS_get_token_bitness(lt);
    type_size_t rb = r->t->t_type == DREF_TYPE_TOKEN ? TKN_variable_bitness(rt, 0) : ASTVIS_HELPERS_get_token_bitness(rt);
    if (MAX(lb, (type_size_t)ltptr) < MAX(rb, (type_size_t)rtptr)) {
        if (TKN_is_numeric(rt)) {
            ASTVIS_WARNING(
                ctx, &rt->finfo,
                "%s: cannot assign '%s' (bitness '%s') to '%s' (bitness '%s').",
                msg, rt->body->body, ASTVIS_HELPERS_fmt_type_size(rb),
                RST_restore_type(lt), ASTVIS_HELPERS_fmt_type_size(lb)
            );
        }
        else {
            ASTVIS_WARNING(
                ctx, &rt->finfo,
                "%s: cannot assign '%s' to '%s' (bitness '%s').",
                msg, rt->body->body, RST_restore_type(lt), ASTVIS_HELPERS_fmt_type_size(MAX(rb, (type_size_t)rtptr))
            );
        }

        return 0;
    }

    return 1;
}

static int _search_term_stmt(ast_node_t* nd, int cont, int* type);

static int _search_term_child(ast_node_t* child, int* type) {
    return _search_term_stmt(child, 0, type);
}

static int _search_term_stmt(ast_node_t* nd, int cont, int* type) {
    if (!nd || !nd->t) return cont;
    switch (nd->t->t_type) {
        case EXIT_TOKEN:   if (type) *type = 1; return 1;
        case RETURN_TOKEN: if (type) *type = 2; return 1;
        case IF_TOKEN: {
            int lret = _search_term_stmt(nd->if_node.then_branch, 0, type);
            int rret = nd->if_node.else_branch ? _search_term_stmt(nd->if_node.else_branch, 0, type) : cont;
            int result = cont;
            if (lret && rret) result = 1;
            return result;
        }
        case LOOP_TOKEN: {
            _search_term_stmt(nd->loop_node.body, 0, type);
            return cont;
        }
        case WHILE_TOKEN: {
            _search_term_stmt(nd->while_node.body, 0, type);
            return cont;
        }
        case SWITCH_TOKEN: {
            int caseret = 1;
            foreach (ast_node_t* ccase, &nd->switch_node.cases) {
                caseret = caseret && _search_term_stmt(ccase, 0, type);
            }

            return (cont || caseret) ? 1 : 0;
        }
        case CASE_TOKEN:
        case DEFAULT_TOKEN: return _search_term_stmt(nd->case_node.body, cont, type);
        case SCOPE_TOKEN: {
            int result = cont;
            list_iter_t it;
            list_iter_tinit(&nd->scope_node.body, &it);
            ast_node_t* stmt;
            while ((stmt = (ast_node_t*)list_iter_prev(&it))) result = _search_term_stmt(stmt, result, type);
            return result;
        }
        default: {
            AST_visit_node(nd, _search_term_child, type);
            return cont;
        }
    }
}

int ASTVIS_HELPERS_search_term_node(ast_node_t* nd, int* found, int* type) {
    if (!nd) return 0;
    int result = _search_term_stmt(nd, 0, type);
    if (found) *found = result;
    return 1;
}

static int _check_ret_child(ast_node_t* child, char* fname, token_t* rtype, ast_walker_t* ctx) {
    return ASTVIS_HELPERS_check_return_statement(fname, child, rtype, ctx);
}

int ASTVIS_HELPERS_check_return_statement(char* fname, ast_node_t* nd, token_t* rtype, ast_walker_t* ctx) {
    if (!nd || !nd->t) return 0;
    switch (nd->t->t_type) {
        case EXIT_TOKEN:
        case RETURN_TOKEN: {
            ast_node_t* value = nd->return_node.value;
            int ptr = 0;
            token_t* rval = ASTVIS_HELPERS_get_token_from_ast(value, &ptr, ctx->smt);
            if (!rval && rtype->t_type == I0_TYPE_TOKEN && !rtype->flags.ptr) return 1;
            if (rval && rtype->t_type == I0_TYPE_TOKEN && !rtype->flags.ptr) {
                ASTVIS_WARNING(
                    ctx, &rval->finfo,
                    "Function '%s' is declared as returning no value, but it returns one.",
                    fname
                );
                REBUILD_CODE_1TRG(nd, value);
                return 0;
            }

            if (!rval) return 1;
            if (MAX(ASTVIS_HELPERS_get_token_bitness(rval), (type_size_t)ptr) > ASTVIS_HELPERS_get_token_bitness(rtype)) {
                ASTVIS_WARNING(
                    ctx, &rval->finfo,
                    "Function '%s' returns a value that is not compatible with the declared type '%s'.",
                    fname, RST_restore_type(rtype)
                );
                REBUILD_CODE_1TRG(nd, value);
                return 0;
            }

            break;
        }
        default: {
            AST_visit_node(nd, _check_ret_child, fname, rtype, ctx);
            break;
        }
    }

    return 1;
}
