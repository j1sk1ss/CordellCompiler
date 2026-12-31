#include <hir/hirgens/hirgens.h>

hir_subject_t* HIR_generate_update_block(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt, int ret) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* left  = node->binary_node.left;
    ast_node_t* right = node->binary_node.right;

    hir_subject_t* dst = HIR_generate_elem(left, ctx, smt);
    hir_subject_t* upd = HIR_generate_elem(right, ctx, smt);

    hir_subject_t* res = HIR_SUBJ_TMPVAR(dst->t, VRTB_ADD_TMP_PF(dst->t, dst, upd, smt));
    res->ptr = MAX(dst->ptr, upd->ptr);
    upd = HIR_generate_implconv(ctx, res->ptr, res->t, upd, smt);
    
    switch (node->t->t_type) {
        case ADDASSIGN_TOKEN:    HIR_BLOCK3(ctx, HIR_iADD, res, dst, upd); break;
        case SUBASSIGN_TOKEN:    HIR_BLOCK3(ctx, HIR_iSUB, res, dst, upd); break;
        case MULASSIGN_TOKEN:    HIR_BLOCK3(ctx, HIR_iMUL, res, dst, upd); break;
        case DIVASSIGN_TOKEN:    HIR_BLOCK3(ctx, HIR_iDIV, res, dst, upd); break;
        case BITORASSIGN_TOKEN:  HIR_BLOCK3(ctx, HIR_bOR, res, dst, upd);  break;
        case MODULOASSIGN_TOKEN: HIR_BLOCK3(ctx, HIR_iMOD, res, dst, upd); break;
        case BITANDASSIGN_TOKEN: HIR_BLOCK3(ctx, HIR_bAND, res, dst, upd); break;
        case BITXORASSIGN_TOKEN: HIR_BLOCK3(ctx, HIR_bXOR, res, dst, upd); break;
        default: break;
    }
    
    HIR_generate_store_block(left, res, ctx, smt);
    return ret ? HIR_copy_subject(dst) : NULL;
}

/* Generate lazy-logic operators, which means it generates code to evalueate the lowest count of
commands as it even possible.
Params:
    - `op` - Operator node.
    - `r` - Right part of the expression.
    - `l` - Left part of the expression.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns the outproduct of the expression. */
static hir_subject_t* _generate_lazy_logic_operator(ast_node_t* op, ast_node_t* r, ast_node_t* l, hir_ctx_t* ctx, sym_table_t* smt) {
    hir_subject_t* res = HIR_SUBJ_STKVAR(VRTB_add_info(NULL, I64_TYPE_TOKEN, NO_SYMBOL_ID, EMPTY_BASIC_FLAGS, &smt->v), HIR_STKVARI64, 0);
    HIR_BLOCK1(ctx, HIR_VARDECL, res);
    hir_subject_t* lt1 = HIR_generate_elem(l, ctx, smt);
    if (!lt1) {
        HIRGEN_ERROR(ctx, "Operand: left part generation error!");
        HIR_unload_subject(res);
        return NULL;
    }

    hir_subject_t* true_lb  = HIR_SUBJ_LABEL();
    hir_subject_t* false_lb = HIR_SUBJ_LABEL();
    hir_subject_t* end_lb   = HIR_SUBJ_LABEL();
    HIR_BLOCK3(ctx, HIR_IFOP2, lt1, true_lb, false_lb);

    switch (op->t->t_type) {
        /* Lazy OR generation.
           If the first subject is 1, we can skip the evaluation of the second
           subject (the whole expression is 1 now). */
        case OR_TOKEN: {
            HIR_BLOCK1(ctx, HIR_MKLB, false_lb);
            hir_subject_t* lt2 = HIR_generate_elem(r, ctx, smt);
            if (!lt2) {
                HIRGEN_ERROR(ctx, "Operand: right part generation error!");
                HIR_unload_subject(res);
                return NULL;
            }

            lt2 = HIR_generate_implconv(ctx, res->ptr, res->t, lt2, smt);
            VRTB_PROMOTE_FLAGS(res->storage.var.v_id, lt1, lt2, smt, res->ptr);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), lt2);
            HIR_BLOCK1(ctx, HIR_JMP, end_lb);
            HIR_BLOCK1(ctx, HIR_MKLB, true_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), HIR_SUBJ_CONST(1));
            break;
        }
        /* Lazy AND generation.
           If the first subject is 0, we can skip the evaluation of the second
           subject (the whole expression is 0 now). */
        case AND_TOKEN: {
            HIR_BLOCK1(ctx, HIR_MKLB, true_lb);
            hir_subject_t* lt2 = HIR_generate_elem(r, ctx, smt);
            if (!lt2) {
                HIRGEN_ERROR(ctx, "Operand: right part generation error!");
                HIR_unload_subject(res);
                return NULL;
            }

            HIR_BLOCK1(ctx, HIR_VARDECL, res);
            lt2 = HIR_generate_implconv(ctx, res->ptr, res->t, lt2, smt);
            VRTB_PROMOTE_FLAGS(res->storage.var.v_id, lt1, lt2, smt, res->ptr);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), lt2);
            HIR_BLOCK1(ctx, HIR_JMP, end_lb);
            HIR_BLOCK1(ctx, HIR_MKLB, false_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), HIR_SUBJ_CONST(0));
            break;
        }
        default: break;
    }

    HIR_BLOCK1(ctx, HIR_JMP, end_lb);
    HIR_BLOCK1(ctx, HIR_MKLB, end_lb);
    return res;
}

