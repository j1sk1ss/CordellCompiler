#include <hir/hirgens/hirgens.h>

hir_subject_t* HIR_generate_explconv(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    hir_subject_t* cnv = HIR_SUBJ_TMPVAR(
        HIR_get_tmptype_tkn(node->conv_node.type->t, 0), 
        VRTB_add_info(NULL, node->conv_node.type->t->t_type, NO_SYMBOL_ID, EMPTY_BASIC_FLAGS, &smt->v)
    );

    cnv->ptr = node->conv_node.type->t->flags.ptr;
    hir_operation_t op = HIR_get_convop(cnv->t);
    if (cnv->ptr > 0) op = HIR_TPTR;

    hir_subject_t* src = HIR_generate_elem(node->conv_node.value, ctx, smt);
    VRTB_PROMOTE_FLAGS(cnv->storage.var.v_id, src, src, smt, cnv->ptr);
    HIR_BLOCK2(ctx, op, cnv, src);
    return cnv;
}
