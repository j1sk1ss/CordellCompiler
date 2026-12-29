#ifndef CPL_DISABLE_I386_GNU_NASM
#include <lir/selector/i386_gnu_nasm.h>

#define REGS_COUNT(regs) ((int)(sizeof(regs) / sizeof((regs)[0])))

static inline int _insert_instruction_before(cfg_block_t* bb, lir_block_t* b, lir_block_t* pos) {
    if (!LIR_insert_block_before(b, pos)) return 0;
    if (bb->lmap.entry == pos) bb->lmap.entry = b;
    return 1;
}

static inline int _insert_instruction_after(cfg_block_t* bb, lir_block_t* b, lir_block_t* pos) {
    if (!LIR_insert_block_after(b, pos)) return 0;
    if (bb->lmap.exit == pos) bb->lmap.exit = b;
    return 1;
}

static lir_block_t* _create_frame_marker(lir_operation_t op, int bytes) {
    lir_subject_t* size = LIR_SUBJ_CONST(bytes);
    if (!size) return NULL;
    lir_block_t* marker = LIR_create_block(op, size, NULL, NULL);
    if (!marker) LIR_unload_subject(size);
    return marker;
}

static int _count_presented_args(symbol_id_t f_id, sym_table_t* smt) {
    func_info_t fi;
    if (!FNTB_get_info_id(f_id, &fi, &smt->f)) return 0;
    int res = 0;
    fn_iterate_args (&fi) {
        if (arg->t && arg->t->t_type != VAR_ARGUMENTS_TOKEN) res++;
    }

    return res;
}

static lir_subject_t* _save_var_to_reg(
    cfg_block_t* bb, lir_block_t* lh, lir_subject_t* var, lir_registers_t reg, int op, sym_table_t* smt
) {
    lir_subject_t* tmp = i386_gnu_nasm_create_tmp(reg, var, smt, CONF_get_full_bytness());
    _insert_instruction_before(
        bb,
        LIR_create_block(op == -1 ? i386_gnu_nasm_get_proper_mov(tmp, var, smt, LIR_iMOV) : (lir_operation_t)op, tmp, var, NULL),
        lh
    );
    return tmp;
}

static void _emit_float_compare(
    cfg_block_t* bb, lir_block_t* lh, lir_operation_t cmp, lir_subject_t* res, sym_table_t* smt
) {
    switch (cmp) {
        case LIR_iCMP: case LIR_iNMP: {
            lir_subject_t* ordered = i386_gnu_nasm_create_tmp(EDX, LIR_SUBJ_REG(DL, 1), smt, 1);
            _insert_instruction_after(bb, LIR_create_block(cmp == LIR_iCMP ? LIR_bAND : LIR_bOR, res, res, ordered), lh);
            _insert_instruction_after(bb, LIR_create_block(cmp == LIR_iCMP ? LIR_SETE : LIR_SETA, res, NULL, NULL), lh);
            _insert_instruction_after(bb, LIR_create_block(cmp == LIR_iCMP ? LIR_STAE : LIR_SETB, ordered, NULL, NULL), lh);
            break;
        }
        default: {
            _insert_instruction_after(
                bb, LIR_create_block(cmp == LIR_iLRG || cmp == LIR_iLWR ? LIR_SETA : LIR_STAE, res, NULL, NULL), lh
            );
            break;
        }
    }
}

