#ifndef CPL_DISABLE_X86_64_GNU_NASM
#include <lir/selector/x86_64_gnu_nasm.h>

/* If this is a regular (avaliable for a variable usage) register.
   Params:
       - `r` - Register.
   
   Returns 1 if this is a valid register. */
static inline int _is_regular_register(lir_registers_t r) {
    if (r == NULL_REGISTER) return 0;
    if (
        (r < RAX || r > R15) && // GP registers
        (r < XMM0 || r > XMM7)  // SSE registers
    ) return 0;
    lir_registers_t base = LIR_format_register(r, 8);
    if (base == RBP || base == RSP) return 0;
    return 1;
}

static const lir_registers_t _regular_registers[] = { RCX,  RDX,  RBX,  RSI,  RDI,  R8,   R9,   R10, R11, R12, R13, R14 };
static const lir_registers_t _avx_registers[]     = { XMM0, XMM1, XMM2, XMM3, XMM4, XMM5, XMM6, XMM7 };

/* Convert color (index) value to a register.
   The idea, that colors don't care about special and reserved registers (such as RSP, RBP, etc.),
   that's why we need to convert it properly.
   Params:
       - `color` - Color to convert.
   
   Returns the converted register. */
static inline lir_registers_t _convert_color_to_register(long color, int is_float) {
    if (
        color < 0 || 
        (!is_float && color >= (long)(sizeof(_regular_registers) / sizeof(_regular_registers[0]))) || // is an invalid GP register 
        (is_float && color >= (long)(sizeof(_avx_registers) / sizeof(_avx_registers[0])))             // is an invalid SSE register
    ) return NULL_REGISTER;
    return is_float ? _avx_registers[color] : _regular_registers[color];
}

/* Update information about memory allocation in the provided lir subject.
   Params:
       - `s` - The considering lir subject.
       - `smp` - Stack map for register spilling.
       - `colors` - Register allocation result.
       - `smt` - Symtable.
   
   Returns 1 on success, otherwise 0. */
static int _update_subject_memory(lir_subject_t* s, stack_map_t* smp, map_t* colors, sym_table_t* smt) {
    variable_info_t vi;
    if (!VRTB_get_info_id(s->storage.var.v_id, &vi, &smt->v)) return 0;
    if (vi.vfs.glob) {
        s->t = LIR_GLVARIABLE;
        return 1;
    }
    
    long color = 0;
    vi.vmi.size = s->size;
    if (!vi.vmi.allocated) {
        lir_registers_t alloc_reg = NULL_REGISTER;
        if (
            colors && 
            map_get(colors, s->storage.var.v_id, (void**)&color) &&
            color >= 0
        ) alloc_reg = _convert_color_to_register(color, TKN_is_float(vi.type) && !vi.vfs.ptr);
        if (_is_regular_register(alloc_reg)) {
            vi.vmi.reg    = alloc_reg;
            vi.vmi.offset = SMT_NULL;
        }
        else {
            vi.vmi.reg    = SMT_NULL;
            vi.vmi.offset = stack_map_alloc(ALIGN(vi.vmi.size, vi.vmi.align), smp);
        }

        VRTB_update_memory(vi.v_id, vi.vmi.offset, vi.vmi.size, vi.vmi.reg, FIELD_NO_CHANGE, &smt->v);
    }

    if (vi.vmi.offset >= 0) {
        s->t = LIR_MEMORY;
        s->storage.var.offset = vi.vmi.offset;
        s->storage.var.base   = RBP;
    }
    else if (vi.vmi.reg >= 0) {
        s->t = LIR_REGISTER;
        s->storage.reg.reg = vi.vmi.reg;
    }

    return 1;
}

/* Check whether a memory stack is used in a function.
   Params:
       - `fb` - Function block.
   
   Returns 1 if memory is used, otherwise 0. */
static int _verify_memory_usage(cfg_func_t* fb) {
    foreach (cfg_block_t* bb, &fb->blocks) {
        iterate_lir_instructions (bb) {
            iterate_lir_args (lir_subject_t* arg, lh, 0) {
                if (arg->t == LIR_MEMORY) return 1;
            }
        }
    }

    return 0;
}

