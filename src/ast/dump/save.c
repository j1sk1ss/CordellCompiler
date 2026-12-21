#include <ast/dump.h>

static const char* _name_tkn_type(token_type_t t) {
    switch (t) {
        case CUSTOM_VARIABLE_TOKEN:       return "CUSTOM_VARIABLE_TOKEN";
        case CUSTOM_TYPE_TOKEN:           return "CUSTOM_TYPE_TOKEN";
        case GENERIC_TYPE_TOKEN:          return "GENERIC_TYPE_TOKEN";   
        case GENERIC_VARIABLE_TOKEN:      return "GENERIC_VARIABLE_TOKEN";
        case SIZEOF_TOKEN:                return "SIZEOF_TOKEN";
        case PLACE_TOKEN:                 return "PLACE_TOKEN";
        case INDEXATION_TOKEN:            return "INDEXATION_TOKEN";
        case CALLING_TOKEN:               return "CALLING_TOKEN";
        case SIGNATURE_TOKEN:             return "SIGNATURE_TOKEN";
        case UNKNOWN_FLOAT_NUMERIC_TOKEN: return "UNKNOWN_FLOAT_NUMERIC_TOKEN";
        case UNKNOWN_CHAR_TOKEN:          return "UNKNOWN_CHAR_TOKEN";
        case UNKNOWN_BRACKET_VALUE:       return "UNKNOWN_BRACKET_VALUE";
        case UNKNOWN_STRING_TOKEN:        return "UNKNOWN_STRING_TOKEN";
        case UNKNOWN_NUMERIC_TOKEN:       return "UNKNOWN_NUMERIC_TOKEN";
        case UNKNOWN_I8NUMERIC_TOKEN:     return "UNKNOWN_I8NUMERIC_TOKEN";
        case UNKNOWN_I16NUMERIC_TOKEN:    return "UNKNOWN_I16NUMERIC_TOKEN";
        case UNKNOWN_I32NUMERIC_TOKEN:    return "UNKNOWN_I32NUMERIC_TOKEN";
        case UNKNOWN_I64NUMERIC_TOKEN:    return "UNKNOWN_I64NUMERIC_TOKEN";
        case UNKNOWN_U8NUMERIC_TOKEN:     return "UNKNOWN_U8NUMERIC_TOKEN";
        case UNKNOWN_U16NUMERIC_TOKEN:    return "UNKNOWN_U16NUMERIC_TOKEN";
        case UNKNOWN_U32NUMERIC_TOKEN:    return "UNKNOWN_U32NUMERIC_TOKEN";
        case UNKNOWN_U64NUMERIC_TOKEN:    return "UNKNOWN_U64NUMERIC_TOKEN";
        case DREF_TYPE_TOKEN:             return "DREF_TYPE_TOKEN";
        case REF_TYPE_TOKEN:              return "REF_TYPE_TOKEN";
        case NEGATIVE_TOKEN:              return "NEGATIVE_TOKEN";
        case NOT_TOKEN:                   return "NOT_TOKEN";
        case VAR_ARGUMENTS_TOKEN:         return "VAR_ARGUMENTS_TOKEN";
        case I0_TYPE_TOKEN:               return "I0_TYPE_TOKEN";
        case F64_TYPE_TOKEN:              return "F64_TYPE_TOKEN";
        case F32_TYPE_TOKEN:              return "F32_TYPE_TOKEN";
        case I64_TYPE_TOKEN:              return "I64_TYPE_TOKEN";
        case I32_TYPE_TOKEN:              return "I32_TYPE_TOKEN";
        case I16_TYPE_TOKEN:              return "I16_TYPE_TOKEN";
        case I8_TYPE_TOKEN:               return "I8_TYPE_TOKEN";
        case U64_TYPE_TOKEN:              return "U64_TYPE_TOKEN";
        case U32_TYPE_TOKEN:              return "U32_TYPE_TOKEN";
        case U16_TYPE_TOKEN:              return "U16_TYPE_TOKEN";
        case U8_TYPE_TOKEN:               return "U8_TYPE_TOKEN";
        case ARRAY_TYPE_TOKEN:            return "ARRAY_TYPE_TOKEN";
        case CONVERT_TOKEN:               return "CONVERT_TOKEN";
        // case IMPORT_TOKEN:                return "IMPORT_TOKEN";
        // case IMPORT_SELECT_TOKEN:         return "IMPORT_SELECT_TOKEN";
        case EXTERN_TOKEN:                return "EXTERN_TOKEN";
        case START_TOKEN:                 return "START_TOKEN";
        case RETURN_TOKEN:                return "RETURN_TOKEN";
        case EXIT_TOKEN:                  return "EXIT_TOKEN";
        case RETURN_TYPE_TOKEN:           return "RETURN_TYPE_TOKEN";
        case SCOPE_TOKEN:                 return "SCOPE_TOKEN";
        case ASM_TOKEN:                   return "ASM_TOKEN";
        case SYSCALL_TOKEN:               return "SYSCALL_TOKEN";
        case EXFUNC_TOKEN:                return "EXFUNC_TOKEN";
        case FUNC_PROT_TOKEN:             return "FUNC_PROT_TOKEN";
        case FUNC_TOKEN:                  return "FUNC_TOKEN";
        case FUNC_NAME_TOKEN:             return "FUNC_NAME_TOKEN";
        case ADDR_CALL_TOKEN:             return "ADDR_CALL_TOKEN";
        case CALL_ADDR_TOKEN:             return "CALL_ADDR_TOKEN";
        case SWITCH_TOKEN:                return "SWITCH_TOKEN";
        case CASE_TOKEN:                  return "CASE_TOKEN";
        case DEFAULT_TOKEN:               return "DEFAULT_TOKEN";
        case WHILE_TOKEN:                 return "WHILE_TOKEN";
        case LOOP_TOKEN:                  return "LOOP_TOKEN";
        case BREAK_TOKEN:                 return "BREAK_TOKEN";
        case IF_TOKEN:                    return "IF_TOKEN";
        case ELSE_TOKEN:                  return "ELSE_TOKEN";
        case PLUS_TOKEN:                  return "PLUS_TOKEN";
        case MINUS_TOKEN:                 return "MINUS_TOKEN";
        case MULTIPLY_TOKEN:              return "MULTIPLY_TOKEN";
        case DIVIDE_TOKEN:                return "DIVIDE_TOKEN";
        case MODULO_TOKEN:                return "MODULO_TOKEN";
        case ADDASSIGN_TOKEN:             return "ADDASSIGN_TOKEN";
        case SUBASSIGN_TOKEN:             return "SUBASSIGN_TOKEN";
        case MULASSIGN_TOKEN:             return "MULASSIGN_TOKEN";
        case DIVASSIGN_TOKEN:             return "DIVASSIGN_TOKEN";
        case MODULOASSIGN_TOKEN:          return "MODULOASSIGN_TOKEN";
        case BITANDASSIGN_TOKEN:          return "BITANDASSIGN_TOKEN";
        case BITORASSIGN_TOKEN:           return "BITORASSIGN_TOKEN";
        case BITXORASSIGN_TOKEN:          return "BITXORASSIGN_TOKEN";
        case ASSIGN_TOKEN:                return "ASSIGN_TOKEN";
        case INITIALIZER_TOKEN:           return "INITIALIZER_TOKEN";
        case COMPARE_TOKEN:               return "COMPARE_TOKEN";
        case NCOMPARE_TOKEN:              return "NCOMPARE_TOKEN";
        case LOWER_TOKEN:                 return "LOWER_TOKEN";
        case LOWEREQ_TOKEN:               return "LOWEREQ_TOKEN";
        case LARGER_TOKEN:                return "LARGER_TOKEN";
        case LARGEREQ_TOKEN:              return "LARGEREQ_TOKEN";
        case BITMOVE_LEFT_TOKEN:          return "BITMOVE_LEFT_TOKEN";
        case BITMOVE_RIGHT_TOKEN:         return "BITMOVE_RIGHT_TOKEN";
        case BITAND_TOKEN:                return "BITAND_TOKEN";
        case BITOR_TOKEN:                 return "BITOR_TOKEN";
        case RTAKE_BIT_TOKEN:             return "RTAKE_BIT_TOKEN";
        case BITXOR_TOKEN:                return "BITXOR_TOKEN";
        case AND_TOKEN:                   return "AND_TOKEN";
        case OR_TOKEN:                    return "OR_TOKEN";
        case VARIABLE_TOKEN:              return "VARIABLE_TOKEN";
        case F64_VARIABLE_TOKEN:          return "F64_VARIABLE_TOKEN";
        case F32_VARIABLE_TOKEN:          return "F32_VARIABLE_TOKEN";
        case I64_VARIABLE_TOKEN:          return "I64_VARIABLE_TOKEN";
        case I32_VARIABLE_TOKEN:          return "I32_VARIABLE_TOKEN";
        case I16_VARIABLE_TOKEN:          return "I16_VARIABLE_TOKEN";
        case I8_VARIABLE_TOKEN:           return "I8_VARIABLE_TOKEN";
        case I0_VARIABLE_TOKEN:           return "I0_VARIABLE_TOKEN";
        case U64_VARIABLE_TOKEN:          return "U64_VARIABLE_TOKEN";
        case U32_VARIABLE_TOKEN:          return "U32_VARIABLE_TOKEN";
        case U16_VARIABLE_TOKEN:          return "U16_VARIABLE_TOKEN";
        case U8_VARIABLE_TOKEN:           return "U8_VARIABLE_TOKEN";
        case ARR_VARIABLE_TOKEN:          return "ARR_VARIABLE_TOKEN";
        case STRING_VALUE_TOKEN:          return "STRING_VALUE_TOKEN";
        case CHAR_VALUE_TOKEN:            return "CHAR_VALUE_TOKEN";
        case BREAKPOINT_TOKEN:            return "BREAKPOINT_TOKEN";
        default: return "";
    }
}

