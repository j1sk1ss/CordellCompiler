#ifndef CPL_DISABLE_X86_64_MACHO_NASM
#include <lir/selector/x86_64_macho_nasm.h>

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

static inline int _is_external_global(lir_subject_t* s, variable_info_t* out, sym_table_t* smt) {
    variable_info_t vi;
    if (
        !s || (s->t != LIR_VARIABLE && s->t != LIR_GLVARIABLE) ||
        !VRTB_get_info_id(s->storage.var.v_id, &vi, &smt->v)   ||
        !vi.vfs.ext || !vi.vfs.glob
    ) return 0;
    if (out) str_memcpy(out, &vi, sizeof(vi));
    return 1;
}

static inline int _external_value_size(lir_subject_t* s, variable_info_t* vi) {
    if (s && s->size > 0)       return s->size;
    if (vi && vi->vmi.size > 0) return vi->vmi.size;
    return CONF_get_full_bytness();
}

static inline lir_subject_t* _create_tmp_var(token_type_t type, basic_object_info_t flags, int size, int dsize, sym_table_t* smt) {
    lir_subject_t* res = LIR_SUBJ_VAR(VRTB_add_info(NULL, type, NO_SYMBOL_ID, flags, &smt->v), size);
    res->dsize = dsize;
    return res;
}

static lir_subject_t* _external_global_addr(cfg_block_t* bb, lir_block_t* pos, lir_subject_t* s, sym_table_t* smt) {
    variable_info_t vi;
    if (!_is_external_global(s, &vi, smt)) return s;
    lir_subject_t* addr = _create_tmp_var(
        TMP_U64_TYPE_TOKEN, (basic_object_info_t){ .ptr = 1 },
        CONF_get_full_bytness(), _external_value_size(s, &vi), smt
    );
    _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, addr, s, NULL), pos);
    return addr;
}

static lir_subject_t* _external_global_value(cfg_block_t* bb, lir_block_t* pos, lir_subject_t* s, sym_table_t* smt) {
    variable_info_t vi;
    if (!_is_external_global(s, &vi, smt)) return s;
    int size = _external_value_size(s, &vi);
    lir_subject_t* addr = _external_global_addr(bb, pos, s, smt);
    lir_subject_t* val  = _create_tmp_var(vi.type, (basic_object_info_t){ .ptr = vi.vfs.ptr }, size, s->dsize, smt);
    _insert_instruction_before(bb, LIR_create_block(LIR_GDREF, val, addr, NULL), pos);
    return val;
}

static inline int _materialize_external_read(cfg_block_t* bb, lir_block_t* lh, lir_subject_t** s, sym_table_t* smt) {
    if (!s) return 0;
    if (!_is_external_global(*s, NULL, smt)) return 0;
    *s = _external_global_value(bb, lh, *s, smt);
    return 1;
}

static inline int _materialize_external_addr(cfg_block_t* bb, lir_block_t* lh, lir_subject_t** s, sym_table_t* smt) {
    if (!s || !_is_external_global(*s, NULL, smt)) return 0;
    *s = _external_global_addr(bb, lh, *s, smt);
    return 1;
}

static void _materialize_external_globals(cfg_block_t* bb, lir_block_t* lh, sym_table_t* smt) {
    if (lh->op == LIR_REF) {
        if (_materialize_external_addr(bb, lh, &lh->sarg, smt)) lh->op = LIR_iMOV;
        return;
    }

    if (lh->op == LIR_REF_GDREF && _materialize_external_read(bb, lh, &lh->sarg, smt)) {
        lh->op = LIR_iMOV;
        return;
    }

    if (lh->op == LIR_STSARG || lh->op == LIR_STFARG) {
        _materialize_external_read(bb, lh, &lh->farg, smt);
        return;
    }

    variable_info_t vi;
    if (
        (
            lh->op == LIR_iMOV   || lh->op == LIR_aMOV ||
            lh->op == LIR_phiMOV || lh->op == LIR_fMOV ||
            lh->op == LIR_fMVf
        ) && _is_external_global(lh->farg, &vi, smt)
    ) {
        _materialize_external_read(bb, lh, &lh->sarg, smt);
        int size = _external_value_size(lh->farg, &vi);
        lh->farg = _external_global_addr(bb, lh, lh->farg, smt);
        lh->farg->dsize = size;
        lh->op = LIR_LDREF;
        return;
    }

    if (lh->op != LIR_VRUSE && LIR_is_readop(lh->op)) {
        iterate_ref_lir_args (lir_subject_t** s, lh, LIR_is_writeop(lh->op)) {
            _materialize_external_read(bb, lh, s, smt);
        }
    }
}