int x86_64_gnu_nasm_memory_selection(cfg_ctx_t* cctx, map_t* colors, sym_table_t* smt) {
    stack_map_t smp;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        stack_map_init(0, &smp);
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_lir_instructions (bb) {
                switch (lh->op) {
                    case LIR_VRDEALL: {
                        variable_info_t vi;
                        if (
                            !VRTB_get_info_id(lh->farg->storage.cnst.value, &vi, &smt->v) || 
                            vi.vfs.glob || vi.vmi.offset == -1
                        ) lh->unused = 1;
                        // else stack_map_free(vi.vmi.offset, ALIGN(vi.vmi.size, vi.vmi.align), &smp);
                        break;
                    }
                    case LIR_STRDECL: {
                        variable_info_t vi;
                        if (!VRTB_get_info_id(lh->farg->storage.var.v_id, &vi, &smt->v)) break;
                        if (vi.vfs.glob) break;

                        str_info_t si;
                        array_info_t ai;
                        if (
                            STTB_get_info_id(lh->sarg->storage.str.sid, &si, &smt->s) &&
                            ARTB_get_info(lh->farg->storage.var.v_id, &ai, &smt->a)
                        ) {
                            int str_off = stack_map_alloc(ALIGN(ai.size, vi.vmi.align), &smp);
                            VRTB_update_memory(lh->farg->storage.var.v_id, str_off, ai.size, vi.vmi.reg, FIELD_NO_CHANGE, &smt->v);
                            
                            int curr_offset = str_off;
                            unsigned long block_size  = CONF_get_half_bytness();
                            unsigned long  string_pos = 0;

                            while (block_size > 0) {
                                while (string_pos + block_size <= si.value->size) {
                                    LIR_insert_block_before(
                                        LIR_create_block(
                                            LIR_aMOV, 
                                            LIR_SUBJ_OFF(RBP, curr_offset, block_size), 
                                            LIR_SUBJ_CONST(str_pack_str_le(si.value->body + string_pos, block_size)), NULL
                                        ), lh
                                    );

                                    curr_offset -= block_size;
                                    string_pos += block_size;
                                }

                                block_size /= 2;
                            }

                            LIR_insert_block_before(LIR_create_block(LIR_aMOV, LIR_SUBJ_OFF(RBP, curr_offset, 1), LIR_SUBJ_CONST(0), NULL), lh);
                        }

                        lh->unused = 1;
                        break;
                    }
                    case LIR_ARRDECL: {
                        variable_info_t vi;
                        if (!VRTB_get_info_id(lh->farg->storage.var.v_id, &vi, &smt->v)) break;
                        if (vi.vfs.glob) break;

                        array_info_t ai;
                        if (ARTB_get_info(lh->farg->storage.var.v_id, &ai, &smt->a)) {
                            if (ai.vla) { // TODO: VLA
                                lh->op = LIR_VLADECL;
                                _update_subject_memory(lh->farg, &smp, colors, smt);
                                _update_subject_memory(lh->sarg, &smp, colors, smt);
                                break;
                            }
                            else {
                                long reserve_size = TPTB_get_memory_size_id(vi.t_id, &smt->t);
                                if (reserve_size == FIELD_NO_CHANGE) {
                                    token_t elem_token = { .t_type = ai.elements_info.el_type, .flags = ai.elements_info.el_flags };
                                    int el_size  = TKN_convert_type_size(TKN_variable_bitness(&elem_token, ai.elements_info.el_flags.ptr));
                                    reserve_size = ai.size * el_size;
                                }

                                int arr_off = stack_map_alloc(ALIGN(reserve_size, vi.vmi.align), &smp);
                                VRTB_update_memory(lh->farg->storage.var.v_id, arr_off, reserve_size, vi.vmi.reg, FIELD_NO_CHANGE, &smt->v);

                                long el_pos = 0;
                                foreach (lir_subject_t* elem, &lh->targ->storage.list.h) {
                                    if (elem->t == LIR_VARIABLE) _update_subject_memory(elem, &smp, colors, smt);

                                    type_init_info_t elem_info = { 0 };
                                    if (!TPTB_find_type_init_slot(vi.t_id, el_pos, 0, &elem_info, &smt->t)) break;
                                    LIR_insert_block_before(
                                        LIR_create_block(x86_64_gnu_nasm_is_sse_type(elem, smt) ? LIR_fMOV : LIR_aMOV, LIR_SUBJ_OFF(RBP, arr_off - elem_info.slot_off, elem_info.slot_size), elem, NULL), lh
                                    );

                                    el_pos++;
                                }
                            }
                        }

                        lh->unused = 1;
                        break;
                    }
                    default: {
                        iterate_lir_args (lir_subject_t* arg, lh, 0) {
                            if (arg->t != LIR_VARIABLE) continue;
                            _update_subject_memory(arg, &smp, colors, smt);
                        }

                        break;
                    }
                }
            }
        }

        /* Save the largest offset in this function for further
           memory allocation in ASM phase. */
        if (
            fb->lmap.entry->op == LIR_FDCL || 
            fb->lmap.entry->op == LIR_STRT
        ) {
            func_info_t fi;
            if (!FNTB_get_info_id(fb->lmap.entry->farg->storage.str.sid, &fi, &smt->f)) return 0;
            if (smp.last_offset || _verify_memory_usage(fb)) fb->lmap.entry->sarg = LIR_SUBJ_CONST(smp.last_offset);
            else FNTB_update_func(fb->lmap.entry->farg->storage.str.sid, FNTB_ONLY_FLAGS(FNTB_SET_NAKED(fi.flags.naked == 1 ? 1 : 2)), &smt->f);
        }

        stack_map_destroy(&smp);
    }

    return 1;
}

