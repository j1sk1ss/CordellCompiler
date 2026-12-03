#include <hir/constfold.h>

/* Register a new parameters list for a function. We need to be sure, that
   all function calls have the same list of arguments.
   Params:
       - `f_id` - Function's ID.
       - `args` - Input parameters.
       - `fcalls` - FUnction calls map.
   
   Returns 1 if registration succeeded, otherwise 0. */
static int _register_params(symbol_id_t f_id, list_t* args, map_t* fcalls) {
    list_t* rargs;
    if (map_get(fcalls, f_id, (void**)&rargs)) {
        hir_subject_t** prev = (hir_subject_t**)list_flatten(rargs);
        hir_subject_t** curr = (hir_subject_t**)list_flatten(args);
        for (int i = 0; i < list_size(rargs); i++) {
            if (
                prev[i] && (i >= list_size(args) || (curr[i] &&
                HIR_hash_subject(prev[i]) != HIR_hash_subject(curr[i])))
            ) list_replace(rargs, prev[i], NULL);
        }

        mm_free(prev);
        mm_free(curr);
    }
    else {
        rargs = (list_t*)mm_malloc(sizeof(list_t));
        if (!rargs) return 0;
        list_init(rargs);
        list_copy(args, rargs);
        map_put(fcalls, f_id, rargs);
    }

    return 1;
}

static symbol_id_t _find_function(hir_subject_t* callee, sym_table_t* smt) {
    if (callee->t == HIR_FNAME) return callee->storage.str.s_id;
    if (!HIR_is_vartype(callee->t)) return NO_SYMBOL_ID;

    symbol_id_t f_id = NO_SYMBOL_ID;
    set_t slaves;
    ALLIAS_get_slaves(callee->storage.var.v_id, &slaves, &smt->m);
    if (set_size(&slaves) == 1) {
        set_foreach (symbol_id_t slave, &slaves) {
            func_info_t fi;
            if (FNTB_get_info_id(slave, &fi, &smt->f)) f_id = fi.id;
        }
    }

    set_free(&slaves);
    return f_id;
}

/* Register a new function call in function call map.
   Params:
       - `cctx` - CFG context.
       - `fcalls` - Function call map.
   
   Returns 1 if succeeds. */
static int _register_fcalls(cfg_ctx_t* cctx, map_t* fcalls, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        if (!fb->used) continue;
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions (bb) {
                switch (hh->op) {
                    case HIR_UFCLL:
                    case HIR_STORE_UFCLL:
                    case HIR_FCLL:
                    case HIR_STORE_FCLL: {
                        symbol_id_t f_id = _find_function(hh->sarg, smt);
                        if (
                            f_id == NO_SYMBOL_ID ||
                            !_register_params(f_id, &hh->targ->storage.list.h, fcalls)
                        ) return 0;
                        break;
                    }
                    default: break;
                }
            }
        }
    }

    return 1;
}

/* Extract defined value form a subject.
   Params:
       - `s` - Subject for extraction.
       - `smt` - Symtable.
       - `val` - Output location.
   
   Returns 1 on success, otherwise 0. */
static int _extract_variable_value(hir_subject_t* s, sym_table_t* smt, long* val) {
    if (HIR_is_float(s->t) && !s->ptr) return 0;
    switch (HIR_is_defined_type(s->t)) {
        case 1: *val = s->storage.num.value->to_llong(s->storage.num.value); return 1;
        case 2: *val = s->storage.cnst.value;                                return 1;
        default: break;
    }

    if (HIR_is_vartype(s->t)) {
        variable_info_t vi;
        if (VRTB_get_info_id(s->storage.var.v_id, &vi, &smt->v) && !vi.vmi.vlatile && vi.vdi.defined == DEFINED_VARIABLE) {
            *val = vi.vdi.definition;
            return 1;
        }
    }

    return 0;
}

/* Propagate parameters and replace the load arguments with the defined value.
   Params:
       - `cctx` - CFG context.
       - `smt` - Symtable.
       - `fcalls` - Function call map.
   
   Returns 1 if the function propagated something, otherwise 0. */
