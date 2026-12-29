#ifndef CPL_DISABLE_X86_64_MACHO_NASM
#include <lir/selector/x86_64_macho_nasm.h>

#define REGS_COUNT(regs) ((int)(sizeof(regs) / sizeof((regs)[0])))

static const lir_registers_t _abi_dirty_regs[] = { RAX, RCX, RDX, RSI, RDI, R8, R9, R10, R11 };

static const lir_registers_t _unknown_dirty_regs[] = {
    RBX, RCX, RDX, RSI, RDI, RBP, R8, R9, R10, R11, R12, R13, R14, R15,
    XMM0, XMM1, XMM2, XMM3, XMM4, XMM5, XMM6, XMM7
};

static const lir_registers_t _arg_regs[] = {
    RDI, RSI, RDX, RCX, R8, R9,
    XMM0, XMM1, XMM2, XMM3, XMM4, XMM5, XMM6, XMM7
};

static inline long _reg_key(lir_registers_t reg) {
    return LIR_format_register(reg, CONF_get_full_bytness());
}

static inline int _is_sse(lir_registers_t reg) {
    return reg >= XMM0 && reg <= XMM7;
}

static inline void _add_regs(set_t* set, const lir_registers_t* regs, int count) {
    for (int i = 0; i < count; i++) set_add(set, (void*)regs[i]);
}

/* Collect registers used by the function and everything it calls.
   Params:
       - `dirty` - Output set of used registers.
       - `f` - Function CFG.
               Note: If this value is NULL, all registers are marked as dirty.
       - `f_id` - Function identifier.
       - `smt` - Symtable.
       - `cctx` - CFG.
       - `visited` - Set of already processed functions. */
static void _collect_in_function_reg_usage(
    set_t* dirty, cfg_func_t* f, symbol_id_t f_id, sym_table_t* smt, cfg_ctx_t* cctx, set_t* visited
) {
    if (!f) {
        func_info_t fi;
        if (FNTB_get_info_id(f_id, &fi, &smt->f) && fi.flags.abi) {
            _add_regs(dirty, _abi_dirty_regs, REGS_COUNT(_abi_dirty_regs));
        }
        else _add_regs(dirty, _unknown_dirty_regs, REGS_COUNT(_unknown_dirty_regs));
        return;
    }

    if (set_has(visited, (void*)f->f_id)) return;
    set_add(visited, (void*)f->f_id);

    foreach (cfg_block_t* bb, &f->blocks) {
        iterate_lir_instructions (bb) {
            if (LIR_is_fcall(lh->op) || LIR_is_tailcall(lh)) {
                if (lh->farg->t != LIR_FNAME) {
                    _add_regs(dirty, _unknown_dirty_regs, REGS_COUNT(_unknown_dirty_regs));
                    return;
                }

                cfg_func_t* callee = NULL;
                symbol_id_t id = lh->farg->storage.str.sid;
                map_get(&cctx->fmap, id, (void**)&callee);
                _collect_in_function_reg_usage(dirty, callee, id, smt, cctx, visited);
            }

            if (LIR_is_writeop(lh->op) && lh->farg->t == LIR_REGISTER) {
                set_add(dirty, (void*)_reg_key(lh->farg->storage.reg.reg));
            }
        }
    }
}

static big_id_t _visit_counter = 0;

/* Collect registers that are read in the block before being rewritten.
   Params:
       - `dirty` - Registers with a live value.
       - `save` - Output set of registers to save.
       - `bbh` - Basic block.
       - `off` - Lir block to start from.
       - `term` - Stop at the first LIR_JMP. */
static void _collect_local_out_function_reg_usage(
    set_t* dirty, set_t* save, cfg_block_t* bbh, lir_block_t* off, int term
) {
    if (!bbh || !set_size(dirty)) return;

    for (lir_block_t* lh = off ? off : bbh->lmap.entry; lh; lh = LIR_get_next(lh, bbh->lmap.exit, 1)) {
        if (
            LIR_is_writeop(lh->op) &&
            lh->farg->t == LIR_REGISTER &&
            !LIR_subj_equals(lh->farg, lh->sarg)
        ) set_remove(dirty, (void*)_reg_key(lh->farg->storage.reg.reg));

        iterate_lir_args (lir_subject_t* arg, lh, LIR_is_writeop(lh->op)) {
            if (arg->t != LIR_REGISTER) continue;
            long key = _reg_key(arg->storage.reg.reg);
            if (set_has(dirty, (void*)key)) set_add(save, (void*)key);
        }

        if (lh->op == LIR_JMP && !term) return;
    }
}

