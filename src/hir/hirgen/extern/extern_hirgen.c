#include <hir/hirgens/hirgens.h>

int HIR_generate_extern_block(ast_node_t* node, hir_ctx_t* ctx) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* decl = node->extern_node.decl;
    ast_node_t* name = decl->t->t_type == FUNC_PROT_TOKEN ? decl->function_node.name : decl->var_decl_node.name;
    switch (decl->t->t_type) {
        case FUNC_PROT_TOKEN: return HIR_BLOCK1(ctx, HIR_FEXT, HIR_SUBJ_CONST(name->sinfo.v_id)); 
        default:              return HIR_BLOCK1(ctx, HIR_OEXT, HIR_SUBJ_CONST(name->sinfo.v_id));
        
    }

    return 0;
}
