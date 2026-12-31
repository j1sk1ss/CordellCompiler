#ifndef CPL_DISABLE_X86_64_MACHO_NASM
#include <lir/selector/x86_64_macho_nasm.h>

#define XMM_COUNT 8

typedef struct {
    cfg_block_t*    bb;
    lir_block_t*    pos;
    lir_registers_t sp;
    int             word;
    int             stack_bytes;
    int             keep_bytes;
    int             preserve_flags;
    int             saved_xmm[XMM_COUNT];
} float_fix_t;

static void _emit(float_fix_t* ctx, lir_operation_t op, lir_subject_t* a, lir_subject_t* b, lir_subject_t* c) {
    if (a && a->home)                       a = LIR_copy_subject(a);
    if (b && (b->home || b == a))           b = LIR_copy_subject(b);
    if (c && (c->home || c == a || c == b)) c = LIR_copy_subject(c);
    if (op == LIR_fMOV || op == LIR_fMVf) op = a->size == 4 ? LIR_MOVSS : LIR_MOVSD;
    lir_block_t* inst = LIR_create_block(op, a, b, c);
    if (ctx->bb->lmap.entry == ctx->pos) ctx->bb->lmap.entry = inst;
    LIR_insert_block_before(inst, ctx->pos);
}

static void _adjust_stack(float_fix_t* ctx, int bytes) {
    if (ctx->preserve_flags) _emit(ctx, LIR_REF, LIR_SUBJ_REG(ctx->sp, ctx->word), LIR_SUBJ_OFF(ctx->sp, bytes, ctx->word), NULL);
    else _emit(
        ctx, bytes > 0 ? LIR_iSUB : LIR_iADD,
        LIR_SUBJ_REG(ctx->sp, ctx->word), LIR_SUBJ_REG(ctx->sp, ctx->word), LIR_SUBJ_CONST(ABS(bytes))
    );

    ctx->stack_bytes += bytes;
}

static inline int _is_xmm(lir_subject_t* s) {
    return s && s->t == LIR_REGISTER && LIR_is_xmm_register(s->storage.reg.reg);
}

static inline int _is_memory(lir_subject_t* s) {
    return s && (s->t == LIR_MEMORY || s->t == LIR_GLVARIABLE);
}

static lir_subject_t* _operand(float_fix_t* ctx, lir_subject_t* s) {
    lir_subject_t* copy = LIR_copy_subject(s);
    if (copy->t == LIR_MEMORY && copy->storage.var.base == ctx->sp) copy->storage.var.offset -= ctx->stack_bytes;
    return copy;
}

static int _uses_xmm(lir_block_t* pos, lir_registers_t reg) {
    iterate_lir_args (lir_subject_t* s, pos, 0) {
        if (_is_xmm(s) && s->storage.reg.reg == reg) return 1;
    }

    return 0;
}

static lir_subject_t* _scratch(float_fix_t* ctx, int size) {
    for (int i = XMM_COUNT - 1; i >= 0; i--) {
        lir_registers_t reg = (lir_registers_t)(XMM0 + i);
        if (ctx->saved_xmm[i] || _uses_xmm(ctx->pos, reg)) continue;

        _adjust_stack(ctx, 16);
        _emit(ctx, LIR_MOVDQU, LIR_SUBJ_OFF(ctx->sp, 0, 16), LIR_SUBJ_REG(reg, 16), NULL);
        ctx->saved_xmm[i] = ctx->stack_bytes;
        return LIR_SUBJ_REG(reg, size);
    }

    return NULL;
}

static lir_subject_t* _push_bits(float_fix_t* ctx, unsigned long long bits, int size) {
    _adjust_stack(ctx, 16);
    _emit(ctx, LIR_iMOV, LIR_SUBJ_OFF(ctx->sp, 0, 4), LIR_SUBJ_CONST((unsigned int)bits), NULL);
    if (size == 8) _emit(ctx, LIR_iMOV, LIR_SUBJ_OFF(ctx->sp, -4, 4), LIR_SUBJ_CONST((unsigned int)(bits >> 32)), NULL);
    return LIR_SUBJ_OFF(ctx->sp, 0, size);
}