/* We need to be sure that all movs are proper. For example, we can't
   preserve some instructions that aren't valid in our architecture such
   as 'mov sil, r15' or 'mov r15, sil', etc. 
   Params:
       - `bb` - Current base block.
       - `smt` - Symtable.
   
   Returns 1 if the operation succeeds, otherwise 0. */
static int _validate_size_movs(cfg_block_t* bb, sym_table_t* smt) {
    iterate_lir_instructions (bb) {
        if (
            (lh->farg && lh->farg->t != LIR_MEMORY) &&
            (lh->sarg && lh->sarg->t != LIR_NUMBER && lh->sarg->t != LIR_CONSTVAL)
        ) {
            switch (lh->op) {
                case LIR_iMOV: case LIR_aMOV: case LIR_phiMOV: {
                    if ( // mov r64, r32 is ok
                        lh->farg->t == LIR_REGISTER && lh->sarg->t == LIR_REGISTER &&
                        lh->farg->size == 8         && lh->sarg->size == 4
                    ) lh->farg->size = lh->sarg->size;
                    lh->op = x86_64_gnu_nasm_get_proper_mov(lh->farg, lh->sarg, smt, lh->op);
                    break;
                }
                default: break;
            }
        }
    }

    return 1;
}

static int _expand_float_pushpop(cfg_block_t* bb) {
    iterate_lir_instructions (bb) {
        switch (lh->op) {
            case LIR_fPUSH: {
                if (!lh->farg || lh->farg->t != LIR_REGISTER) break;
                lir_block_t* mov = LIR_create_block(LIR_MOVDQU, LIR_SUBJ_OFF(RSP, 0, 16), lh->farg, NULL);
                if (!mov || !LIR_insert_block_after(mov, lh)) return 0;
                if (bb->lmap.exit == lh) bb->lmap.exit = mov;
                lh->op   = LIR_iSUB;
                lh->farg = LIR_SUBJ_REG(RSP, CONF_get_full_bytness());
                lh->sarg = LIR_SUBJ_REG(RSP, CONF_get_full_bytness());
                lh->targ = LIR_SUBJ_CONST(16);
                break;
            }
            case LIR_fPOP: {
                if (!lh->farg || lh->farg->t != LIR_REGISTER) break;
                lir_block_t* mov = LIR_create_block(LIR_MOVDQU, lh->farg, LIR_SUBJ_OFF(RSP, 0, 16), NULL);
                if (!mov || !LIR_insert_block_before(mov, lh)) return 0;
                if (bb->lmap.entry == lh) bb->lmap.entry = mov;
                lh->op   = LIR_iADD;
                lh->farg = LIR_SUBJ_REG(RSP, CONF_get_full_bytness());
                lh->sarg = LIR_SUBJ_REG(RSP, CONF_get_full_bytness());
                lh->targ = LIR_SUBJ_CONST(16);
                break;
            }
            default: break;
        }
    }

    return 1;
}