static void _emit_int_compare(
    cfg_block_t* bb, lir_block_t* lh, lir_operation_t cmp, lir_subject_t* res, sym_table_t* smt
) {
    switch (cmp) {
        case LIR_iCMP: _insert_instruction_after(bb, LIR_create_block(LIR_SETE, res, NULL, NULL), lh); break;
        case LIR_iNMP: _insert_instruction_after(bb, LIR_create_block(LIR_STNE, res, NULL, NULL), lh); break;
        default: {
            int is_signed = i386_gnu_nasm_is_sign_type(lh->sarg, smt) && i386_gnu_nasm_is_sign_type(lh->targ, smt);
            switch (lh->op) {
                case LIR_iLWR: _insert_instruction_after(bb, LIR_create_block(is_signed ? LIR_SETL : LIR_SETB, res, NULL, NULL), lh); break;
                case LIR_iLRE: _insert_instruction_after(bb, LIR_create_block(is_signed ? LIR_STLE : LIR_STBE, res, NULL, NULL), lh); break;
                case LIR_iLRG: _insert_instruction_after(bb, LIR_create_block(is_signed ? LIR_SETG : LIR_SETA, res, NULL, NULL), lh); break;
                case LIR_iLGE: _insert_instruction_after(bb, LIR_create_block(is_signed ? LIR_STGE : LIR_STAE, res, NULL, NULL), lh); break;
                default: break;
            }
        }
    }
}

static const lir_registers_t _callee_saved_regs[] = { EBX, ESI, EDI };

static void _push_callee_regs_before(cfg_block_t* bb, lir_block_t* pos) {
    for (int i = 0; i < REGS_COUNT(_callee_saved_regs); i++) {
        _insert_instruction_before(
            bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(_callee_saved_regs[i], CONF_get_full_bytness()), NULL, NULL), pos
        );
    }
}

static void _push_callee_regs_after(cfg_block_t* bb, lir_block_t* pos) {
    for (int i = REGS_COUNT(_callee_saved_regs) - 1; i >= 0; i--) {
        _insert_instruction_after(
            bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(_callee_saved_regs[i], CONF_get_full_bytness()), NULL, NULL), pos
        );
    }
}

static void _pop_callee_regs(cfg_block_t* bb, lir_block_t* pos) {
    for (int i = REGS_COUNT(_callee_saved_regs) - 1; i >= 0; i--) {
        _insert_instruction_before(
            bb, LIR_create_block(LIR_POP, LIR_SUBJ_REG(_callee_saved_regs[i], CONF_get_full_bytness()), NULL, NULL), pos
        );
    }
}

