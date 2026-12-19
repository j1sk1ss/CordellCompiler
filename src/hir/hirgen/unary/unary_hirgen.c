#include <hir/hirgens/hirgens.h>

hir_subject_t* HIR_generate_unary(ast_node_t* node, hir_ctx_t* ctx, hir_operation_t op, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    hir_subject_t* src = HIR_generate_elem(node->unary_node.operand, ctx, smt);
    hir_subject_t* res = HIR_SUBJ_TMPVAR(src->t, VRTB_ADD_TMP_PF_PTR(src->t, src, src, smt, src->ptr));
    res->ptr = src->ptr;
    HIR_BLOCK2(ctx, op, res, src);
    return res;
}
