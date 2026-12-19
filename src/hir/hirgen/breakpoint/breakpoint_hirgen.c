#include <hir/hirgens/hirgens.h>

int HIR_generate_breakpoint_block(ast_node_t* node, hir_ctx_t* ctx) {
    HIR_SET_CURRENT_POS(ctx, node);
    return HIR_BLOCK1(ctx, HIR_BREAKPOINT, node->breakpoint_node.message ? HIR_SUBJ_STRING(node->breakpoint_node.message) : NULL);
}