static cfg_dfs_action_t _instruction_selection_block(
    cfg_block_t* bb, long pred, cfg_func_t* fb, func_info_t* fi, queue_t* dirty_regs, sym_table_t* smt
) {
    (void)pred;
    if (set_size(&bb->visitors) > 1) return CFG_DFS_SKIP;

    int stack_arg_bytes = 0;
    int callee_restored = 0;
    iterate_lir_instructions (bb) {
        int is_float = 0;
        iterate_lir_args (lir_subject_t* arg, lh, 0) {
            if (i386_gnu_nasm_is_sse_type(arg, smt)) is_float = 1;
        }
        lh->op = LIR_format_float_operation(lh->op, is_float);

        switch (lh->op) {
            case LIR_iMOV: case LIR_fMOV: case LIR_aMOV: case LIR_phiMOV:
                if (is_float) lh->op = i386_gnu_nasm_get_proper_mov(lh->farg, lh->sarg, smt, LIR_iMOV);
                break;
            case LIR_GDREF:
                if (i386_gnu_nasm_is_sse_type(lh->farg, smt)) lh->op = LIR_fGDREF;
                break;
            case LIR_LDREF:
                if (i386_gnu_nasm_is_sse_type(lh->sarg, smt)) lh->op = LIR_fLDREF;
                break;
            case LIR_NEG:
                if (is_float) lh->op = LIR_fNEG;
                break;
            default: break;
        }

        switch (lh->op) {
            case LIR_STSARG: {
                static const lir_registers_t syscall_regs[] = { EAX, EBX, ECX, EDX, ESI, EDI, EBP };
                long index = lh->sarg->storage.cnst.value;
                if (index >= REGS_COUNT(syscall_regs)) break;

                lir_registers_t reg = syscall_regs[index];
                if (reg != EAX) {
                    _insert_instruction_before(bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(reg, CONF_get_full_bytness()), NULL, NULL), lh);
                    queue_push(dirty_regs, (void*)((long)reg));
                }

                lir_subject_t* nfarg = i386_gnu_nasm_create_tmp(reg, lh->farg, smt, CONF_get_full_bytness());
                LIR_unload_subject(lh->sarg);
                lh->op   = LIR_aMOV;
                lh->sarg = lh->farg;
                lh->farg = nfarg;
                break;
            }
            case LIR_REF_ARGS: {
                lh->op   = LIR_REF;
                lh->sarg = LIR_SUBJ_OFF(EBP, (!fi->flags.naked + _count_presented_args(fb->f_id, smt) + 1) * -4, CONF_get_full_bytness());
                break;
            }
            case LIR_ECLL:
            case LIR_FCLL: {
                if (!stack_arg_bytes && !_insert_instruction_before(bb, _create_frame_marker(LIR_CALL_FRAME_BEGIN, 0), lh)) return CFG_DFS_STOP;
                if (!_insert_instruction_after(bb, _create_frame_marker(LIR_CALL_FRAME_END, stack_arg_bytes), lh)) return CFG_DFS_STOP;
                if (stack_arg_bytes) {
                    _insert_instruction_after(
                        bb,
                        LIR_create_block(
                            LIR_iADD, LIR_SUBJ_REG(ESP, CONF_get_full_bytness()),
                            LIR_SUBJ_REG(ESP, CONF_get_full_bytness()), LIR_SUBJ_CONST(stack_arg_bytes)
                        ),
                        lh
                    );
                }
                stack_arg_bytes = 0;
                __attribute__ ((fallthrough));
            }
            case LIR_SYSC: {
                long dirty;
                while (queue_pop(dirty_regs, (void**)&dirty)) {
                    _insert_instruction_after(bb, LIR_create_block(LIR_POP, LIR_SUBJ_REG(dirty, CONF_get_full_bytness()), NULL, NULL), lh);
                }

                break;
            }
            case LIR_STARGLD: {
                lir_subject_t* src;
                switch (lh->sarg->storage.cnst.value) {
                    case 0: {
                        src = LIR_SUBJ_OFF(EBP, -4, CONF_get_full_bytness());
                        lh->op = LIR_iMOV;
                        break;
                    }
                    default: {
                        src = LIR_SUBJ_OFF(EBP, -8, CONF_get_full_bytness());
                        lh->op = LIR_REF;
                        break;
                    }
                }

                LIR_unload_subject(lh->sarg);
                lh->sarg = src;
                break;
            }
            case LIR_STFARG: {
                if (!stack_arg_bytes && !_insert_instruction_before(bb, _create_frame_marker(LIR_CALL_FRAME_BEGIN, 0), lh)) return CFG_DFS_STOP;
                lh->op = is_float ? LIR_fSTARG : LIR_PUSH;
                if (!is_float) lh->farg->size = 4;
                stack_arg_bytes += 4;
                break;
            }
            case LIR_LOADFARG: {
                lir_subject_t* nfarg = LIR_SUBJ_OFF(EBP, (lh->sarg->storage.cnst.value + !fi->flags.naked + 1) * -4, lh->farg->size);
                LIR_unload_subject(lh->sarg);
                lh->op = is_float ? LIR_fMOV : LIR_phiMOV;
                lh->sarg = nfarg;
                break;
            }
            case LIR_LOADFRET: {
                lh->op   = LIR_format_float_operation(LIR_iMOV, is_float);
                lh->sarg = i386_gnu_nasm_create_tmp(is_float ? XMM0 : EAX, lh->farg, smt, -1);
                break;
            }
            case LIR_NOT: {
                lir_subject_t* a   = i386_gnu_nasm_create_tmp(EAX, lh->sarg, smt, -1);
                lir_subject_t* res = LIR_SUBJ_REG(AL, 1);
                _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, a, lh->sarg, NULL), lh);
                _insert_instruction_before(bb, LIR_create_block(LIR_TST, a, a, NULL), lh);
                _insert_instruction_before(bb, LIR_create_block(LIR_SETE, res, NULL, NULL), lh);
                lh->op = LIR_iMOV;
                lh->sarg = res;
                break;
            }
            case LIR_NEG: {
                _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, LIR_copy_subject(lh->farg), lh->sarg, NULL), lh);
                lh->sarg = LIR_copy_subject(lh->farg);
                break;
            }
            case LIR_iBRHT: case LIR_iBLFT:
            case LIR_bOR:   case LIR_bXOR: case LIR_bAND:
            case LIR_fADD:  case LIR_fSUB:  case LIR_fMUL: case LIR_fDIV:
            case LIR_iMUL:  case LIR_iSUB: case LIR_iADD: {
                lir_operation_t nop = lh->op;
                int float_arithmetic = lh->op == LIR_fADD || lh->op == LIR_fSUB || lh->op == LIR_fMUL || lh->op == LIR_fDIV;
                if (
                    !(lh->op == LIR_iBRHT || lh->op == LIR_iBLFT) &&
                    lh->farg->t == LIR_REGISTER                   &&
                    lh->sarg->t == LIR_REGISTER
                ) break;
                if (
                    i386_gnu_nasm_is_sign_type(lh->farg, smt) &&
                    i386_gnu_nasm_is_sign_type(lh->sarg, smt) &&
                    lh->op == LIR_iBRHT
                ) nop = LIR_bSAR;

                int shared_size = -1;
                if (lh->op == LIR_iMUL) shared_size = lh->sarg->size < 2 ? 2 : lh->sarg->size;
                lir_subject_t* a_entry = i386_gnu_nasm_create_tmp(float_arithmetic ? XMM0 : EAX, lh->sarg, smt, shared_size);
                lir_subject_t* a_exit  = i386_gnu_nasm_create_tmp(float_arithmetic ? XMM0 : EAX, lh->farg, smt, shared_size);
                lir_operation_t mov    = LIR_format_float_operation(LIR_iMOV, float_arithmetic);
                _insert_instruction_before(bb, LIR_create_block(mov, a_entry, lh->sarg, NULL), lh);

                if (lh->op == LIR_iBRHT || lh->op == LIR_iBLFT) {
                    lir_subject_t* b_entry = i386_gnu_nasm_create_tmp(ECX, lh->targ, smt, 1);
                    _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, b_entry, lh->targ, NULL), lh);
                    lh->targ = b_entry;
                }

                _insert_instruction_after(bb, LIR_create_block(mov, lh->farg, a_exit, NULL), lh);
                lh->farg = a_exit;
                lh->sarg = a_entry;
                lh->op   = nop;
                break;
            }
            case LIR_JMP: if (!LIR_is_tailcall(lh)) break;
                          __attribute__ ((fallthrough));
            case LIR_EXITOP:
            case LIR_FEND:
            case LIR_FRET: {
                if (lh->farg && lh->op != LIR_FEND && !LIR_is_tailcall(lh)) {
                    int float_return = lh->op == LIR_FRET && is_float;
                    lir_subject_t* a = i386_gnu_nasm_create_tmp(lh->op == LIR_FRET ? (float_return ? XMM0 : EAX) : EBX, lh->farg, smt, -1);
                    _insert_instruction_before(bb, LIR_create_block(LIR_format_float_operation(LIR_iMOV, float_return), a, lh->farg, NULL), lh);
                    lh->farg = a;
                }

                if (
                    fi->flags.abi && !fi->flags.entry && !callee_restored &&
                    (lh->op == LIR_FRET || lh->op == LIR_FEND || LIR_is_tailcall(lh))
                ) {
                    callee_restored = 1;
                    _pop_callee_regs(bb, lh);
                }

                break;
            }
            case LIR_iDIV:
            case LIR_iMOD: {
                lir_subject_t* a_entry = _save_var_to_reg(bb, lh, lh->sarg, EAX, -1, smt);
                lir_subject_t* b       = _save_var_to_reg(bb, lh, lh->targ, ECX, -1, smt);
                lir_subject_t* mod     = _save_var_to_reg(bb, lh, lh->farg, EDX, LIR_PUSH, smt);
                int is_sign = i386_gnu_nasm_is_sign_type(lh->farg, smt) || i386_gnu_nasm_is_sign_type(lh->sarg, smt);

                lir_subject_t* oldres = lh->farg;
                lh->sarg = a_entry;
                lh->targ = b;

                if (is_sign) _insert_instruction_before(bb, LIR_create_block(LIR_CDQ, NULL, NULL, NULL), lh);
                else _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, mod, LIR_SUBJ_CONST(0), NULL), lh);

                if (lh->op == LIR_iMOD) {
                    lh->farg = LIR_SUBJ_REG(EDX, lh->farg->size);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, oldres, LIR_SUBJ_REG(EAX, oldres->size), NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_POP, mod, NULL, NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, LIR_SUBJ_REG(EAX, lh->farg->size), lh->farg, NULL), lh);
                }
                else {
                    lh->farg = i386_gnu_nasm_create_tmp(EAX, lh->farg, smt, -1);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, oldres, lh->farg, NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_POP, mod, NULL, NULL), lh);
                }

                if (!is_sign) lh->op = LIR_DIV;
                break;
            }
            case LIR_CMP:
            case LIR_FCMP: {
                if (lh->farg->t == LIR_VARIABLE) break;
                lir_subject_t* a = i386_gnu_nasm_create_tmp(is_float ? XMM0 : EAX, lh->farg, smt, -1);
                _insert_instruction_before(bb, LIR_create_block(LIR_format_float_operation(LIR_iMOV, is_float), a, lh->farg, NULL), lh);
                lh->farg = a;
                break;
            }
            case LIR_iLWR: case LIR_iLRE: case LIR_iLRG: case LIR_iLGE:
            case LIR_iCMP: case LIR_iNMP:
            case LIR_fLWR: case LIR_fLRE: case LIR_fLRG: case LIR_fLGE:
            case LIR_fCMP: case LIR_fNMP: {
                if (!lh->targ) break;
                lir_operation_t comparison = LIR_format_float_operation(lh->op, 0);
                if (is_float && (comparison == LIR_iLWR || comparison == LIR_iLRE)) {
                    lir_subject_t* tmp = lh->sarg;
                    lh->sarg = lh->targ;
                    lh->targ = tmp;
                }

                lir_subject_t* a = i386_gnu_nasm_create_tmp(is_float ? XMM0 : EAX, lh->sarg, smt, -1);
                lir_subject_t* b = lh->targ;

                lir_subject_t* res = LIR_SUBJ_REG(AL, 1);
                _insert_instruction_before(bb, LIR_create_block(LIR_format_float_operation(LIR_iMOV, is_float), a, lh->sarg, NULL), lh);
                if (!is_float || !i386_gnu_nasm_is_sse_type(lh->farg, smt)) {
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, lh->farg, res, NULL), lh);
                }
                else {
                    lir_subject_t* integer = LIR_SUBJ_REG(EAX, 4);
                    _insert_instruction_after(
                        bb, LIR_create_block(lh->farg->size == 4 ? LIR_CVTSI2SS : LIR_CVTSI2SD, lh->farg, integer, NULL), lh
                    );
                    _insert_instruction_after(bb, LIR_create_block(LIR_MOVZX, integer, res, NULL), lh);
                }

                if (is_float) _emit_float_compare(bb, lh, comparison, res, smt);
                else _emit_int_compare(bb, lh, comparison, res, smt);

                lh->op = LIR_format_float_operation(LIR_CMP, is_float);
                lh->farg = a;
                lh->sarg = b;
                lh->targ = NULL;
                break;
            }
            case LIR_TF64: case LIR_TF32:
            case LIR_TI64: case LIR_TI32: case LIR_TI16: case LIR_TI8:
            case LIR_TU64: case LIR_TU32: case LIR_TU16: case LIR_TU8: {
                lir_subject_t* dst = lh->farg;
                lir_subject_t* src = lh->sarg;
                lh->op = i386_gnu_nasm_get_proper_mov(dst, src, smt, LIR_iMOV);

                switch (lh->op) {
                    case LIR_CVTTSS2SI:
                    case LIR_CVTTSD2SI: {
                        lir_subject_t* tmp = i386_gnu_nasm_create_tmp(EAX, dst, smt, CONF_get_full_bytness());
                        _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, dst, tmp, NULL), lh);
                        lh->farg = tmp;
                        break;
                    }
                    case LIR_CVTSI2SS:
                    case LIR_CVTSI2SD: {
                        if (src->size < 4) {
                            lir_subject_t* tmp = i386_gnu_nasm_create_tmp(EAX, src, smt, CONF_get_full_bytness());
                            lir_operation_t op = i386_gnu_nasm_get_proper_mov(tmp, src, smt, LIR_iMOV);
                            _insert_instruction_before(bb, LIR_create_block(op, tmp, src, NULL), lh);
                            lh->sarg = tmp;
                        }

                        lir_subject_t* tmp = i386_gnu_nasm_create_tmp(XMM0, dst, smt, dst->size);
                        _insert_instruction_after(bb, LIR_create_block(LIR_fMOV, dst, tmp, NULL), lh);
                        lh->farg = tmp;
                        break;
                    }
                    case LIR_CVTSS2SD:
                    case LIR_CVTSD2SS: {
                        lir_subject_t* tmp = i386_gnu_nasm_create_tmp(XMM0, dst, smt, dst->size);
                        _insert_instruction_after(bb, LIR_create_block(LIR_fMOV, dst, tmp, NULL), lh);
                        lh->farg = tmp;
                        break;
                    }
                    default: break;
                }

                break;
            }
            default: break;
        }
        switch (lh->op) {
            case LIR_fADD: lh->op = lh->sarg->size == 4 ? LIR_ADDSS   : LIR_ADDSD;   break;
            case LIR_fSUB: lh->op = lh->sarg->size == 4 ? LIR_SUBSS   : LIR_SUBSD;   break;
            case LIR_fMUL: lh->op = lh->sarg->size == 4 ? LIR_MULSS   : LIR_MULSD;   break;
            case LIR_fDIV: lh->op = lh->sarg->size == 4 ? LIR_DIVSS   : LIR_DIVSD;   break;
            case LIR_FCMP: lh->op = lh->farg->size == 4 ? LIR_UCOMISS : LIR_UCOMISD; break;
            default: break;
        }
    }

    return CFG_DFS_CONTINUE;
}

int i386_gnu_nasm_instruction_selection(cfg_ctx_t* cctx, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;

        func_info_t fi;
        if (!FNTB_get_info_id(fb->f_id, &fi, &smt->f)) continue;

        queue_t dirty_regs;
        if (!queue_init(&dirty_regs)) return 0;

        cfg_block_t* hb = list_get_head(&fb->blocks);
        if (hb) {
            if (fi.flags.abi && !fi.flags.entry) {
                if (
                    hb->lmap.entry &&
                    (hb->lmap.entry->op == LIR_STRT || hb->lmap.entry->op == LIR_FDCL)
                ) _push_callee_regs_after(hb, hb->lmap.entry);
                else if (hb->lmap.entry) _push_callee_regs_before(hb, hb->lmap.entry);
            }

            if (!CFG_DFS_WALK(list_get_head(&fb->blocks), _instruction_selection_block, fb, &fi, &dirty_regs, smt)) {
                queue_free(&dirty_regs);
                return 0;
            }
        }

        queue_free(&dirty_regs);
    }

    return 1;
}
#endif