/* Force generation of a classic logic operator without any optimizations.
Params:
    - `op` - Operator node.
    - `r` - Right part of the expression.
    - `l` - Left part of the expression.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns the outproduct of the expression. */
static hir_subject_t* _generate_logic_operator(ast_node_t* op, ast_node_t* r, ast_node_t* l, hir_ctx_t* ctx, sym_table_t* smt) {
    hir_subject_t* lt1 = HIR_generate_elem(l, ctx, smt);
    hir_subject_t* lt2 = HIR_generate_elem(r, ctx, smt);
    if (!lt1 || !lt2) {
        HIRGEN_ERROR(ctx, "Operand: argument generation error!");
        HIR_unload_subject(lt1);
        HIR_unload_subject(lt2);
        return NULL;
    }

    hir_subject_t* res = HIR_SUBJ_TMPVAR(HIR_promote_types(lt1->t, lt2->t), VRTB_ADD_TMP_PF(HIR_promote_types(lt1->t, lt2->t), lt1, lt2, smt));
    res->ptr = MAX(lt1->ptr, lt2->ptr);
    
    lt2 = HIR_generate_implconv(ctx, res->ptr, res->t, lt2, smt);

    hir_subject_t* true_lb  = HIR_SUBJ_LABEL();
    hir_subject_t* false_lb = HIR_SUBJ_LABEL();
    hir_subject_t* end_lb   = HIR_SUBJ_LABEL();
    HIR_BLOCK3(ctx, HIR_IFOP2, lt1, true_lb, false_lb);

    switch (op->t->t_type) {
        case OR_TOKEN: {
            HIR_BLOCK1(ctx, HIR_MKLB, false_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), lt2);
            HIR_BLOCK1(ctx, HIR_JMP, end_lb);
            HIR_BLOCK1(ctx, HIR_MKLB, true_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), HIR_SUBJ_CONST(1));
            break;
        }
        case AND_TOKEN: {
            HIR_BLOCK1(ctx, HIR_MKLB, true_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), lt2);
            HIR_BLOCK1(ctx, HIR_JMP, end_lb);
            HIR_BLOCK1(ctx, HIR_MKLB, false_lb);
            HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(res), HIR_SUBJ_CONST(0));
            break;
        }
        default: break;
    }

    HIR_BLOCK1(ctx, HIR_JMP, end_lb);
    HIR_BLOCK1(ctx, HIR_MKLB, end_lb);
    return res;
}

