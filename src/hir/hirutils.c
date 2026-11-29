#include <hir/hirutils.h>

status_code_t HIR_try_get_value_from_subject(hir_subject_t* s, big_int_t* val, sym_table_t* smt) {
    if (HIR_is_vartype(s->t)) {
        variable_info_t vi;
        if (
            !VRTB_get_info_id(s->storage.var.v_id, &vi, &smt->v) || 
            vi.vdi.defined != DEFINED_VARIABLE
        ) return GENERAL_ERROR;
        *val = HIR_is_sign(s->t) ? (big_int_t)vi.vdi.definition : (big_int_t)(unsigned long)vi.vdi.definition;
    }
    else if (HIR_is_defined_type(s->t) == 2) *val = HIR_is_sign(s->t) ? (big_int_t)s->storage.cnst.value : (big_int_t)(unsigned long)s->storage.cnst.value;
    else                                     *val = (big_int_t)s->storage.num.value->to_ullong(s->storage.num.value, 10);
    return GENERAL_SUCCESS;
}