/* Collect register usage in the further CFG.
   Params:
       - `dirty` - Previously rewritten registers.
       - `save` - Output set.
       - `bbh` - Current basic block.
       - `off` - Lir block off. */
static void _collect_out_function_reg_usage(set_t* dirty, set_t* save, cfg_block_t* bbh, lir_block_t* off) {
    if (!bbh || !set_size(dirty)) return;

    if (bbh->visited == _visit_counter) {
        _collect_local_out_function_reg_usage(dirty, save, bbh, off, 1);
        return;
    }

    bbh->visited = _visit_counter;
    _collect_local_out_function_reg_usage(dirty, save, bbh, off, 0);

    set_foreach (cfg_block_t* succ, &bbh->succ) {
        set_t copy;
        set_copy(&copy, dirty);
        _collect_out_function_reg_usage(&copy, save, succ, NULL);
        set_free(&copy);
    }
}

static int _is_function_arg(lir_registers_t r) {
    r = _reg_key(r);
    for (int i = 0; i < REGS_COUNT(_arg_regs); i++) {
        if (_arg_regs[i] == r) return 1;
    }

    return 0;
}

static inline int _same_full_register(lir_subject_t* a, lir_subject_t* b) {
    return (
        a && b && a->t == LIR_REGISTER && b->t == LIR_REGISTER &&
        _reg_key(a->storage.reg.reg) == _reg_key(b->storage.reg.reg)
    );
}

static lir_block_t* _find_pre_argload(lir_block_t* lh, lir_block_t* ex) {
    for (; lh && lh != ex; lh = lh->prev) {
        if (lh->op == LIR_CALL_FRAME_BEGIN) continue;
        if (lh->op == LIR_PUSH || lh->op == LIR_fPUSH || lh->op == LIR_fSTARG) continue;
        /* An argument load mov is always paired with a push of the same register,
           so an unpaired mov into an argument register is not a part of an argload. */
        if (
            LIR_is_movop(lh->op) && lh->farg && lh->farg->t == LIR_REGISTER &&
            _is_function_arg(lh->farg->storage.reg.reg) &&
            lh->prev && (lh->prev->op == LIR_PUSH || lh->prev->op == LIR_fPUSH) &&
            _same_full_register(lh->prev->farg, lh->farg)
        ) continue;
        return lh;
    }

    return NULL;
}

static int _count_post_argload_pushes(lir_block_t* pre, lir_block_t* call) {
    int count = 0;
    for (lir_block_t* lh = pre ? pre->next : NULL; lh && lh != call && lh->op != LIR_CALL_FRAME_BEGIN; lh = lh->next) {
        if (
            (lh->op == LIR_PUSH || lh->op == LIR_fPUSH) && lh->farg &&
            lh->farg->t == LIR_REGISTER && _is_function_arg(lh->farg->storage.reg.reg)
        ) count++;
    }

    return count;
}

static inline int _is_result_capture(lir_block_t* lh) {
    return (
        LIR_is_movop(lh->op) &&
        lh->sarg && lh->sarg->t == LIR_REGISTER && lh->sarg->storage.reg.reg == XMM0
    );
}

static inline lir_block_t* _find_post_argunload(lir_block_t* lh, lir_block_t* ex, int skip_pops) {
    if (lh && lh != ex && _is_result_capture(lh)) lh = lh->next;
    for (; lh && lh != ex; lh = lh->next) {
        if ((lh->op == LIR_POP || lh->op == LIR_fPOP) && skip_pops-- > 0) continue;
        if (lh->op != LIR_iADD && lh->op != LIR_CALL_FRAME_END) return lh;
    }

    return NULL;
}