hir_subject_t* HIR_generate_operand(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* op     = node;
    ast_node_t* left   = node->binary_node.left;
    ast_node_t* right  = node->binary_node.right;
    hir_subject_t* res = NULL;

    switch (op->t->t_type) {
        case OR_TOKEN:
        case AND_TOKEN: {
            HAS_ANNOTATION(NOTLAZY_ANNOTATION, op, { return _generate_logic_operator(op, right, left, ctx, smt); });
            return _generate_lazy_logic_operator(op, right, left, ctx, smt);
        }
        default: {
            hir_subject_t* lt1 = HIR_generate_elem(left, ctx, smt);
            hir_subject_t* lt2 = HIR_generate_elem(right, ctx, smt);
            if (!lt1 || !lt2) {
                HIRGEN_ERROR(ctx, "Operand: argument generation error!");
                HIR_unload_subject(lt1);
                HIR_unload_subject(lt2);
                return NULL;
            }

            hir_subject_type_t res_type = op->t->t_type != RTAKE_BIT_TOKEN ? HIR_promote_types(lt1->t, lt2->t) : lt2->t;
            lt1 = HIR_generate_implconv(ctx, MAX(lt1->ptr, lt2->ptr), res_type, lt1, smt);
            lt2 = HIR_generate_implconv(ctx, MAX(lt1->ptr, lt2->ptr), res_type, lt2, smt);
            if (TKN_is_cmp_op(op->t->t_type) && HIR_is_float(res_type)) res_type = HIR_TMPVARU64;

            res = HIR_SUBJ_TMPVAR(res_type, VRTB_ADD_TMP_PF(res_type, lt1, lt2, smt));
            res->ptr = MAX(lt1->ptr, lt2->ptr);
            
            switch (op->t->t_type) {
                case PLUS_TOKEN:          HIR_BLOCK3(ctx, HIR_iADD, res, lt1, lt2);  break;
                case BITOR_TOKEN:         HIR_BLOCK3(ctx, HIR_bOR, res, lt1, lt2);   break;
                case MINUS_TOKEN:         HIR_BLOCK3(ctx, HIR_iSUB, res, lt1, lt2);  break;
                case BITAND_TOKEN:        HIR_BLOCK3(ctx, HIR_bAND, res, lt1, lt2);  break;
                case BITXOR_TOKEN:        HIR_BLOCK3(ctx, HIR_bXOR, res, lt1, lt2);  break;
                case DIVIDE_TOKEN:        HIR_BLOCK3(ctx, HIR_iDIV, res, lt1, lt2);  break;
                case MODULO_TOKEN:        HIR_BLOCK3(ctx, HIR_iMOD, res, lt1, lt2);  break;
                case MULTIPLY_TOKEN:      HIR_BLOCK3(ctx, HIR_iMUL, res, lt1, lt2);  break;
                case BITMOVE_LEFT_TOKEN:  HIR_BLOCK3(ctx, HIR_iBLFT, res, lt1, lt2); break;
                case BITMOVE_RIGHT_TOKEN: HIR_BLOCK3(ctx, HIR_iBRHT, res, lt1, lt2); break;
                // logic operands
                case LOWER_TOKEN:         HIR_BLOCK3(ctx, HIR_iLWR, res, lt1, lt2);  break;
                case LARGER_TOKEN:        HIR_BLOCK3(ctx, HIR_iLRG, res, lt1, lt2);  break;
                case COMPARE_TOKEN:       HIR_BLOCK3(ctx, HIR_iCMP, res, lt1, lt2);  break;
                case LOWEREQ_TOKEN:       HIR_BLOCK3(ctx, HIR_iLRE, res, lt1, lt2);  break;
                case LARGEREQ_TOKEN:      HIR_BLOCK3(ctx, HIR_iLGE, res, lt1, lt2);  break;
                case NCOMPARE_TOKEN:      HIR_BLOCK3(ctx, HIR_iNMP, res, lt1, lt2);  break;
                CONDITIONAL_CASE((RTAKE_BIT_TOKEN), HIR_is_sign(res_type),
                    hir_subject_t *moved_cont = HIR_SUBJ_TMPVAR(res_type, VRTB_ADD_TMP_PF(res_type, lt1, lt2, smt)),
                                  *move       = HIR_SUBJ_TMPVAR(res_type, VRTB_ADD_TMP_PF(res_type, lt2, lt2, smt));
                    HIR_BLOCK3(
                        ctx, HIR_iSUB, move, 
                        HIR_generate_implconv(ctx, 0, res_type, HIR_SUBJ_CONST(HIR_get_type_size(res_type) * CONF_get_full_bytness()), smt), lt2
                    );
                    HIR_BLOCK3(ctx, HIR_iBLFT, moved_cont, lt1, move);
                    HIR_BLOCK3(ctx, HIR_iBRHT, res, moved_cont, move);
                )
                default: break;
            }

            break;
        }
    }

    return res;
}