static lir_block_t* _create_push_arg_mov(lir_subject_t* dst, lir_subject_t* src, sym_table_t* smt) {
    lir_operation_t movop = LIR_iMOV;
    lir_subject_t* movdst = dst;

    if (
        src->size == 4 && !x86_64_gnu_nasm_is_sign_type(src, smt) &&
        src->t != LIR_NUMBER && src->t != LIR_CONSTVAL
    ) {
        movdst = LIR_copy_subject(dst);
        movdst->size = 4;
    }
    else {
        movop = x86_64_gnu_nasm_get_proper_mov(dst, src, smt, LIR_iMOV);
    }

    return LIR_create_block(movop, movdst, src, NULL);
}



/* After the memory selection we should be sure that this LIR is valid. 
   Valid LIR implies that there is no wrong instructions such as movs "from mem to mem", 
   ops "mem with mem", etc.
   In a nutshell, this function doesn't do anything special. It just adds additional movs to 
   temporary registers before critical operations.
   Params:
       - `bb` - Current base block.
       - `smt` - Symtable.
   
   Returns 1 if the operation succeeds, otherwise 0. */
static int _validate_selected_instuction(cfg_block_t* bb, sym_table_t* smt) {
    iterate_lir_instructions (bb) {
        if (x86_64_gnu_nasm_validate_float(bb, lh)) continue;
        list_t fixes, post_fixes;
        list_init(&fixes);
        list_init(&post_fixes);
        if (lh->farg) {
            switch (lh->op) {
                case LIR_PUSH: {
                    if (
                        lh->farg->size == CONF_get_full_bytness() && 
                        !LIR_is_defined_type(lh->farg->t)
                    ) break;
                    lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, lh->farg, smt, 8);
                    list_add(&fixes, _create_push_arg_mov(tmp, lh->farg, smt));
                    lh->farg = tmp;
                    break;
                }
                case LIR_POP: {
                    if (lh->farg->size == 8) break;
                    lir_subject_t* dst = lh->farg;
                    lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, dst, smt, 8);
                    lir_subject_t* narrowed = LIR_copy_subject(tmp);
                    narrowed->size = dst->size;

                    lh->farg = tmp;
                    list_add(&post_fixes, LIR_create_block(LIR_iMOV, dst, narrowed, NULL));
                    break;
                }
                default: break;
            }
        }

        if (lh->farg && lh->sarg) {
            switch (lh->op) {
                case LIR_REF:
                case LIR_REF_GDREF: {
                    if (lh->farg->t == LIR_REGISTER) break;
                    lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, lh->sarg, smt, 8);
                    list_add(&fixes, LIR_create_block(lh->op, tmp, lh->sarg, NULL));
                    lh->sarg = tmp;
                    lh->op   = LIR_iMOV;
                    break;
                }
                case LIR_fMOV: {
                    if (LIR_is_defined_type(lh->sarg->t)) {
                        lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, lh->sarg, smt, lh->farg->size);
                        list_add(&fixes, LIR_create_block(LIR_iMOV, tmp, lh->sarg, NULL));
                        lh->sarg = tmp;
                        lh->op   = LIR_fMOVQ;
                    }
                    break;
                }
                case LIR_CVTSS2SD: case LIR_CVTSD2SS: case LIR_CVTTSS2SI: case LIR_CVTTSD2SI:
                case LIR_CVTSI2SS: case LIR_CVTSI2SD:
                case LIR_MOVSX:    case LIR_MOVZX:    case LIR_phiMOV:    case LIR_MOVSXD:
                case LIR_iMOV:     case LIR_aMOV: {
                    if (lh->farg->t == LIR_REGISTER) break;
                    if (LIR_is_defined_type(lh->sarg->t) && lh->farg->size != 8) {
                        long long def_val = LIR_get_constant_value(lh->sarg);
                        if (def_val >= -2147483648LL && def_val <= 2147483647LL) break;
                    }
                    
                    lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, lh->sarg, smt, lh->farg->size);
                    lir_operation_t movop = x86_64_gnu_nasm_get_proper_mov(tmp, lh->sarg, smt, lh->op);
                    list_add(&fixes, LIR_create_block(movop, tmp, lh->sarg, NULL));
                    lh->sarg = tmp;
                    lh->op   = LIR_iMOV;
                    break;
                }
                case LIR_LDREF: {
                    if (lh->farg->t != LIR_REGISTER) {
                        lir_subject_t* src = x86_64_gnu_nasm_create_tmp(RAX, lh->farg, smt, lh->farg->size);
                        list_add(&fixes, LIR_create_block(LIR_iMOV, src, lh->farg, NULL));
                        lh->farg = x86_64_gnu_nasm_create_tmp(RAX, src, smt, lh->sarg->size);
                    }

                    if (
                        lh->sarg->t != LIR_REGISTER &&
                        (
                            !LIR_is_defined_type(lh->sarg->t) ||
                            lh->farg->dsize == CONF_get_full_bytness()
                        )
                    ) {
                        lir_subject_t* src = x86_64_gnu_nasm_create_tmp(R15, lh->sarg, smt, lh->sarg->size);
                        list_add(&fixes, LIR_create_block(LIR_iMOV, src, lh->sarg, NULL));
                        lh->sarg = x86_64_gnu_nasm_create_tmp(R15, src, smt, lh->sarg->size);
                    }

                    if (lh->sarg->t == LIR_REGISTER) lh->sarg->size = lh->farg->dsize;
                    break;
                }
                case LIR_GDREF: {
                    if (
                        lh->farg->t == LIR_REGISTER && 
                        (
                            lh->sarg->t != LIR_MEMORY     && 
                            lh->sarg->t != LIR_GLVARIABLE &&
                            lh->sarg->t != LIR_VARIABLE
                        )
                    ) break;
                    lir_subject_t* src = x86_64_gnu_nasm_create_tmp(R15, lh->sarg, smt, lh->sarg->size);
                    list_add(&fixes, LIR_create_block(LIR_iMOV, src, lh->sarg, NULL));
                    lir_subject_t* tmp = x86_64_gnu_nasm_create_tmp(R15, lh->farg, smt, lh->farg->size);
                    list_add(&fixes, LIR_create_block(LIR_GDREF, tmp, src, NULL));
                    lh->sarg = tmp;
                    lh->op   = LIR_iMOV;
                    break;
                }
                default: break;
            }

        }

        if (list_size(&fixes)) {
            foreach (lir_block_t* fix, &fixes) {
                if (bb->lmap.entry == lh) bb->lmap.entry = fix;
                LIR_insert_block_before(fix, lh);
            }
        }

        foreach (lir_block_t* fix, &post_fixes) {
            if (bb->lmap.exit == lh) bb->lmap.exit = fix;
            LIR_insert_block_after(fix, lh);
        }

        list_free(&fixes);
        list_free(&post_fixes);
    }

    return 1;
}

