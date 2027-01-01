#include <csa/hir/visitors/checkers.h>

static int _check(HIR_VISITOR_ARGS) {
    HIR_VISITOR_ARGS_USE;
    if (
        b->op != HIR_iADD || 
        !b->sarg || !b->targ || !HIR_is_vartype(b->sarg->t)
    ) return 1;

    symbol_id_t buffer_id = NO_SYMBOL_ID;
    array_info_t ai;
    if (!HIRVIS_HELPERS_resolve_array_source(b->sarg, ctx->smt, &buffer_id, &ai)) return 1;

    token_t elem_token = { .t_type = TPTB_get_token_type_id(ai.elements_info.el_tid, &ctx->smt->t), .flags = ai.elements_info.el_flags };
    long long buffer_size = ai.size * TKN_convert_type_size(TKN_variable_bitness(&elem_token, 1));
    if (
        HIRVIS_HELPERS_subject_can_be_ge_llong_at_block(ctx->z3, bb->pfunc, bb, b->targ, ctx->smt, buffer_size) ||
        Z3_check_subject_lt_llong_at_block(ctx->z3, bb->pfunc, bb, b->targ, 0) == Z3A_YES
    ) {
        char _[64] = { 0 };
        char* move_repr = HIRVIS_HELPERS_format_subject_name(b->targ, ctx->smt, ctx->dctx, _, sizeof(_));

        trace_t trace;
        TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

        trace_id_t base = TRACE_create_root(
            &trace, TRACE_SEVERITY_ERROR, &ctx->curr_location,  
            "%s: Possible buffer overflow: buffer '%s' is moved by %s, which may be outside [0, %lli).", HIRWLK_visitor(ctx)->name,
            HIRVIS_HELPERS_resolve_variable_name(buffer_id, ctx->smt), move_repr, buffer_size
        );

        if (HIR_is_vartype(b->targ->t)) {
            file_position_t loc;
            str_memcpy(&loc, &ctx->curr_location, sizeof(file_position_t));
            HIRVIS_HELPERS_sparce_find_variable_define_location(b, b->targ->storage.var.v_id, &loc);
            TRACE_add_note(
                &trace, base, &loc, "Variable '%s' is declared here.",
                HIRVIS_HELPERS_resolve_variable_name(b->targ->storage.var.v_id, ctx->smt)
            );
        }

        TRACE_print_and_free_trace(&trace);        
    }

    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.bad_buffer_move",
    .trg     = STMT_INST,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check,
};

hir_visitor_t* HIRVIS_BAD_BUFFER_MOVE_get_visitor() {
    return &_visitor;
}