typedef struct {
    lir_registers_t reg;
    int             off;
} abi_argument_t;

static int _get_abi_argument(int index, lir_subject_t* s, abi_argument_t* out, func_info_t* fi, sym_table_t* smt) {
    static const lir_registers_t dec_abi_regs[] = { RDI, RSI, RDX, RCX, R8, R9 };
    static const lir_registers_t sse_abi_regs[] = { XMM0, XMM1, XMM2, XMM3, XMM4, XMM5, XMM6, XMM7 };

    int is_float = 0;
    switch (s->t) {
        case LIR_VARIABLE: is_float = x86_64_macho_nasm_is_sse_type(s, smt); break;
        case LIR_NUMBER:   is_float = s->storage.num.is_float;                break;
        default: break;
    }

    if (fi->flags.vargs && !fi->flags.abi) {
        out->off = (index + !fi->flags.naked + 1) * -8;
        return 0;
    }

    const lir_registers_t* regs = is_float ? sse_abi_regs : dec_abi_regs;
    int regs_count = is_float ? REGS_COUNT(sse_abi_regs) : REGS_COUNT(dec_abi_regs);
    if (index >= regs_count) {
        out->off = (index - regs_count + !fi->flags.naked + 1) * -8;
        return 0;
    }

    out->reg = regs[index];
    return 1;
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

static int _get_call_info(lir_block_t* arg, cfg_block_t* bb, func_info_t* out, sym_table_t* smt) {
    for (lir_block_t* curr = arg->next; curr; curr = LIR_get_next(curr, bb->lmap.exit, 1)) {
        if (curr->op != LIR_FCLL && curr->op != LIR_ECLL && !LIR_is_tailcall(curr)) continue;
        if (!curr->farg || curr->farg->t != LIR_FNAME) return 0;
        return FNTB_get_info_id(curr->farg->storage.str.sid, out, &smt->f) ? 1 + LIR_is_tailcall(curr) : 0;
    }

    return 0;
}

static void _prepare_imm64(
    cfg_block_t* bb, lir_block_t* lh, lir_subject_t** src, lir_subject_t* raw, sym_table_t* smt
) {
    if (!LIR_is_defined_type((*src)->t) || (*src)->size != CONF_get_full_bytness()) return;

    *src = x86_64_macho_nasm_create_tmp(RBX, *src, smt, -1);
    _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, *src, raw, NULL), lh);
}

static lir_subject_t* _save_var_to_reg(
    cfg_block_t* bb, lir_block_t* lh, lir_subject_t* var, lir_registers_t reg, int op, sym_table_t* smt
) {
    lir_subject_t* tmp = x86_64_macho_nasm_create_tmp(reg, var, smt, CONF_get_full_bytness());
    _insert_instruction_before(
        bb,
        LIR_create_block(op == -1 ? x86_64_macho_nasm_get_proper_mov(tmp, var, smt, LIR_iMOV) : (lir_operation_t)op, tmp, var, NULL),
        lh
    );
    return tmp;
}