typedef struct {
    map_t      block_alignment;
    set_t      broken_funcs;
    cfg_ctx_t* cctx;
} stack_alignment_ctx_t;

static inline int _remember_stack_alignment(cfg_block_t* bb, long alignment, stack_alignment_ctx_t* ctx) {
    long curr_alignment = ALIGN_MOD(alignment, 16);
    long prev_alignment = 0;
    if (map_get(&ctx->block_alignment, bb->id, (void**)&prev_alignment)) {
        return prev_alignment == curr_alignment;
    }

    return map_put(&ctx->block_alignment, bb->id, (void*)curr_alignment);
}

static inline int _is_rsp_adjustment(lir_block_t* lh, lir_operation_t op) {
    return (
        lh && lh->op == op &&
        lh->sarg && lh->sarg->t == LIR_REGISTER && LIR_format_register(lh->sarg->storage.reg.reg, 8) == RSP &&
        lh->targ && lh->targ->t == LIR_CONSTVAL
    );
}

static inline long _rsp_adjustment_value(lir_block_t* lh, lir_operation_t op) {
    if (!_is_rsp_adjustment(lh, op)) return 0;
    return lh->targ->storage.cnst.value;
}

static int _insert_block_before_call(cfg_block_t* bb, lir_block_t* block, lir_block_t* call) {
    if (!block || !call) return 0;
    if (bb->lmap.entry == call) bb->lmap.entry = block;
    return LIR_insert_block_before(block, call);
}

