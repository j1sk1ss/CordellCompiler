#include <hir/hirgens/hirgens.h>

static inline symbol_id_t _member_owner_id(ast_node_t* node) {
    ast_node_t* owner = node && node->t && node->t->t_type == MEMBER_ACCESS_TOKEN ? node->member_access_node.owner : NULL;
    return owner ? owner->sinfo.t_id : NO_SYMBOL_ID;
}

static inline string_t* _member_name(ast_node_t* node) {
    ast_node_t* name = node && node->t && node->t->t_type == MEMBER_ACCESS_TOKEN ? node->member_access_node.member : NULL;
    return name && name->t ? name->t->body : NULL;
}

hir_subject_t* HIR_reference_subject(hir_subject_t* src, sym_table_t* smt, int increment) {
    /* We need to dereference the type of an element, 
       if this is an array type. */
    hir_subject_type_t src_type = src->t;
    int src_ptr                 = src->ptr;

    if (HIR_is_arrtype(src_type)) {
        array_info_t ai;
        if (ARTB_get_info(src->storage.var.v_id, &ai, &smt->a)) {
            symbol_id_t elem_tid = TPTB_resolve_array_type(ai.elements_info.el_tid, NULL, &smt->t);
            type_info_t elem_ti;
            src_ptr = TPTB_get_info_id(elem_tid, &elem_ti, &smt->t) ? elem_ti.ptr : ai.elements_info.el_flags.ptr;
            token_t tmp = { .t_type = TPTB_get_token_type_id(elem_tid, &smt->t) };
            src_type = HIR_get_tmptype_tkn(&tmp, 0);
        }
    }
    else if (src_type == HIR_STRING) {
        src_type = HIR_GLBVARI8;
        src_ptr  = 1;
    }

    /* If the source variable was a custom typed variable, we mst
       preserve its type thru reference operation */
    symbol_id_t ref_id = VRTB_ADD_TMP_PF_PTR(src_type, src, src, smt, increment ? MAX(src_ptr + 1, 0) : src_ptr);
    variable_info_t src_info;
    if (
        HIR_is_vartype(src->t)                                      &&
        VRTB_get_info_id(src->storage.var.v_id, &src_info, &smt->v) &&
        src_info.t_id != NO_SYMBOL_ID
    ) VRTB_update_type(ref_id, FIELD_NO_CHANGE, src_info.t_id, &smt->v);

    hir_subject_t* ref = HIR_SUBJ_TMPVAR(src_type, ref_id);
    if (increment) ref->ptr = MAX(src_ptr + 1, 0);
    else           ref->ptr = src_ptr;
    return ref;
}

hir_subject_t* HIR_generate_ref(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* operand = node->unary_node.operand;
    if (
        operand && operand->t &&
        operand->t->t_type == MEMBER_ACCESS_TOKEN
    ) {
        type_info_t ti = { 0 };
        hir_subject_t* head = HIR_point_to_field(operand, ctx, &ti, smt);
        array_info_t ai;
        variable_info_t vi;
        if (
            ti.t == TYPE_ARRAY &&
            HIR_find_member_variable(&ti, _member_owner_id(operand), _member_name(operand), &vi, smt) &&
            ARTB_get_info(vi.v_id, &ai, &smt->a)
        ) return HIR_load_array_field_head(head, &ai, ctx, smt);
        return head;
    }

    if (
        operand && operand->t &&
        operand->t->t_type == INDEXATION_TOKEN
    ) return HIR_generate_ref_indexation(operand, ctx, smt);
    hir_subject_t* src = HIR_generate_elem(operand, ctx, smt);
    hir_subject_t* ref = HIR_reference_subject(src, smt, 1);
    HIR_BLOCK2(ctx, HIR_REF, ref, src);
    return ref;
}
