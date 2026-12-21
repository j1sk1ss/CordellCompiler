#include <hir/hirgens/hirgens.h>

int HIR_generate_asmblock(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    hir_subject_t* args = HIR_SUBJ_LIST();
    if (!args) return 0;

    if (node->asm_node.args) {
        foreach (ast_node_t* h, &node->asm_node.args->call_args_node.args) {
            if (!h || !h->t) continue;
            hir_subject_t* el = HIR_generate_elem(h, ctx, smt);
            if (!el) {
                HIR_unload_subject(args);
                HIRGEN_ERROR(ctx, "Argument HIR generation error in an asm structure!");
                return 0;
            }

            if (HIR_is_vartype(el->t)) VRTB_set_volatile(el->storage.var.v_id, &smt->v);
            HIR_BLOCK1(ctx, HIR_VRUSE, el);
            list_add(&args->storage.list.h, HIR_copy_subject(el));
        }
    }

    HIR_BLOCK3(ctx, HIR_STASM, NULL, NULL, args);
    if (node->asm_node.body) {
        foreach (ast_node_t* l, &node->asm_node.body->scope_node.body) {
            HIR_BLOCK1(ctx, HIR_RAW, HIR_SUBJ_RAWASM(l));
        }
    }

    HIR_BLOCK3(ctx, HIR_ENDASM, NULL, NULL, HIR_SUBJ_CONST(list_size(&args->storage.list.h)));
    return 1;
}