static int _unlink_block(cfg_block_t* bb, lir_block_t* block) {
    if (!bb || !block) return 0;
    if (bb->lmap.entry == block) bb->lmap.entry = block->next;
    if (bb->lmap.exit == block)  bb->lmap.exit = block->prev;
    return LIR_unlink_block(block);
}

static int _insert_slot_swap(cfg_block_t* bb, lir_block_t* call, long a, long b) {
    if (!_insert_block_before_call(
        bb,
        LIR_create_block(LIR_iMOV, LIR_SUBJ_REG(RAX, 8), LIR_SUBJ_OFF(RSP, -(a * 8), 8), NULL),
        call
    )) return 0;

    if (!_insert_block_before_call(
        bb,
        LIR_create_block(LIR_iMOV, LIR_SUBJ_REG(R11, 8), LIR_SUBJ_OFF(RSP, -(b * 8), 8), NULL),
        call
    )) return 0;

    if (!_insert_block_before_call(
        bb,
        LIR_create_block(LIR_iMOV, LIR_SUBJ_OFF(RSP, -(a * 8), 8), LIR_SUBJ_REG(R11, 8), NULL),
        call
    )) return 0;

    return _insert_block_before_call(
        bb,
        LIR_create_block(LIR_iMOV, LIR_SUBJ_OFF(RSP, -(b * 8), 8), LIR_SUBJ_REG(RAX, 8), NULL),
        call
    );
}

static int _insert_stack_arg_reorder(cfg_block_t* bb, lir_block_t* call, long save_bytes, long arg_bytes, long padding_bytes) {
    if (
        padding_bytes &&
        !_insert_block_before_call(
            bb,
            LIR_create_block(LIR_iSUB, LIR_SUBJ_REG(RSP, 8), LIR_SUBJ_REG(RSP, 8), LIR_SUBJ_CONST(padding_bytes)),
            call
        )
    ) return 0;

    long base_slots = save_bytes / 8 + padding_bytes / 8;
    long arg_slots  = arg_bytes / 8;
    for (long arg = 0; arg < arg_slots; arg++) {
        for (long pos = base_slots + arg; pos > arg; pos--) {
            if (!_insert_slot_swap(bb, call, pos, pos - 1)) return 0;
        }
    }

    return 1;
}

static inline int _is_stack_arg_shift_move(lir_block_t* lh) {
    return (
        lh && lh->op == LIR_iMOV &&
        lh->farg && lh->sarg &&
        (
            (lh->farg->t == LIR_REGISTER && LIR_format_register(lh->farg->storage.reg.reg, 8) == RAX && lh->sarg->t == LIR_MEMORY) ||
            (lh->farg->t == LIR_REGISTER && LIR_format_register(lh->farg->storage.reg.reg, 8) == R11 && lh->sarg->t == LIR_MEMORY) ||
            (lh->farg->t == LIR_MEMORY && lh->sarg->t == LIR_REGISTER && LIR_format_register(lh->sarg->storage.reg.reg, 8) == RAX) ||
            (lh->farg->t == LIR_MEMORY && lh->sarg->t == LIR_REGISTER && LIR_format_register(lh->sarg->storage.reg.reg, 8) == R11)
        )
    );
}

static inline int _has_stack_alignment_fix(cfg_block_t* bb, lir_block_t* lh) {
    if (!bb || !lh || lh == bb->lmap.entry || lh == bb->lmap.exit) return 0;
    if (_rsp_adjustment_value(lh->next, LIR_iADD) < 8) return 0;

    lir_block_t* pre = lh->prev;
    while (_is_stack_arg_shift_move(pre)) {
        pre = pre->prev;
    }

    return _rsp_adjustment_value(pre, LIR_iSUB) == 8;
}

static inline int _is_call_arg_save_pop(lir_block_t* lh) {
    if (!lh || lh->op != LIR_POP || !lh->farg || lh->farg->t != LIR_REGISTER) return 0;
    lir_registers_t reg = LIR_format_register(lh->farg->storage.reg.reg, 8);
    lir_registers_t arg_regs[] = { RDI, RSI, RDX, RCX, R8, R9 };
    for (int i = 0; i < (int)(sizeof(arg_regs) / sizeof(arg_regs[0])); i++) {
        if (reg == arg_regs[i]) return 1;
    }
    return 0;
}

