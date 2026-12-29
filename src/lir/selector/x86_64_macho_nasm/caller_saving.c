#ifndef CPL_DISABLE_X86_64_MACHO_NASM
#include <lir/selector/x86_64_macho_nasm.h>

#define REGS_COUNT(regs) ((int)(sizeof(regs) / sizeof((regs)[0])))

static inline long _reg_key(lir_registers_t reg) {
    return LIR_format_register(reg, CONF_get_full_bytness());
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
    static const lir_registers_t abi_dirty_regs[]     = { RAX, RCX, RDX, RSI, RDI, R8, R9, R10, R11 };
    static const lir_registers_t unknown_dirty_regs[] = {
        RBX, RCX, RDX, RSI, RDI, RBP, R8, R9, R10, R11, R12, R13, R14, R15,
        XMM0, XMM1, XMM2, XMM3, XMM4, XMM5, XMM6, XMM7
    };

    if (!f) {
        func_info_t fi;
        if (FNTB_get_info_id(f_id, &fi, &smt->f) && fi.flags.abi) _add_regs(dirty, abi_dirty_regs, REGS_COUNT(abi_dirty_regs));
        else _add_regs(dirty, unknown_dirty_regs, REGS_COUNT(unknown_dirty_regs));
        return;
    }

    if (set_has(visited, (void*)f->f_id)) return;
    set_add(visited, (void*)f->f_id);

    foreach (cfg_block_t* bb, &f->blocks) {
        iterate_lir_instructions (bb) {
            if (LIR_is_fcall(lh->op) || LIR_is_tailcall(lh)) {
                if (lh->farg->t != LIR_FNAME) {
                    _add_regs(dirty, unknown_dirty_regs, REGS_COUNT(unknown_dirty_regs));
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

static lir_block_t* _create_save_op(lir_operation_t op, lir_registers_t reg, int size) {
    lir_subject_t* arg = LIR_SUBJ_REG(reg, size);
    if (!arg) return NULL;
    lir_block_t* block = LIR_create_block(op, arg, NULL, NULL);
    if (!block) LIR_unload_subject(arg);
    return block;
}

static int _emit_save_regs(set_t* save_regs, cfg_block_t* bb, lir_block_t* begin, lir_block_t* end) {
    set_foreach (long reg, save_regs) {
        if (reg == RAX || reg == XMM0 || reg == RSP || reg == RBP) continue;
        int sse  = LIR_is_xmm_register(reg);
        int size = sse ? 16 : CONF_get_full_bytness();

        lir_block_t* push = _create_save_op(sse ? LIR_fPUSH : LIR_PUSH, reg, size);
        if (!push) return 0;
        lir_block_t* pop = _create_save_op(sse ? LIR_fPOP : LIR_POP, reg, size);
        if (!pop) {
            LIR_unload_blocks(push);
            return 0;
        }

        LIR_insert_block_before(push, begin);
        LIR_insert_block_after(pop, end);
        if (bb->lmap.entry == begin) bb->lmap.entry = push;
        if (bb->lmap.exit == end)    bb->lmap.exit  = pop;
    }

    return 1;
}

static int _save_call_registers(
    cfg_ctx_t* cctx, sym_table_t* smt, cfg_block_t* bb, lir_block_t* begin, lir_block_t* call, lir_block_t* end
) {
    set_t func_regs, visited_funcs;
    if (!set_init(&func_regs, SET_NO_CMP)) return 0;
    if (!set_init(&visited_funcs, SET_NO_CMP)) {
        set_free(&func_regs);
        return 0;
    }

    cfg_func_t* func = NULL;
    symbol_id_t f_id = NO_SYMBOL_ID;
    _resolve_callee(cctx, smt, call, &func, &f_id);
    _collect_in_function_reg_usage(&func_regs, func, f_id, smt, cctx, &visited_funcs);
    set_free(&visited_funcs);

    set_t live_regs;
    set_t* save_regs = &func_regs;
    if (!set_size(&bb->succ) || !LIR_is_jumpop(bb->lmap.exit->op)) {
        if (!set_init(&live_regs, SET_NO_CMP)) {
            set_free(&func_regs);
            return 0;
        }

        _visit_counter = CFG_get_unique_counter();
        _collect_out_function_reg_usage(&func_regs, &live_regs, bb, call->next);
        save_regs = &live_regs;
    }

    for (lir_block_t* lh = LIR_get_next(call, end, 1); lh && lh != end; lh = LIR_get_next(lh, end, 1)) {
        if (LIR_is_writeop(lh->op) && lh->farg->t == LIR_REGISTER) set_remove(save_regs, (void*)_reg_key(lh->farg->storage.reg.reg));
    }

    int saved = _emit_save_regs(save_regs, bb, begin, end);
    if (save_regs == &live_regs) set_free(&live_regs);
    set_free(&func_regs);
    return saved;
}

int x86_64_macho_nasm_caller_saving(cfg_ctx_t* cctx, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            lir_block_t* begin = NULL;
            lir_block_t* call  = NULL;
            iterate_lir_instructions (bb) {
                if (lh->op == LIR_CALL_FRAME_BEGIN) {
                    if (begin) return 0;
                    begin = lh;
                }
                else if (LIR_is_fcall(lh->op)) {
                    if (!begin || call) return 0;
                    call = lh;
                }
                else if (lh->op == LIR_CALL_FRAME_END) {
                    if (!call || !_save_call_registers(cctx, smt, bb, begin, call, lh)) return 0;
                    begin = call = NULL;
                }
            }

            if (begin) return 0;
        }
    }

    return 1;
}
#endif