static void _literal(float_fix_t* ctx, lir_subject_t* dst, unsigned long long bits, int size) {
    _emit(ctx, LIR_fMOV, dst, _push_bits(ctx, bits, size), NULL);
    _adjust_stack(ctx, -16);
}

static lir_subject_t* _operand_or_literal(float_fix_t* ctx, lir_subject_t* s, int size) {
    if (!LIR_is_defined_type(s->t)) return _operand(ctx, s);

    lir_subject_t* reg = _scratch(ctx, size);
    unsigned long long bits = LIR_get_constant_value(s);
    if (size == 4 && s->t == LIR_NUMBER && s->storage.num.is_float && s->size != size) bits = LIR_format_float_bits(bits, size);
    _literal(ctx, reg, bits, size);
    return reg;
}

static void _move(float_fix_t* ctx, lir_subject_t* dst, lir_subject_t* src) {
    if (LIR_is_defined_type(src->t)) {
        unsigned long long bits = LIR_get_constant_value(src);
        if (_is_xmm(dst)) {
            _literal(ctx, dst, bits, src->size);
            return;
        }

        lir_subject_t* tmp = _scratch(ctx, src->size);
        _literal(ctx, tmp, bits, src->size);
        _emit(ctx, LIR_fMOV, _operand(ctx, dst), tmp, NULL);
        return;
    }

    if (!_is_memory(dst) || !_is_memory(src)) {
        _emit(ctx, LIR_fMOV, _operand(ctx, dst), _operand(ctx, src), NULL);
        return;
    }

    lir_subject_t* tmp = _scratch(ctx, dst->size);
    _emit(ctx, LIR_fMOV, tmp, _operand(ctx, src), NULL);
    _emit(ctx, LIR_fMOV, _operand(ctx, dst), tmp, NULL);
}

static lir_subject_t* _xmm_operand(float_fix_t* ctx, lir_subject_t* s) {
    if (_is_xmm(s)) return LIR_copy_subject(s);

    lir_subject_t* reg = _scratch(ctx, s->size);
    _move(ctx, reg, s);
    return reg;
}

static void _restore(float_fix_t* ctx) {
    for (int i = 0; i < XMM_COUNT; i++) {
        if (!ctx->saved_xmm[i]) continue;
        _emit(ctx, LIR_MOVDQU, LIR_SUBJ_REG(XMM0 + i, 16), LIR_SUBJ_OFF(ctx->sp, ctx->saved_xmm[i] - ctx->stack_bytes, 16), NULL);
    }

    if (ctx->stack_bytes != ctx->keep_bytes) _adjust_stack(ctx, ctx->keep_bytes - ctx->stack_bytes);
}

static void _fix_starg(float_fix_t* ctx, lir_block_t* block) {
    lir_subject_t* dst = block->farg;
    int size = MAX(ctx->word, dst->size);
    _adjust_stack(ctx, size);

    lir_subject_t* slot = LIR_SUBJ_OFF(ctx->sp, size, dst->size);
    _move(ctx, slot, dst);
    LIR_unload_subject(slot);
    ctx->keep_bytes = size;
}

static void _fix_dref(float_fix_t* ctx, lir_block_t* block) {
    int store              = block->op == LIR_fLDREF;
    lir_subject_t* address = store ? block->farg : block->sarg;
    lir_subject_t* value   = store ? block->sarg : block->farg;
    lir_registers_t base   = address->t == LIR_REGISTER ? address->storage.reg.reg : R15;
    if (address->t != LIR_REGISTER) _emit(ctx, LIR_iMOV, LIR_SUBJ_REG(base, ctx->word), _operand(ctx, address), NULL);

    lir_subject_t* memory = LIR_SUBJ_OFF(base, 0, value->size);
    if (store) _move(ctx, memory, value);
    else _move(ctx, value, memory);
    LIR_unload_subject(memory);
}

