#include <hir/hirgens/hirgens.h>

int HIR_generate_while_block(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* cond    = node->while_node.cond;
    ast_node_t* lbranch = node->while_node.body;
    
    hir_subject_t* entry_lb = HIR_SUBJ_LABEL();
    hir_subject_t* body_lb  = HIR_SUBJ_LABEL();
    hir_subject_t* end_lb   = HIR_SUBJ_LABEL();

    HIR_BLOCK1(ctx, HIR_MKLB, entry_lb);
    HIR_BLOCK3(ctx, HIR_IFOP2, HIR_generate_elem(cond, ctx, smt), body_lb, end_lb);
    if (lbranch) {
        HIR_BLOCK1(ctx, HIR_MKLB, body_lb);
        HIR_BLOCK0(ctx, HIR_MKSCOPE);
        
        hir_subject_t* backup = ctx->carry.brk;
        ctx->carry.brk = end_lb;
        HIR_generate_block(lbranch->scope_node.body, ctx, smt);
        ctx->carry.brk = backup;

        HIR_BLOCK0(ctx, HIR_ENDSCOPE);
        HIR_BLOCK1(ctx, HIR_JMP, entry_lb);
    }

    HIR_BLOCK1(ctx, HIR_MKLB, end_lb);
    return 1;
}