static long _post_call_stack_arg_cleanup(lir_block_t* call, long* save_bytes, lir_block_t** cleanup) {
    if (save_bytes) *save_bytes = 0;
    if (cleanup)    *cleanup    = NULL;

    lir_block_t* curr = call ? call->next : NULL;
    while (_is_call_arg_save_pop(curr)) {
        if (save_bytes) *save_bytes += 8;
        curr = curr->next;
    }

    long arg_bytes = _rsp_adjustment_value(curr, LIR_iADD);
    if (arg_bytes && cleanup) *cleanup = curr;
    return arg_bytes;
}

#define IS_REGULAR_FCALL(lh) (lh && (lh->op == LIR_ECLL || lh->op == LIR_FCLL || LIR_is_tailcall(lh)) && lh->farg && lh->farg->t == LIR_FNAME)

static inline int _call_is_abi(lir_block_t* lh, sym_table_t* smt) {
    func_info_t fi;
    return IS_REGULAR_FCALL(lh) && FNTB_get_info_id(lh->farg->storage.str.sid, &fi, &smt->f) && fi.flags.abi;
}

/* If a function has an abi call, and its aligned is broken, we
   mark this function as a broken function.
   Params:
   - `cctx` - CFG context.
   - `smt` - Symtable.
   - `bloren_funcs` - Output set of function to fix. 
       
   Returns 1 if succeed, otherwise will return 0 */
static int _search_for_broken_funcs(cfg_ctx_t* cctx, sym_table_t* smt, set_t* broken_funcs) {
    int changed = 0;
    do {
        changed = 0;
        foreach (cfg_func_t* fb, &cctx->funcs) {
            if (
                !fb->used || 
                set_has(broken_funcs, (void*)fb->f_id)
            ) continue;
            foreach (cfg_block_t* bb, &fb->blocks) {
                iterate_lir_instructions (bb) {
                    if (
                        _call_is_abi(lh, smt) ||
                        (
                            IS_REGULAR_FCALL(lh) &&
                            set_has(broken_funcs, (void*)lh->farg->storage.str.sid)
                        )
                    ) goto _add_broken_func;
                }
            }

            if (0) {
_add_broken_func: {}
                if (!set_add(broken_funcs, (void*)fb->f_id)) return 0;
                changed = 1;
            }
        }
    } while (changed);
    return 1;
}

static cfg_dfs_action_t _validate_stack_alignment(
    cfg_block_t* bb, long pred, long* alignment, stack_alignment_ctx_t* ctx, sym_table_t* smt
) {
    (void)pred;
    if (!_remember_stack_alignment(bb, *alignment, ctx)) return CFG_DFS_STOP;
    lir_block_t* frame = NULL;
    iterate_lir_instructions (bb) {
        switch (lh->op) {
            case LIR_PUSH:             *alignment += 8; break;
            case LIR_POP:              *alignment -= 8; break;
            case LIR_CALL_FRAME_BEGIN: frame = lh;      break;
            case LIR_CALL_FRAME_END: {
                *alignment -= lh->farg->storage.cnst.value;
                frame = NULL;
                break;
            }
            case LIR_iSUB: {
                if (_is_rsp_adjustment(lh, LIR_iSUB)) *alignment += lh->targ->storage.cnst.value;
                break;
            }
            case LIR_iADD: {
                if (_is_rsp_adjustment(lh, LIR_iADD)) *alignment -= lh->targ->storage.cnst.value;
                break;
            }
            case LIR_ECLL:
            case LIR_FCLL: {
                if (
                    !(
                        _call_is_abi(lh, smt) ||
                        (
                            IS_REGULAR_FCALL(lh) &&
                            set_has(&ctx->broken_funcs, (void*)lh->farg->storage.str.sid)
                        )
                    )
                ) break;
                if (frame) {
                    frame->farg->storage.cnst.value = ALIGN_MOD(*alignment, 16) ? 8 : 0;
                    break;
                }
                long save_bytes = 0;
                lir_block_t* cleanup = NULL;
                long arg_bytes = _post_call_stack_arg_cleanup(lh, &save_bytes, &cleanup);
                long padding_bytes = (ALIGN_MOD(*alignment, 16) && !_has_stack_alignment_fix(bb, lh)) ? 8 : 0;
                int reorder_stack_args = save_bytes && arg_bytes;
                if (!padding_bytes && !reorder_stack_args) break;

                long post_bytes = (reorder_stack_args ? arg_bytes : 0) + padding_bytes;
                lir_block_t* post = LIR_create_block(LIR_iADD, LIR_SUBJ_REG(RSP, 8), LIR_SUBJ_REG(RSP, 8), LIR_SUBJ_CONST(post_bytes));
                if (!post) return CFG_DFS_STOP;
                if (bb->lmap.exit == lh) bb->lmap.exit = post;
                if (
                    !_insert_stack_arg_reorder(bb, lh, save_bytes, arg_bytes, padding_bytes) ||
                    !LIR_insert_block_after(post, lh)
                ) return CFG_DFS_STOP;
                if (reorder_stack_args && !_unlink_block(bb, cleanup)) return CFG_DFS_STOP;
                *alignment += padding_bytes;
                break;
            }
            default: break;
        }
    }

    return CFG_DFS_CONTINUE;
}

