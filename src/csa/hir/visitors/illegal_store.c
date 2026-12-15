#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (
        b->op != HIR_STORE &&
        b->op != HIR_LDREF &&
        b->op != HIR_GDREF
    ) return 1;

    int dst_ptr = b->op == HIR_LDREF ? b->farg->ptr - 1 : b->farg->ptr;
    int src_ptr = b->op == HIR_GDREF ? b->sarg->ptr - 1 : b->sarg->ptr;
    int 
        dst_size = dst_ptr ? CONF_get_full_bytness() : HIR_get_type_size(HIR_get_tmp_type(b->farg->t)),
        src_size = src_ptr ? CONF_get_full_bytness() : HIR_get_type_size(HIR_get_tmp_type(b->sarg->t));
    
    unsigned long long limits[] = { CHAR_MAX, UCHAR_MAX, SHRT_MAX, USHRT_MAX, INT_MAX, UINT_MAX, LONG_MAX, ULONG_MAX };
    int sizes[]                 = { 
        CONF_get_eight_bytness(), CONF_get_eight_bytness(), 
        CONF_get_quart_bytness(), CONF_get_quart_bytness(),
        CONF_get_half_bytness(),  CONF_get_half_bytness(),
        CONF_get_full_bytness(),  CONF_get_full_bytness() 
    };
    for (int i = 0; i < (int)(sizeof(limits) / sizeof(unsigned long long)); i++) {
        if (Z3_check_subject_lt_llong_at_block(ctx->z3, bb->pfunc, bb, b->sarg, limits[i]) == Z3A_YES) {
            src_size = sizes[i];
            break;
        }
    }
    
    if (dst_size < src_size) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

        char source_buffer[64] = { 0 }, destination_buffer[64] = { 0 };
        char
            *source      = HIRVIS_HELPERS_format_subject_name(b->farg, ctx->smt, ctx->dctx, source_buffer, sizeof(source_buffer)),
            *destination = HIRVIS_HELPERS_format_subject_name(b->sarg, ctx->smt, ctx->dctx, destination_buffer, sizeof(destination_buffer));

        TRACE_create_root(
            &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,  
            "%s: Storing into variable '%s' truncates the value of %s.", HIRWLK_visitor(ctx)->name,
            source, destination
        );

        TRACE_print_and_free_trace(&trace);
    }

    z3_result_t is_null = Z3_check_subject_lt_llong_at_block(ctx->z3, bb->pfunc, bb, b->farg, 0);
    variable_info_t dest;
    if (
        HIR_is_vartype(b->farg->t)                                       &&
        VRTB_get_info_id(b->farg->storage.var.v_id, &dest, &ctx->smt->v) &&
        dest.csa.not_null                                                &&
        (is_null == Z3A_YES || is_null == Z3A_MAYBE)
    ) {
        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

        char source_buffer[64] = { 0 };
        char* source = HIRVIS_HELPERS_format_subject_name(b->farg, ctx->smt, ctx->dctx, source_buffer, sizeof(source_buffer));

        TRACE_create_root(
            &trace, is_null == Z3A_MAYBE ? TRACE_SEVERITY_WARNING : TRACE_SEVERITY_ERROR, &ctx->curr_location,  
            "%s: The @[not_null] variable '%s' %s be assigned a NULL value.", HIRWLK_visitor(ctx)->name,
            source, is_null == Z3A_MAYBE ? "can" : "will"
        );

        TRACE_print_and_free_trace(&trace);
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.illegal_store",
    .trg     = STMT_INST | LDREF_INST | GDREF_INST,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_ILLEGAL_STORE_get_visitor() {
    return &_visitor;
}
