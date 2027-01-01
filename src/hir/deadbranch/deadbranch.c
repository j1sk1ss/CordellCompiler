#include <hir/deadbranch.h>

static int _hide_branch(cfg_block_t* bb) {
    if (!bb) return 0;
    for (
        cfg_block_t* child = bb->dom_c; 
        child; child = child->dom_s
    ) _hide_branch(child);

    iterate_hir_instructions (bb) {
        if (
            hh->op == HIR_MKLB || 
            hh->op == HIR_FEND || 
            hh->op == HIR_STEND
        ) continue;
        hh->unused = 1;
    }

    return 1;
}

#define SWAP_ARGS(src) do {          \
    hir_subject_t* __tmp = hh->farg; \
    hh->farg = src;                  \
    src      = __tmp;                \
} while (0);

int FUNC_HIR_deadbranch(cfg_ctx_t* cctx, sym_table_t* smt) {
    int changed = 0;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions (bb) {
                if (
                    hh->op != HIR_IFOP2 ||
                    (!HIR_is_defined_type(hh->farg->t) && !HIR_is_vartype(hh->farg->t))
                ) continue;

                big_int_t res;
                if (HIR_try_get_value_from_subject(hh->farg, &res, smt) == GENERAL_ERROR) continue;

                if (bb->l && !res) { // then
                    _hide_branch(bb->l);
                    set_remove(&bb->succ, bb->l);
                    set_remove(&bb->l->pred, bb);
                    bb->l  = NULL;
                    hh->op = HIR_JMP;
                    SWAP_ARGS(hh->targ);
                    changed = 1;
                }

                if (bb->jmp && res) { // else
                    _hide_branch(bb->jmp);
                    set_remove(&bb->succ, bb->jmp);
                    set_remove(&bb->jmp->pred, bb);
                    bb->jmp = bb->l;
                    bb->l   = NULL;
                    hh->op  = HIR_JMP;
                    SWAP_ARGS(hh->sarg);
                    changed = 1;
                }
            }
        }
    }

    return changed;
}

int FUNC_HIR_Z3OP_deadbranch(cfg_ctx_t* cctx, sym_table_t* smt) {
    z3_analyzer_t* z3 = Z3A_create(cctx, smt);
    if (!z3) return 0;

    int changed = 0;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions (bb) {
                if (hh->op != HIR_IFOP2) continue;
                if (bb->l && (Z3_is_block_reachable(z3, fb, bb->l) == Z3A_NO)) {
                    _hide_branch(bb->l);
                    set_remove(&bb->succ, bb->l);
                    set_remove(&bb->l->pred, bb);
                    bb->l  = NULL;
                    hh->op = HIR_JMP;
                    SWAP_ARGS(hh->targ);
                    changed = 1;
                }

                if (bb->jmp && (Z3_is_block_reachable(z3, fb, bb->jmp) == Z3A_NO)) {
                    _hide_branch(bb->jmp);
                    set_remove(&bb->succ, bb->jmp);
                    set_remove(&bb->jmp->pred, bb);
                    bb->jmp = bb->l;
                    bb->l   = NULL;
                    hh->op  = HIR_JMP;
                    SWAP_ARGS(hh->sarg);
                    changed = 1;
                }
            }
        }
    }

    Z3A_unload(z3);
    return changed;
}
#undef SWAP_ARGS
