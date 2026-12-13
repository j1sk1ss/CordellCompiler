#include <csa/hir/hir_walker.h>

/* Init the walker context.
   Params:
       - `ctx` - Walker context.
       - `dctx` - DAG context.
       - `smt` - Symtable.
       - `conf` - Analyzer output configuration.

   Returns 1 if succeeds */
int HIRWLK_init_ctx(hir_walker_t* ctx, dag_ctx_t* dctx, sym_table_t* smt, csa_conf_t conf) {
    str_memset(ctx, 0, sizeof(hir_walker_t));
    map_init(&ctx->definitions, MAP_NO_CMP);
    ctx->smt              = smt;
    ctx->dctx             = dctx;
    ctx->config           = conf;
    ctx->attention        = CONF_get_attention_level();
    ctx->acceptable_level = CONF_get_acceptance_level();
    return list_init(&ctx->visitors);
}

/* Attach a checker to the walker.
   Params:
       - `ctx` - Walker context.
       - `visitor` - Checker descriptor.

   Returns 1 if succeeds */
int HIRWLK_attach_visitor(hir_walker_t* ctx, hir_visitor_t* visitor) {
    if (!ctx || !visitor) return 0;
    if (!CSA_attention_enabled(ctx->attention, visitor->level)) return 1;
    return list_add(&ctx->visitors, visitor);
}

hir_visitor_t* HIRWLK_visitor(hir_walker_t* ctx) {
    return ctx ? ctx->current_visitor : NULL;
}

/* Get an instruction type based on the provided operation type.
   Params:
       - `t` - Operation type.

   Returns an instruction type */
static hir_instruction_type_t _get_instruction_type(hir_operation_t t) {
    switch (t) {
        case HIR_REF:         return REF_INST;
        case HIR_SYSC:        case HIR_FCLL:       case HIR_ECLL:
        case HIR_UFCLL:       return CALL_INST;
        case HIR_STORE_SYSC:  case HIR_STORE_FCLL: case HIR_STORE_ECLL:
        case HIR_STORE_UFCLL: return RET_CALL_INST;
        case HIR_PHI:         return PHI_INST;
        case HIR_IFOP2:       return IF_INST;
        case HIR_LDREF:       return LDREF_INST;
        case HIR_GDREF:       return GDREF_INST;
        case HIR_SETPOS:      return SETPOS_INST;
        case HIR_VARDECL:     return DECL_INST;
        default: {
            if (HIR_is_writeop(t)) return STMT_INST;
            break;
        }
    }

    return UNKNOWN_INST;
}

/* Track traversal state which is shared by all checkers.
   Params:
       - `b` - Current HIR block.
       - `ctx` - Walker context. */
static void _track_state(hir_block_t* b, hir_walker_t* ctx) {
    if (b->op == HIR_SETPOS && b->farg) {
        str_memcpy(&ctx->curr_location, &b->farg->storage.pos, sizeof(file_position_t));
        return;
    }

    if (b->op != HIR_PHI || !b->sarg || !b->targ) return;

    list_t* vars = (list_t*)mm_malloc(sizeof(list_t));
    if (!vars) return;
    list_init(vars);
    set_foreach (int_tuple_t* t, &b->targ->storage.set.h) {
        list_add(vars, (void*)t->y);
    }

    map_put(&ctx->definitions, (long)b->sarg->storage.var.v_id, (void*)vars);
}

/* Dispatch the current instruction to the attached checkers.
   Params:
       - `b` - HIR block.
       - `bb` - CFG block.
       - `ctx` - Walker context.

   Returns -1 if a blocking checker fails, otherwise non-negative. */
static int _dispatch_instruction(hir_block_t* b, cfg_block_t* bb, hir_walker_t* ctx) {
    hir_instruction_type_t type = _get_instruction_type(b->op);
    if (type == UNKNOWN_INST) return 1;

    foreach (hir_visitor_t* v, &ctx->visitors) {
        if (!(v->trg & type)) continue;

        ctx->current_visitor = v;
        if (!v->perform(b, bb, ctx) && v->level == ATTENTION_BLOCK_LEVEL) return -1;
    }

    return 1;
}

/* Perform a recursive walk from a CFG block thru its successors.
   Params:
       - `bb` - CFG block.
       - `ctx` - Walker context.

   Returns -1 if a blocking visitor fails, otherwise non-negative. */
static int _cfg_block_walk(cfg_block_t* bb, hir_walker_t* ctx) {
    if (!bb || !ctx) return 0;
    if (bb->visited) return 1;
    bb->visited = 1;

    iterate_hir_instructions (bb) {
        _track_state(hh, ctx);
        if (_dispatch_instruction(hh, bb, ctx) < 0) return -1;
    }

    set_foreach (cfg_block_t* succ, &bb->succ) {
        if (_cfg_block_walk(succ, ctx) < 0) return -1;
    }

    return 1;
}

/* Perform a recursive walk thru the HIR. This approach follows CFG edges
   from each function entry block, so unreachable blocks are skipped and loops
   are guarded by the block's visited flag.
   Params:
       - `cctx` - CFG context.
       - `ctx` - Walker context.

   Returns 1 on success, otherwise 0 */
static int _cfg_walk(cfg_ctx_t* cctx, hir_walker_t* ctx) {
    if (!cctx || !ctx) return 0;

    foreach (cfg_func_t* fb, &cctx->funcs) {
        foreach (cfg_block_t* bb, &fb->blocks) {
            bb->visited = 0;
        }
    }

    int has_usage_marks = 0;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (fb->used) {
            has_usage_marks = 1;
            break;
        }
    }

    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (has_usage_marks && !fb->used) continue;
        if (_cfg_block_walk(list_get_head(&fb->blocks), ctx) < 0) return -1;
    }

    return 1;
}

int HIRWLK_walk(cfg_ctx_t* cctx, hir_walker_t* ctx) {
    if (!ctx) return 0;

    ctx->cctx = cctx;
    ctx->z3   = Z3A_create(cctx, ctx->smt);

    int res = _cfg_walk(cctx, ctx);

    HIR_CFG_cleanup_navigation(cctx);
    Z3A_unload(ctx->z3);
    ctx->z3 = NULL;
    return res;
}

static int _free_definitions_entry(list_t* l) {
    list_free(l);
    return mm_free(l);
}

int HIRWLK_unload_ctx(hir_walker_t* ctx) {
    map_free_force_op(&ctx->definitions, (int (*)(void*))_free_definitions_entry);
    list_free(&ctx->visitors);
    return 1;
}
