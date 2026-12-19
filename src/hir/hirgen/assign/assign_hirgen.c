#include <hir/hirgens/hirgens.h>

int HIR_generate_assignment_block(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* left   = node->binary_node.left;
    hir_subject_t* src = HIR_generate_elem(node->binary_node.right, ctx, smt);
    if (!src) {
        HIRGEN_ERROR(ctx, "The right part of the assignment generation error!");
        return 0;
    }
    
    return HIR_generate_store_block(left, src, ctx, smt);
}