const char* DUMP_format_token_type(token_type_t t) {
    const char* base;
    switch (t) {
        case I0_TYPE_TOKEN:    base = "i0";  break;
        case I8_TYPE_TOKEN:    base = "i8";  break;
        case CUSTOM_TYPE_TOKEN:
        case U8_TYPE_TOKEN:    base = "u8";  break;
        case I16_TYPE_TOKEN:   base = "i16"; break;
        case U16_TYPE_TOKEN:   base = "u16"; break;
        case I32_TYPE_TOKEN:   base = "i32"; break;
        case U32_TYPE_TOKEN:   base = "u32"; break;
        case F32_TYPE_TOKEN:   base = "f32"; break;
        case I64_TYPE_TOKEN:   base = "i64"; break;
        case U64_TYPE_TOKEN:   base = "u64"; break;
        case F64_TYPE_TOKEN:   base = "f64"; break;
        case ARRAY_TYPE_TOKEN: base = "arr"; break;
        case SIGNATURE_TOKEN:  base = "fn";  break;
        default:               base = "";    break;
    }
    
    return base;
}

const char* DUMP_format_token(token_t* t) {
    if (!t) return "";

    const char* base = DUMP_format_token_type(t->t_type);
    if (!base[0]) return "";
    int depth = t->flags.ptr;
    if (!depth) return base;

    static char buf[64] = { 0 };
    size_t base_len = strlen(base);
    if (base_len + depth >= sizeof(buf)) {
        depth = (int)(sizeof(buf) - base_len - 1);
    }

    strcpy(buf, base);
    memset(buf + base_len, '*', depth);
    buf[base_len + depth] = 0;

    return buf;
}