static int _lower_call_frames(cfg_block_t* bb) {
    long padding = 0;
    iterate_lir_instructions (bb) {
        if (lh->op == LIR_CALL_FRAME_BEGIN) padding = lh->farg->storage.cnst.value;
        else if (lh->op == LIR_CALL_FRAME_END) lh->farg->storage.cnst.value += padding;
        else continue;

        if (!lh->farg->storage.cnst.value) {
            lh->unused = 1;
            continue;
        }

        lir_subject_t* dst = LIR_SUBJ_REG(RSP, 8);
        if (!dst) return 0;
        lir_subject_t* src = LIR_SUBJ_REG(RSP, 8);
        if (!src) {
            LIR_unload_subject(dst);
            return 0;
        }

        lh->op   = lh->op == LIR_CALL_FRAME_BEGIN ? LIR_iSUB : LIR_iADD;
        lh->targ = lh->farg;
        lh->farg = dst;
        lh->sarg = src;
        dst->home = src->home = lh;
    }

    return 1;
}

int x86_64_gnu_nasm_memory_validation(cfg_ctx_t* cctx, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        func_info_t fi;
        if (!FNTB_get_info_id(fb->f_id, &fi, &smt->f)) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            if (!_expand_float_pushpop(bb) || !_validate_size_movs(bb, smt) || !_validate_selected_instuction(bb, smt)) return 0;
            if (fi.flags.naked != 1) continue;
            iterate_lir_instructions (bb) {
                iterate_lir_args (lir_subject_t* s, lh, 0) {
                    if (
                        s->t == LIR_MEMORY && 
                        s->storage.var.base == RBP
                    ) s->storage.var.base = RSP;
                }
            }
        }

    }

    stack_alignment_ctx_t sactx = { .cctx = cctx };
    if (!set_init(&sactx.broken_funcs, SET_NO_CMP)) return 0;
    if (!_search_for_broken_funcs(cctx, smt, &sactx.broken_funcs)) {
        set_free(&sactx.broken_funcs);
        return 0;
    }

    foreach (cfg_func_t* fb, &cctx->funcs) {
        func_info_t fi;
        if (!FNTB_get_info_id(fb->f_id, &fi, &smt->f)) continue;
        if (fi.flags.naked == 1) continue;

        if (!map_init(&sactx.block_alignment, MAP_NO_CMP)) {
            set_free(&sactx.broken_funcs);
            return 0;
        }

        long stack_alignment = fb->lmap.entry->sarg ? ALIGN(fb->lmap.entry->sarg->storage.cnst.value, 16) : 8;
        int stack_alignment_valid = CFG_DFS_WALK_STATE(
            list_get_head(&fb->blocks), long, stack_alignment, _validate_stack_alignment, &sactx, smt
        );

        map_free(&sactx.block_alignment);
        if (!stack_alignment_valid) {
            set_free(&sactx.broken_funcs);
            return 0;
        }
    }

    set_free(&sactx.broken_funcs);
    foreach (cfg_func_t* fb, &cctx->funcs) {
        foreach (cfg_block_t* bb, &fb->blocks) {
            if (!_lower_call_frames(bb)) return 0;
        }
    }

    return 1;
}
#endif