static void _fix_neg(float_fix_t* ctx, lir_block_t* block) {
    lir_subject_t* dst   = block->farg;
    lir_subject_t* value = _is_xmm(dst) ? LIR_copy_subject(dst) : _scratch(ctx, dst->size);
    lir_subject_t* mask  = _scratch(ctx, dst->size);
    _move(ctx, value, block->sarg);
    _literal(ctx, mask, dst->size == 4 ? 0x80000000ULL : 0x8000000000000000ULL, dst->size);
    _emit(ctx, LIR_XORPS, value, mask, NULL);
    if (!_is_xmm(dst)) _move(ctx, dst, value);
}

static void _fix_arithmetic(float_fix_t* ctx, lir_block_t* block) {
    lir_subject_t* dst  = block->farg;
    lir_subject_t* src  = block->sarg;
    lir_subject_t* left = _xmm_operand(ctx, src);

    _emit(ctx, block->op, left, left, _operand_or_literal(ctx, block->targ, src->size));
    if (!LIR_subj_equals(dst, left)) _move(ctx, dst, left);
}

static void _fix_compare(float_fix_t* ctx, lir_block_t* block) {
    lir_subject_t* dst  = block->farg;
    lir_subject_t* left = _xmm_operand(ctx, dst);

    _emit(ctx, block->op, left, _operand_or_literal(ctx, block->sarg, dst->size), NULL);
    ctx->preserve_flags = 1;
}

static void _fix_convert(float_fix_t* ctx, lir_block_t* block) {
    lir_subject_t* dst = block->farg;
    lir_subject_t* src = block->sarg;
    int to_int = block->op == LIR_CVTTSS2SI || block->op == LIR_CVTTSD2SI;

    lir_subject_t* input;
    if (!LIR_is_defined_type(src->t)) input = _operand(ctx, src);
    else {
        unsigned long long bits = LIR_get_constant_value(src);
        if (block->op == LIR_CVTSI2SS || block->op == LIR_CVTSI2SD) input = _push_bits(ctx, bits, MIN(ctx->word, MAX(4, src->size)));
        else {
            input = _scratch(ctx, src->size);
            _literal(ctx, input, bits, src->size);
        }
    }

    lir_subject_t* output = dst;
    if (to_int && (dst->t != LIR_REGISTER || dst->size < 4)) output = LIR_SUBJ_REG(R15, MAX(4, dst->size));
    else if (!to_int && !_is_xmm(dst)) output = _scratch(ctx, dst->size);

    _emit(ctx, block->op, output, input, NULL);
    if (output == dst) return;

    if (!to_int) {
        _move(ctx, dst, output);
        return;
    }

    lir_subject_t* narrowed = LIR_copy_subject(output);
    narrowed->size = dst->size;
    _emit(ctx, LIR_iMOV, _operand(ctx, dst), narrowed, NULL);
}

int x86_64_macho_nasm_validate_float(cfg_block_t* bb, lir_block_t* block) {
    float_fix_t ctx = { .bb = bb, .pos = block, .word = CONF_get_full_bytness(), .sp = RSP };
    switch (block->op) {
        case LIR_fMOV: case LIR_fMVf:           _move(&ctx, block->farg, block->sarg); break;
        case LIR_fSTARG:                        _fix_starg(&ctx, block);               break;
        case LIR_fGDREF: case LIR_fLDREF:       _fix_dref(&ctx, block);                break;
        case LIR_fNEG:                          _fix_neg(&ctx, block);                 break;
        case LIR_ADDSS: case LIR_ADDSD:
        case LIR_SUBSS: case LIR_SUBSD:
        case LIR_MULSS: case LIR_MULSD:
        case LIR_DIVSS: case LIR_DIVSD:         _fix_arithmetic(&ctx, block);          break;
        case LIR_UCOMISS: case LIR_UCOMISD:     _fix_compare(&ctx, block);             break;
        case LIR_CVTSI2SS: case LIR_CVTSI2SD:
        case LIR_CVTSS2SD: case LIR_CVTSD2SS:
        case LIR_CVTTSS2SI: case LIR_CVTTSD2SI: _fix_convert(&ctx, block);             break;
        default:                                return 0;
    }

    _restore(&ctx);
    block->unused = 1;
    return 1;
}
#endif