static void _resolve_callee(
    cfg_ctx_t* cctx, sym_table_t* smt, lir_block_t* call, cfg_func_t** func, symbol_id_t* f_id
) {
    *func = NULL;
    *f_id = NO_SYMBOL_ID;

    if (call->farg->t == LIR_FNAME) {
        *f_id = call->farg->storage.str.sid;
        map_get(&cctx->fmap, *f_id, (void**)func);
        return;
    }

    if (call->farg->t != LIR_VARIABLE) return;

    *f_id = call->farg->storage.var.v_id;
    set_t funcs;
    ALLIAS_get_slaves(call->farg->storage.var.v_id, &funcs, &smt->m);
    set_foreach (symbol_id_t slave_id, &funcs) {
        *f_id = slave_id;
        if (map_get(&cctx->fmap, slave_id, (void**)func) && *func) break;
    }

    set_free(&funcs);
}

/* Wrap the call with the push/pop pairs of the save registers.
   Params:
       - `save_regs` - Registers to save.
       - `pre` - Instruction to insert pushes after.
       - `post` - Instruction to insert pops before. */
static void _emit_save_regs(set_t* save_regs, lir_block_t* pre, lir_block_t* post) {
    lir_registers_t regs[32];
    int count = 0;
    set_foreach (long reg, save_regs) {
        if (count >= REGS_COUNT(regs)) break;
        if (reg == RAX || reg == XMM0 || reg == RSP || reg == RBP) continue;
        regs[count++] = reg;
    }

    lir_block_t* pos = pre;
    for (int i = 0; i < count; i++) {
        lir_block_t* push = _is_sse(regs[i])
            ? LIR_create_block(LIR_fPUSH, LIR_SUBJ_REG(regs[i], 16), NULL, NULL)
            : LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(regs[i], CONF_get_full_bytness()), NULL, NULL);
        LIR_insert_block_after(push, pos);
        pos = push;
    }

    for (int i = count - 1; i >= 0; i--) {
        lir_block_t* pop = _is_sse(regs[i])
            ? LIR_create_block(LIR_fPOP, LIR_SUBJ_REG(regs[i], 16), NULL, NULL)
            : LIR_create_block(LIR_POP, LIR_SUBJ_REG(regs[i], CONF_get_full_bytness()), NULL, NULL);
        LIR_insert_block_before(pop, post);
    }
}

/* Save the caller registers that are used after the call.
   Params:
       - `cctx` - CFG.
       - `smt` - Symtable.
       - `bb` - Basic block with the call.
       - `call` - Call instruction. */
static void _save_call_registers(cfg_ctx_t* cctx, sym_table_t* smt, cfg_block_t* bb, lir_block_t* call) {
    set_t func_regs, save_regs, visited_funcs;
    set_init(&func_regs, SET_NO_CMP);
    set_init(&save_regs, SET_NO_CMP);
    set_init(&visited_funcs, SET_NO_CMP);

    _visit_counter = CFG_get_unique_counter();

    cfg_func_t* func = NULL;
    symbol_id_t f_id = NO_SYMBOL_ID;
    _resolve_callee(cctx, smt, call, &func, &f_id);
    _collect_in_function_reg_usage(&func_regs, func, f_id, smt, cctx, &visited_funcs);

    long dirty_regs[32];
    int dirty_count = 0;
    if (bb->jmp || (!bb->l && set_size(&bb->succ))) {
        set_foreach (long reg, &func_regs) {
            if (dirty_count >= REGS_COUNT(dirty_regs)) break;
            dirty_regs[dirty_count++] = reg;
        }
    }

    _collect_out_function_reg_usage(&func_regs, &save_regs, bb, call->next);
    for (int i = 0; i < dirty_count; i++) set_add(&save_regs, (void*)dirty_regs[i]);

    if (
        call->next && _is_result_capture(call->next) &&
        call->next->farg && call->next->farg->t == LIR_REGISTER
    ) set_remove(&save_regs, (void*)_reg_key(call->next->farg->storage.reg.reg));

    lir_block_t* pre  = _find_pre_argload(call->prev, bb->lmap.exit);
    lir_block_t* post = _find_post_argunload(call->next, bb->lmap.exit, _count_post_argload_pushes(pre, call));
    _emit_save_regs(&save_regs, pre, post);

    set_free(&func_regs);
    set_free(&save_regs);
    set_free(&visited_funcs);
}

int x86_64_macho_nasm_caller_saving(cfg_ctx_t* cctx, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_lir_instructions (bb) {
                if (LIR_is_fcall(lh->op)) _save_call_registers(cctx, smt, bb, lh);
            }
        }
    }

    return 1;
}
#endif