static int _propagate_params(cfg_ctx_t* cctx, sym_table_t* smt, map_t* fcalls) {
    int changed = 0;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        list_t* rargs;
        if (!map_get(fcalls, fb->f_id, (void**)&rargs)) continue;

        int param_index = 0;
        void** registered_params = list_flatten(rargs);
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions_all (bb) {
                variable_info_t vi;
                if (hh->op != HIR_FARGLD) continue;
                if (HIR_is_float(hh->farg->t) && !hh->farg->ptr) {
                    param_index++;
                    continue;
                }
                if (
                    param_index + 1 < list_size(rargs)                         &&
                    VRTB_get_info_id(hh->farg->storage.var.v_id, &vi, &smt->v) &&
                    !vi.vmi.vlatile                                            &&
                    vi.vdi.defined != DEFINED_VARIABLE
                ) {
                    long value = 0;
                    hir_subject_t* folded = (hir_subject_t*)registered_params[param_index];
                    if (folded && _extract_variable_value(folded, smt, &value)) {
                        HIR_unload_subject(hh->sarg);
                        hh->sarg = HIR_SUBJ_CONST(value);
                        changed = VRTB_update_definition(hh->farg->storage.var.v_id, value, NO_SYMBOL_ID, &smt->v, 0) || changed;
                    }
                }

                param_index++;
            }
        }

        mm_free(registered_params);
    }

    return changed;
}

/* Unload function call map.
   Params:
       - `l` - Entry list.
   
   Returns 1 if succeeds. */
static int _unload_fcalls(list_t* l) {
    list_free(l);
    return mm_free(l);
}

int HIR_sparse_const_funcall_propagation(cfg_ctx_t* cctx, sym_table_t* smt) {
    map_t fcalls;
    map_init(&fcalls, MAP_NO_CMP);
    int res = _register_fcalls(cctx, &fcalls, smt) && _propagate_params(cctx, smt, &fcalls);
    map_free_force_op(&fcalls, (int (*)(void*))_unload_fcalls);
    return res;
}

/* Collect and register function's return if the function has single return,
   and it has a return in general.
   Params:
       - `cctx` - CFG context.
       - `frets` - Function returns map.
   
   Returns 1 if succeeds. */
static int _collect_frets(cfg_ctx_t* cctx, map_t* frets) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        list_t ret_blocks;
        list_init(&ret_blocks);

        int entry = 1;
        foreach (cfg_block_t* bb, &fb->blocks) {
            if (!set_size(&bb->succ) && (set_size(&bb->pred) || entry)) {
                list_add(&ret_blocks, bb);
            }

            entry = 0;
        }
        
        if (list_size(&ret_blocks) == 1) {
            cfg_block_t* rblock = (cfg_block_t*)ret_blocks.h->data; 
            if (rblock->hmap.exit->op == HIR_FRET) { 
                map_put(frets, fb->f_id, rblock->hmap.exit->farg);
            }
        }

        list_free(&ret_blocks);
    }

    return 1;
}

/* If there is a defined return, we can replace a function call of the function
   with its defined return.
   Params:
       - `cctx` - CFG context.
       - `smt` - Symtable.
       - `frets` - Function returns map.
   
   Returns 1 if it changed something, otherwise 0. */
static int _propagate_frets(cfg_ctx_t* cctx, sym_table_t* smt, map_t* frets) {
    int changed = 0;
    foreach (cfg_func_t* fb, &cctx->funcs) {
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions (bb) {
                if (HIR_is_ret_funccall(hh->op)) {
                    hir_subject_t* ret;
                    if (
                        map_get(frets, hh->sarg->storage.str.s_id, (void**)&ret) && 
                        (HIR_is_vartype(ret->t) || HIR_is_defined_type(ret->t))
                    ) { 
                        long value = 0;
                        if (_extract_variable_value(ret, smt, &value)) {
                            changed = VRTB_update_definition(hh->farg->storage.var.v_id, value, NO_SYMBOL_ID, &smt->v, 0) || changed;
                        }
                    }
                }
            }
        }
    }

    return changed;
}

int HIR_sparce_const_fret_propagation(cfg_ctx_t* cctx, sym_table_t* smt) {
    map_t frets;
    map_init(&frets, MAP_NO_CMP);
    _collect_frets(cctx, &frets);
    int res = _propagate_frets(cctx, smt, &frets);
    map_free(&frets);
    return res;
}