static int _print_ast_node(FILE* output, ast_node_t* nd, int depth);

static int _print_ast_child(ast_node_t* child, FILE* output, int depth) {
    return _print_ast_node(output, child, depth);
}

static int _print_ast_node(FILE* output, ast_node_t* nd, int depth) {
    if (!nd) return 0;
    for (int i = 0; i < depth; i++) fprintf(output, "   ");
    if (nd->t) {
        switch (nd->t->t_type) {
            case SCOPE_TOKEN:           fprintf(output, "{ scope, id=%li }\n", nd->sinfo.s_id); break;
            case LAMBDA_FUNCTION_TOKEN: fprintf(output, "[lambda]\n");                          break;
            case CALLING_TOKEN:         fprintf(output, "[()]\n");                              break;
            case INDEXATION_TOKEN:      fprintf(output, "[[]]\n");                              break;
            case MEMBER_ACCESS_TOKEN:   fprintf(output, "[., type=%li]\n", nd->sinfo.t_id);     break;
            default: {
                fprintf(output,
                    "[%s] (%s,%sv_id=%li, t_id=%li, s_id=%li%s%s%s%s)\n",
                    nd->t->body->body, _name_tkn_type(nd->t->t_type), 
                    nd->t->flags.ptr  ? " ptr, " : " ",
                    nd->sinfo.v_id, nd->sinfo.t_id, nd->sinfo.s_id,
                    nd->t->flags.ro   ? ", ro"   : "",
                    nd->t->flags.ext  ? ", ext"  : "",
                    nd->t->flags.glob ? ", glob" : "",
                    nd->t->flags.vla  ? ", vla"  : ""
                );
                break;
            }
        }
    }
    
    AST_visit_node(nd, _print_ast_child, output, depth + 1);
    return 1;
}

int DUMP_format_astctx(ast_ctx_t* ctx, FILE* output) {
    _print_ast_node(output, ctx->r, 0);
    return 1;
}
