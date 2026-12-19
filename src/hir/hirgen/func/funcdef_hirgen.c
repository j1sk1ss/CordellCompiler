#include <hir/hirgens/hirgens.h>

ast_node_t* HIR_generate_argument_load(ast_node_t* args, hir_ctx_t* ctx, func_info_t* fi) {
    int *arg_num = NULL, arg_count = 0, dec_idx = 0, flt_idx = 0;
    for (
        ast_node_t* tmp = args->scope_node.body; 
        tmp && tmp->t && tmp->t->t_type != SCOPE_TOKEN; 
        tmp = tmp->siblings.n
    ) arg_count++;
    
    ast_node_t* t;
    for (
        t = args->scope_node.body; 
        t && t->t && t->t->t_type != SCOPE_TOKEN; 
        t = t->siblings.n
    ) {
        if (t->t->t_type == VAR_ARGUMENTS_TOKEN) break;
        if (CONF_get_full_bytness() == 8 && (!fi->flags.vargs || fi->flags.abi) && TKN_is_float(t->t->t_type) && !t->t->flags.ptr) arg_num = &flt_idx;
        else                            arg_num = &dec_idx;
        HIR_BLOCK1(ctx, HIR_VARDECL, HIR_SUBJ_ASTVAR(t->var_decl_node.name));
        HIR_BLOCK3(
            ctx, 
            fi->flags.entry ? HIR_STARGLD : HIR_FARGLD, 
            HIR_SUBJ_ASTVAR(t->var_decl_node.name), 
            HIR_SUBJ_CONST(*arg_num),
            HIR_SUBJ_CONST(arg_count - *arg_num)
        );
        (*arg_num)++;
    }

    return t;
}

int HIR_generate_function_block(ast_node_t* node, symbol_id_t f_id, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);

    func_info_t fi;
    if (!FNTB_get_info_id(f_id == NO_SYMBOL_ID ? node->function_node.name->sinfo.v_id : f_id, &fi, &smt->f) || fi.flags.generic) return 0;

    hir_subject_t* lguards = NULL;
    if (fi.flags.local) {
        lguards = HIR_SUBJ_LABEL();
        HIR_BLOCK1(ctx, HIR_JMP, lguards);
    }
    
    HIR_BLOCK1(ctx, HIR_FDCL, HIR_SUBJ_FUNCNAME(node->function_node.name));
    HIR_BLOCK0(ctx, HIR_MKSCOPE);

    ast_node_t* body     = HIR_generate_argument_load(node->function_node.args, ctx, &fi);
    hir_subject_t* vargs = NULL;
    if (fi.flags.vargs) {
        vargs = HIR_SUBJ_STKVAR(VRTB_add_info(NULL, I0_TYPE_TOKEN, NO_SYMBOL_ID, EMPTY_BASIC_FLAGS, &smt->v), HIR_STKVARI0, 1);
        HIR_BLOCK1(ctx, HIR_REF_ARGS, vargs);
    }

    SET_AND_DUMP_POPARG(fi.rtype ? fi.rtype->t : NULL, vargs, { 
        HIR_generate_block(body, ctx, smt); 
    });

    if (list_size(&ctx->cold.blocks)) {
        HIR_BLOCK1(ctx, fi.flags.entry ? HIR_EXITOP : HIR_FRET, HIR_SUBJ_CONST(0));
        HIR_dump_cold(ctx);
    }
    
    HIR_BLOCK0(ctx, HIR_ENDSCOPE);
    HIR_BLOCK0(ctx, HIR_FEND);
    if (lguards) HIR_BLOCK1(ctx, HIR_MKLB, lguards);
    return 1;
}