static void _emit_float_compare(
    cfg_block_t* bb, lir_block_t* lh, lir_operation_t cmp, lir_subject_t* res, sym_table_t* smt
) {
    switch (cmp) {
        case LIR_iCMP: case LIR_iNMP: {
            lir_subject_t* ordered = x86_64_macho_nasm_create_tmp(RDX, LIR_SUBJ_REG(DL, 1), smt, 1);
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
            int is_signed = x86_64_macho_nasm_is_sign_type(lh->sarg, smt) && x86_64_macho_nasm_is_sign_type(lh->targ, smt);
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

static const lir_registers_t _callee_saved_regs[] = { RBX, R12, R13, R14, R15 };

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
    cfg_block_t* bb, long pred, cfg_func_t* fb, func_info_t* fi,
    queue_t* dirty_regs, queue_t* stack_args, sym_table_t* smt
) {
    (void)pred;
    if (set_size(&bb->visitors) > 1) return CFG_DFS_SKIP;

    int stack_arg_bytes = 0;
    int callee_restored = 0;
    iterate_lir_instructions (bb) {
        _materialize_external_globals(bb, lh, smt);
        int is_float = 0;
        iterate_lir_args (lir_subject_t* arg, lh, 0) {
            if (x86_64_macho_nasm_is_sse_type(arg, smt)) is_float = 1;
        }
        lh->op = LIR_format_float_operation(lh->op, is_float);

        switch (lh->op) {
            case LIR_iMOV: case LIR_fMOV: case LIR_aMOV: case LIR_phiMOV:
                if (is_float) lh->op = x86_64_macho_nasm_get_proper_mov(lh->farg, lh->sarg, smt, LIR_iMOV);
                break;
            case LIR_GDREF:
                if (x86_64_macho_nasm_is_sse_type(lh->farg, smt)) lh->op = LIR_fGDREF;
                break;
            case LIR_LDREF:
                if (x86_64_macho_nasm_is_sse_type(lh->sarg, smt)) lh->op = LIR_fLDREF;
                break;
            case LIR_NEG:
                if (is_float) lh->op = LIR_fNEG;
                break;
            default: break;
        }

        switch (lh->op) {
            case LIR_STSARG: {
                static const lir_registers_t syscall_regs[] = { RAX, RDI, RSI, RDX, R10, R8, R9 };
                long index = lh->sarg->storage.cnst.value;
                if (index >= REGS_COUNT(syscall_regs)) break;

                lir_registers_t reg = syscall_regs[index];
                if (reg != RAX) {
                    _insert_instruction_before(bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(reg, CONF_get_full_bytness()), NULL, NULL), lh);
                    queue_push(dirty_regs, (void*)((long)reg));
                }

                lir_subject_t* nfarg = x86_64_macho_nasm_create_tmp(reg, lh->farg, smt, CONF_get_full_bytness());
                LIR_unload_subject(lh->sarg);
                lh->op   = LIR_aMOV;
                lh->sarg = lh->farg;
                lh->farg = nfarg;
                break;
            }
            case LIR_REF_ARGS: {
                lh->op   = LIR_REF;
                lh->sarg = LIR_SUBJ_OFF(RBP, (!fi->flags.naked + _count_presented_args(fb->f_id, smt) + 1) * -8, CONF_get_full_bytness());
                break;
            }
            case LIR_ECLL:
            case LIR_FCLL: {
                if (!_insert_instruction_before(bb, _create_frame_marker(LIR_CALL_FRAME_BEGIN, 0), lh)) return CFG_DFS_STOP;
                stack_arg_bytes = queue_size(stack_args) * 8;
                lir_subject_t* stack_arg;
                while (queue_pop(stack_args, (void**)&stack_arg)) {
                    lir_subject_t* arg = LIR_copy_subject(stack_arg);
                    if (!arg) return CFG_DFS_STOP;
                    lir_operation_t op = x86_64_macho_nasm_is_sse_type(arg, smt) ? LIR_fSTARG : LIR_PUSH;
                    if (!_insert_instruction_before(bb, LIR_create_block(op, arg, NULL, NULL), lh)) {
                        LIR_unload_subject(arg);
                        return CFG_DFS_STOP;
                    }
                }
                __attribute__ ((fallthrough));
            }
            case LIR_SYSC: {
                /* https://stackoverflow.com/questions/50571275/why-does-a-syscall-clobber-rcx-and-r11 */
                if (lh->op == LIR_SYSC) {
                    _insert_instruction_before(bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(RCX, CONF_get_full_bytness()), NULL, NULL), lh);
                    queue_push(dirty_regs, (void*)((long)RCX));
                    _insert_instruction_before(bb, LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(R11, CONF_get_full_bytness()), NULL, NULL), lh);
                    queue_push(dirty_regs, (void*)((long)R11));
                }

                lir_block_t* result = lh->next;
                lir_block_t* restore_pos = lh;
                if (result && result->op == LIR_LOADFRET && x86_64_macho_nasm_is_sse_type(result->farg, smt)) {
                    result->op = LIR_fMOV;
                    result->sarg = x86_64_macho_nasm_create_tmp(XMM0, result->farg, smt, -1);
                    restore_pos = result;
                }

                long dirty;
                while (queue_pop(dirty_regs, (void**)&dirty)) {
                    int is_xmm = LIR_is_xmm_register(dirty);
                    _insert_instruction_after(
                        bb,
                        LIR_create_block(
                            is_xmm ? LIR_fPOP : LIR_POP,
                            is_xmm ? x86_64_macho_nasm_create_tmp(dirty, LIR_SUBJ_REG(dirty, 16), smt, 16) : LIR_SUBJ_REG(dirty, CONF_get_full_bytness()),
                            NULL, NULL
                        ),
                        restore_pos
                    );
                }

                if (
                    LIR_is_fcall(lh->op) &&
                    !_insert_instruction_after(bb, _create_frame_marker(LIR_CALL_FRAME_END, stack_arg_bytes), restore_pos)
                ) return CFG_DFS_STOP;
                if (stack_arg_bytes) {
                    _insert_instruction_after(
                        bb,
                        LIR_create_block(
                            LIR_iADD, LIR_SUBJ_REG(RSP, CONF_get_full_bytness()),
                            LIR_SUBJ_REG(RSP, CONF_get_full_bytness()), LIR_SUBJ_CONST(stack_arg_bytes)
                        ),
                        restore_pos
                    );
                }
                stack_arg_bytes = 0;

                break;
            }
            case LIR_STARGLD: {
                lir_subject_t* src;
                switch (lh->sarg->storage.cnst.value) {
                    case 0: {
                        src = x86_64_macho_nasm_create_tmp(RDI, lh->farg, smt, -1);
                        lh->op = LIR_iMOV;
                        break;
                    }
                    default: {
                        src = x86_64_macho_nasm_create_tmp(RSI, lh->farg, smt, -1);
                        lh->op = LIR_REF_GDREF;
                        break;
                    }
                }

                LIR_unload_subject(lh->sarg);
                lh->sarg = src;
                break;
            }
            case LIR_STFARG: {
                func_info_t callee;
                int call_kind = _get_call_info(lh, bb, &callee, smt);
                if (!call_kind) callee = *fi;
                abi_argument_t target;
                if (!_get_abi_argument(lh->sarg->storage.cnst.value, lh->farg, &target, &callee, smt)) {
                    if (!queue_push(stack_args, lh->farg)) return CFG_DFS_STOP;
                    lh->unused = 1;
                }
                else {
                    lir_subject_t* nfarg = x86_64_macho_nasm_create_tmp(target.reg, lh->farg, smt, -1);
                    if (call_kind != 2) {
                        if (LIR_is_xmm_register(target.reg)) LIR_insert_block_before(LIR_create_block(LIR_fPUSH, LIR_SUBJ_REG(target.reg, 16), NULL, NULL), lh);
                        else LIR_insert_block_before(LIR_create_block(LIR_PUSH, LIR_SUBJ_REG(target.reg, CONF_get_full_bytness()), NULL, NULL), lh);

                        queue_push(dirty_regs, (void*)((long)target.reg));
                    }

                    LIR_unload_subject(lh->sarg);
                    lh->op   = LIR_is_xmm_register(target.reg) ? LIR_fMOV : LIR_aMOV;
                    lh->sarg = lh->farg;
                    lh->farg = nfarg;
                }

                break;
            }
            case LIR_LOADFARG: {
                abi_argument_t target;
                lir_subject_t* nfarg;
                if (
                    _get_abi_argument(lh->sarg->storage.cnst.value, lh->farg, &target, fi, smt)
                ) nfarg = x86_64_macho_nasm_create_tmp(target.reg, lh->farg, smt, -1);
                else nfarg = LIR_SUBJ_OFF(RBP, target.off, lh->farg->size);
                LIR_unload_subject(lh->sarg);
                lh->op   = is_float ? LIR_fMOV : LIR_phiMOV;
                lh->sarg = nfarg;
                break;
            }
            case LIR_LOADFRET: {
                lh->op   = LIR_format_float_operation(LIR_iMOV, is_float);
                lh->sarg = x86_64_macho_nasm_create_tmp(is_float ? XMM0 : RAX, lh->farg, smt, -1);
                break;
            }
            case LIR_NOT: {
                lir_subject_t* a   = x86_64_macho_nasm_create_tmp(RAX, lh->sarg, smt, -1);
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
                    x86_64_macho_nasm_is_sign_type(lh->farg, smt) &&
                    x86_64_macho_nasm_is_sign_type(lh->sarg, smt) &&
                    lh->op == LIR_iBRHT
                ) nop = LIR_bSAR;

                int shared_size = -1;
                if (lh->op == LIR_iMUL) shared_size = lh->sarg->size < 4 ? 4 : lh->sarg->size;
                lir_subject_t* a_entry = x86_64_macho_nasm_create_tmp(float_arithmetic ? XMM0 : RAX, lh->sarg, smt, shared_size);
                lir_subject_t* a_exit  = x86_64_macho_nasm_create_tmp(float_arithmetic ? XMM0 : RAX, lh->farg, smt, shared_size);
                lir_operation_t mov    = LIR_format_float_operation(LIR_iMOV, float_arithmetic);
                _insert_instruction_before(bb, LIR_create_block(mov, a_entry, lh->sarg, NULL), lh);

                if (lh->op == LIR_iBRHT || lh->op == LIR_iBLFT) {
                    lir_subject_t* b_entry = x86_64_macho_nasm_create_tmp(RCX, lh->targ, smt, 1);
                    _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, b_entry, lh->targ, NULL), lh);
                    lh->targ = b_entry;
                }
                else if (!float_arithmetic && a_entry->size == CONF_get_full_bytness()) {
                    lir_subject_t* b = lh->targ;
                    _prepare_imm64(bb, lh, &b, lh->targ, smt);
                    lh->targ = b;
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
                    lir_subject_t* a = x86_64_macho_nasm_create_tmp(lh->op == LIR_FRET ? (float_return ? XMM0 : RAX) : RDI, lh->farg, smt, -1);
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
                lir_subject_t* a_entry = _save_var_to_reg(bb, lh, lh->sarg, RAX, -1, smt);
                lir_subject_t* b       = _save_var_to_reg(bb, lh, lh->targ, RCX, -1, smt);
                lir_subject_t* mod     = _save_var_to_reg(bb, lh, lh->farg, RDX, LIR_PUSH, smt);
                int is_sign = x86_64_macho_nasm_is_sign_type(lh->farg, smt) || x86_64_macho_nasm_is_sign_type(lh->sarg, smt);

                lir_subject_t* oldres = lh->farg;
                lh->sarg = a_entry;
                lh->targ = b;

                if (is_sign) _insert_instruction_before(bb, LIR_create_block(LIR_CQO, NULL, NULL, NULL), lh);
                else _insert_instruction_before(bb, LIR_create_block(LIR_iMOV, mod, LIR_SUBJ_CONST(0), NULL), lh);

                if (lh->op == LIR_iMOD) {
                    lh->farg = LIR_SUBJ_REG(RDX, lh->farg->size);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, oldres, LIR_SUBJ_REG(RAX, oldres->size), NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_POP, mod, NULL, NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, LIR_SUBJ_REG(RAX, lh->farg->size), lh->farg, NULL), lh);
                }
                else {
                    lh->farg = x86_64_macho_nasm_create_tmp(RAX, lh->farg, smt, -1);
                    _insert_instruction_after(bb, LIR_create_block(LIR_iMOV, oldres, lh->farg, NULL), lh);
                    _insert_instruction_after(bb, LIR_create_block(LIR_POP, mod, NULL, NULL), lh);
                }

                if (!is_sign) lh->op = LIR_DIV;
                break;
            }
            case LIR_CMP:
            case LIR_FCMP: {
                if (lh->farg->t == LIR_VARIABLE) break;
                lir_subject_t* a = x86_64_macho_nasm_create_tmp(is_float ? XMM0 : RAX, lh->farg, smt, -1);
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

                lir_subject_t* a = x86_64_macho_nasm_create_tmp(is_float ? XMM0 : RAX, lh->sarg, smt, -1);
                lir_subject_t* b = lh->targ;
                if (!is_float) _prepare_imm64(bb, lh, &b, lh->targ, smt);

                lir_subject_t* res = LIR_SUBJ_REG(AL, 1);
                _insert_instruction_before(bb, LIR_create_block(LIR_format_float_operation(LIR_iMOV, is_float), a, lh->sarg, NULL), lh);
                if (!is_float || !x86_64_macho_nasm_is_sse_type(lh->farg, smt)) {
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
                lh->op = x86_64_macho_nasm_get_proper_mov(lh->farg, lh->sarg, smt, LIR_iMOV);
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

int x86_64_macho_nasm_instruction_selection(cfg_ctx_t* cctx, sym_table_t* smt) {
    queue_t dirty_regs, stack_args;
    if (!queue_init(&dirty_regs)) return 0;
    if (!queue_init(&stack_args)) {
        queue_free(&dirty_regs);
        return 0;
    }

    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;

        func_info_t fi;
        if (!FNTB_get_info_id(fb->f_id, &fi, &smt->f)) continue;

        cfg_block_t* hb = list_get_head(&fb->blocks);
        if (hb) {
            if (fi.flags.abi && !fi.flags.entry) {
                if (
                    hb->lmap.entry &&
                    (hb->lmap.entry->op == LIR_STRT || hb->lmap.entry->op == LIR_FDCL)
                ) _push_callee_regs_after(hb, hb->lmap.entry);
                else if (hb->lmap.entry) _push_callee_regs_before(hb, hb->lmap.entry);
            }

            if (!CFG_DFS_WALK(list_get_head(&fb->blocks), _instruction_selection_block, fb, &fi, &dirty_regs, &stack_args, smt)) {
                queue_free(&dirty_regs);
                queue_free(&stack_args);
                return 0;
            }
        }
    }

    queue_free(&dirty_regs);
    queue_free(&stack_args);
    return 1;
}
#endif
