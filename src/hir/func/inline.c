#include <hir/func.h>

static hir_subject_t* _copy_label_instance(hir_subject_t* label) {
    if (!label) return NULL;
    hir_subject_t* copy = HIR_SUBJ_LABEL();
    if (copy) copy->id = label->id;
    return copy;
}

static hir_subject_t* _copy_inline_label(hir_subject_t* old, map_t* label_map) {
    if (!old || !label_map) return HIR_copy_subject(old);
    hir_subject_t* label = NULL;
    if (!map_get(label_map, old->id, (void**)&label)) {
        label = HIR_SUBJ_LABEL();
        if (!label || !map_put(label_map, old->id, label)) return NULL;
    }

    return _copy_label_instance(label);
}

static symbol_id_t _copy_inline_tmp_id(symbol_id_t old_id, map_t* var_map, map_t* label_map, sym_table_t* smt) {
    void* mapped = NULL;
    if (map_get(var_map, old_id, &mapped)) return (symbol_id_t)mapped;

    variable_info_t vi;
    if (!VRTB_get_info_id(old_id, &vi, &smt->v)) return old_id;

    array_info_t ai;
    int array = ARTB_get_info(old_id, &ai, &smt->a);
    array_elem_info_t* first = array ? list_get_head(&ai.elems) : NULL;
    int table = first && first->t == ARRAY_ELEM_LABEL_TYPE;
    if (vi.vfs.glob && !table) return old_id;

    symbol_id_t new_id = table ? VRTB_add_info(NULL, vi.type, vi.s_id, vi.vfs, &smt->v) : VRTB_add_copy(&vi, &smt->v);
    if (new_id == NO_SYMBOL_ID) return old_id;

    if (array) {
        ARTB_add_copy(new_id, &ai, &smt->a);
        if (table) {
            ARTB_get_info(new_id, &ai, &smt->a);
            foreach (array_elem_info_t* elem, &ai.elems) {
                hir_subject_t old = { .t = HIR_LABEL, .id = elem->s.value };
                hir_subject_t* label = _copy_inline_label(&old, label_map);
                elem->s.value = label->id;
                HIR_unload_subject(label);
            }
            
            string_t* section = SCTB_get_section_name(old_id, SECTION_ELEMENT_VARIABLE, &smt->c);
            if (section) SCTB_add_to_section(section, FIELD_NO_CHANGE, new_id, SECTION_ELEMENT_VARIABLE, &smt->c);
        }
    }

    map_put(var_map, old_id, (void*)new_id);
    return new_id;
}

static hir_subject_t* _copy_inline_subject(hir_subject_t* s, map_t* var_map, map_t* label_map, sym_table_t* smt) {
    if (!s) return NULL;
    if (s->t == HIR_LABEL) return _copy_inline_label(s, label_map);
    if (s->t == HIR_ARGLIST) {
        hir_subject_t* copy = HIR_SUBJ_LIST();
        if (!copy) return NULL;
        foreach (hir_subject_t* arg, &s->storage.list.h) {
            list_add(&copy->storage.list.h, _copy_inline_subject(arg, var_map, label_map, smt));
        }

        return copy;
    }

    hir_subject_t* copy = HIR_copy_subject(s);
    if (copy && HIR_is_vartype(copy->t) && (HIR_is_tmptype(copy->t) || copy->t == HIR_GLBVARARR)) {
        copy->storage.var.v_id = _copy_inline_tmp_id(copy->storage.var.v_id, var_map, label_map, smt);
    }

    return copy;
}

static hir_block_t* _copy_inline_block(hir_block_t* b, map_t* var_map, map_t* label_map, sym_table_t* smt) {
    return HIR_create_block(
        b->op,
        _copy_inline_subject(b->farg, var_map, label_map, smt),
        _copy_inline_subject(b->sarg, var_map, label_map, smt),
        _copy_inline_subject(b->targ, var_map, label_map, smt)
    );
}

/* Replace function argument pushing with the argument assigning.
Params:
    - `f` - Current function.
    - `args` - Function's argument list.
    - `pos` - Current position in the HIR.
              Note: This is the point, where inline must start.

Returns 1 if succeeds. */
static int _inline_arguments(cfg_func_t* f, list_t* args, hir_block_t* pos, map_t* var_map, sym_table_t* smt) {
    int index = 0, size = list_size(args);
    hir_subject_t** args_flatten = (hir_subject_t**)list_flatten(args);
    if (!args_flatten) return 0;

    foreach (cfg_block_t* bb, &f->blocks) {
        iterate_hir_instructions (bb) {
            if (index >= size) break;
            if (hh->op == HIR_FARGLD) {
                hir_block_t* copy = _copy_inline_block(hh, var_map, NULL, smt);
                HIR_unload_subject(copy->sarg);
                HIR_unload_subject(copy->targ);
                copy->op   = HIR_STORE;
                copy->sarg = HIR_copy_subject(args_flatten[index++]);
                copy->targ = NULL;
                HIR_insert_block_before(copy, pos);
            }
        }
    }

    mm_free(args_flatten);
    return 1;
}

/* Insert function body into the source HIR position.
Params:
    - `f` - Current function.
    - `result_vid` - The result variable ID in the symtable.
                    Note: It can be NO_SYMBOL_ID, if there is
                          no expected output in the source code.
    - `pos` - Current position in the HIR.
              Note: This is the point, where inline must start.

Returns 1 if succeeds. */
static int _inline_function(cfg_func_t* f, symbol_id_t result_vid, hir_block_t* pos, map_t* var_map, map_t* label_map, sym_table_t* smt) {
    variable_info_t result_vi;
    int has_result = result_vid != NO_SYMBOL_ID && VRTB_get_info_id(result_vid, &result_vi, &smt->v);
    hir_block_t* hh = HIR_FUNC_get_next(NULL, f, NULL, 0);
    while (hh && hh->op != HIR_MKSCOPE) hh = HIR_FUNC_get_next(hh, f, NULL, 1);
    hh = HIR_FUNC_get_next(hh, f, NULL, 1);
    while (hh && hh->op != HIR_MKSCOPE) hh = HIR_FUNC_get_next(hh, f, NULL, 1);

    /* Basic instruction copy without label track
       - Will copy only instruction and variables
       - Will preserve old labels */
    int scopes = -1;
    hir_subject_t* exit_label = HIR_SUBJ_LABEL();
    while (hh && hh->op != HIR_FEND) {
        hir_block_t *nblock = NULL, *rlb = NULL;
        if (!hh->unused) {
            nblock = _copy_inline_block(hh, var_map, label_map, smt);
            switch (hh->op) {
                case HIR_MKSCOPE: {
                    if (scopes++ < 0) goto _skip_instruction;
                    break;
                }
                case HIR_ENDSCOPE: {
                    if (--scopes < 0) goto _skip_instruction;
                    break;
                }
                case HIR_FRET: {
                    rlb = HIR_create_block(HIR_JMP, _copy_label_instance(exit_label), NULL, NULL);
                    if (!has_result) goto _skip_instruction;
                    else {
                        hir_subject_t* ret = nblock->farg;
                        nblock->op   = HIR_STORE;
                        HIR_unload_subject(nblock->sarg);
                        nblock->sarg = ret;
                        nblock->farg = HIR_SUBJ_STKVAR(result_vid, HIR_get_stktype(&result_vi), result_vi.vfs.ptr);
                    }
                }
                default: break;
            }
        }

        if (nblock) {
            HIR_insert_block_before(nblock, pos);
        }
        else {
_skip_instruction: {}
            HIR_unload_blocks(nblock);
        }

        if (rlb) {
            HIR_insert_block_before(rlb, pos);
            rlb = NULL;
        }

        hh = HIR_FUNC_get_next(hh, f, NULL, 1);
    }

    HIR_insert_block_before(HIR_create_block(HIR_MKLB, _copy_label_instance(exit_label), NULL, NULL), pos);
    if (
        has_result &&
        pos && pos->farg &&
        HIR_is_vartype(pos->farg->t)
    ) {
        HIR_insert_block_before(
            HIR_create_block(
                HIR_STORE,
                HIR_copy_subject(pos->farg),
                HIR_SUBJ_STKVAR(result_vid, HIR_get_stktype(&result_vi), result_vi.vfs.ptr),
                NULL
            ),
            pos
        );
    }

    HIR_unload_subject(exit_label);
    return 1;
}

/* Find loop where the input bb is present.
Params:
    - `loops` - Current list of loops.
    - `bb` - The target base block.

Returns a loop node where the base block is present. */
static loop_node_t* _find_loop(list_t* loops, cfg_block_t* bb) {
    foreach (loop_node_t* ln, loops) {
        loop_node_t* found = _find_loop(&ln->children, bb);
        if (found) return found;
    }

    foreach (loop_node_t* ln, loops) {
        if (set_has(&ln->blocks, bb)) return ln;
    }

    return NULL;
}

typedef struct {
    struct { /* Information about a function        */
        int     loop_count;     /* Loops count                                             */
        int     loop_nested;    /* Max depth for a loop nested size                        */
        int     bb_size;        /* The source function size in base blocks                 */
        int     hir_size;       /* The source function size in hir blocks                  */
        int     funccals;       /* Count of funcalls in the function                       */
        int     syscalls;       /* Count of syscalls in the function                       */
        char    has_inline_mod; /* Whether the function has or not an inline modifier      */
        char    has_sideeff;    /* Whether the function has a syscall, memmory, etc.       */
        int     ifs_count;      /* How many ifs in the functions                           */
        int     returns_count;  /* How many returns in the function                        */
        int     params_count;   /* How many parameters in the function's signature         */
        char    is_void_ret;    /* Whether the function returns void                       */
        int     var_decls;      /* How many variable were declared in a function           */
        struct {
            int cparams_count;  /* How many constant params in the function's signature    */
            int node_count;     /* How many AST nodes in a function                        */
        } ast;
    } src_info;
    struct { /* Information about the dest location */
        int     loop_nested;    /* If it in a loop, is it a nested loop? And how deep?     */
        int     loop_size_bb;   /* If it in a loop, how big is it (in bb)?                 */
        int     loop_size_hir;  /* If it in a loop, how big is it (in hir)?                */
        int     func_count;     /* How many functions in the past and in the further code? */
        int     near_break;     /* Distance to nearest 'break' statement or -1             */
        char    is_dom;         /* Is this function will go to one of the branches?        */
        char    is_start;       /* Is this is a start function?                            */
        int     params_count;   /* How mny parameters in the function's signature          */
    } dst_info;
    struct {
        char    in_same_file;   /* Whether functions in the same file                      */
        char    in_same_dir;    /* Whether functions in the same directory                 */
        int     distance;       /* Distance beetween twp files                             */
    } general_info;
} inline_candidate_info_t;

/* How many commands between the 'pos' command and a break command?
Params:
    - `pos` - Current HIR block position.
              Note: Initialy must be the 'NULL' value.
    - `ibb` - Initial base block.

Returns how many commands. */
static int _find_nearest_break(hir_block_t* pos, cfg_block_t* ibb) {
    set_t visited;
    set_init(&visited, SET_NO_CMP);

    queue_t blocks;
    queue_init(&blocks);
    queue_push(&blocks, inttuple_create((long)ibb, 0));

    int_tuple_t* tpl;
    while (queue_pop(&blocks, (void**)&tpl)) {
        cfg_block_t* block = (cfg_block_t*)((void*)tpl->x);
        int block_size = tpl->y;
        set_add(&visited, block);
        inttuple_free(tpl);

        hir_block_t* hh = HIR_get_next(pos ? pos : block->hmap.entry, block->hmap.exit, 0);
        pos = NULL;
        while (hh) {
            block_size++;
            if (hh->op == HIR_BREAK) {
                queue_free_force(&blocks);
                set_free(&visited);
                return block_size;
            }

            hh = HIR_get_next(hh, block->hmap.exit, 1);
        }

        set_foreach (cfg_block_t* succ, &block->succ) {
            if (!set_has(&visited, succ)) queue_push(&blocks, inttuple_create((long)succ, block_size));
        }
    }

    queue_free(&blocks);
    set_free(&visited);
    return -1;
}

/* Find the first source position emitted inside a function.
Params:
    - `f` - Function CFG.

Returns pointer to the first stored file position, or NULL if none exists. */
static file_position_t* _find_first_pos(cfg_func_t* f) {
    foreach (cfg_block_t* bb, &f->blocks) {
        iterate_hir_instructions (bb) {
            if (hh->op == HIR_SETPOS) return &hh->farg->storage.pos;
        }
    }

    return NULL;
}

/* Count parameters declared in a function signature.
Params:
    - `f` - Function CFG.
    - `smt` - Symtable.

Returns parameter count, or 0 if function metadata is unavailable. */
static inline int _count_params(cfg_func_t* f, sym_table_t* smt) {
    func_info_t fi;
    if (!FNTB_get_info_id(f->f_id, &fi, &smt->f) || !fi.args) return 0;
    return list_size(&fi.args->scope_node.body);
}

/* Count how many declarations in a function
Params:
    - `fb` - Function from CFG context.

Return count of loca variables. */
static int _count_local_variables(cfg_func_t* fb) {
    int count = 0;
    foreach (cfg_block_t* bb, &fb->blocks) {
        iterate_hir_instructions (bb) {
            if (hh->op == HIR_VARDECL) count++;
        }
    }

    return count;
}

static int _count_ast_node_count(ast_node_t* nd);

static int _count_ast_child(ast_node_t* child, int* result) {
    *result += _count_ast_node_count(child);
    return 1;
}

static int _count_ast_node_count(ast_node_t* nd) {
    if (!nd) return 0;
    int result = 1;
    AST_visit_node(nd, _count_ast_child, &result);
    return result;
}

/* Collect essential information for inline candidate decisiion.
Params:
    - `f` - Target function to inline.
    - `pos` - BB position for inline.
    - `hpos` - HIR position for inline.
    - `lctx` - Loops context.
    - `info` - Output information.

Returns 1 if succeeds. */
static int _collect_information(
    cfg_func_t* f, cfg_block_t* pos, hir_block_t* hpos, 
    list_t* src_floops, list_t* dst_floops, 
    inline_candidate_info_t* info, sym_table_t* smt
) {
    loop_node_t* loop = _find_loop(dst_floops, pos);
    if (loop) {
        info->dst_info.loop_size_bb = set_size(&loop->blocks);
        info->dst_info.loop_nested  = HIR_LTREE_nested_count(loop);
        info->dst_info.near_break   = _find_nearest_break(hpos, pos);
    }

    file_position_t *src_pos = _find_first_pos(f), *dst_pos = _find_first_pos(pos->pfunc);
    if (
        src_pos && dst_pos &&
        src_pos->file && dst_pos->file
    ) {
        info->general_info.in_same_file = is_same_file(src_pos->file, dst_pos->file);
        info->general_info.in_same_dir  = is_same_dir(src_pos->file, dst_pos->file);
        info->general_info.distance     = get_dir_distance(src_pos->file, dst_pos->file);
    }

    info->dst_info.params_count = _count_params(pos->pfunc, smt);
    info->src_info.params_count = _count_params(f, smt);
    
    info->src_info.loop_nested = 0;
    foreach (loop_node_t* l, src_floops) {
        info->src_info.loop_nested = MAX(info->src_info.loop_nested, HIR_LTREE_nested_count(l));
    }
    
    info->src_info.loop_count = list_size(src_floops);
    info->src_info.bb_size    = list_size(&f->blocks);
    foreach (cfg_block_t* bb, &f->blocks) {
        info->src_info.hir_size += HIR_CFG_count_blocks_in_bb(bb, 0);
        iterate_hir_instructions (bb) {
            if (
                hh->op == HIR_FRET || 
                hh->op == HIR_EXITOP
            ) info->src_info.returns_count++;
            if (hh->op == HIR_IFOP2) info->src_info.ifs_count++;
            if (HIR_is_funccall(hh->op)) info->src_info.funccals++;
            if (
                hh->op == HIR_SYSC || 
                hh->op == HIR_STORE_SYSC
            ) info->src_info.syscalls++; 
            if (hh->op == HIR_LDREF) info->src_info.has_sideeff = 1;
        }
        if (info->src_info.syscalls) info->src_info.has_sideeff = 1;
    }
    
    info->src_info.var_decls = _count_local_variables(f);

    func_info_t fi;
    // Destination function info
    if (FNTB_get_info_id(pos->pfunc->f_id, &fi, &smt->f)) {
        info->dst_info.is_start = fi.flags.entry;
    }
    
    // inlined function info
    if (FNTB_get_info_id(f->f_id, &fi, &smt->f)) {
        if (
            fi.rtype && 
            fi.rtype->t->t_type == I0_TYPE_TOKEN && !fi.rtype->t->flags.ptr
        ) info->src_info.is_void_ret = 1;
        if (fi.flags.inln == SOFT_YES_INLINE) info->src_info.has_inline_mod = 1;
        info->src_info.ast.node_count = _count_ast_node_count(fi.ast_root);
    }

    return 1;
}

/* Heuristic function for evaluating an inline candidate.
Note 1: If this function returns 1 - the provided function
        can be inlined.
Note 2: This function collects the following information about
        a function:
        - The function size:
            - Base blocks count.
            - HIR blocks count.
        - The function loop tree:
            - Loop tree size.
            - Max nexted loop.
            - The destination loop size.
        - The source position position:
            - Nested loop count.
            - If this a start function.
        - If the target position in a loop, is there a break statement
          near to the position?
        - Is the function is dominated by entry?
Params:
    - `f` - CFG inline candidate function.
    - `pos` - Source BB position.
    - `hpos` - Source HIR position.
    - `lctx` - Source block loop environment.

Returns 1 if the provided function can be inlined. */
static int _inline_candidate(
    cfg_func_t* f, cfg_block_t* pos, hir_block_t* hpos, ltree_ctx_t* lctx, sym_table_t* smt, int (*checker)(int*, int)
) {
    if (!f || !pos || !lctx) return 0;
    inline_candidate_info_t iinfo = { 0 };

    list_t *src_floops, *dst_floops;
    if (!map_get(&lctx->lmap, f->f_id, (void**)&src_floops)) return 0;
    if (!map_get(&lctx->lmap, pos->pfunc->f_id, (void**)&dst_floops)) return 0;

    _collect_information(f, pos, hpos, src_floops, dst_floops, &iinfo, smt);
    return checker((int*)&iinfo, (int)sizeof(inline_candidate_info_t));
}

static int _inline_heuristic_desider(int* data, int size) {
    if (!data || size != sizeof(inline_candidate_info_t)) return 0;
    inline_candidate_info_t* parsed = (inline_candidate_info_t*)data;
    int score = 0;
    if (parsed->src_info.bb_size <= 2)       score += 4;
    else if (parsed->src_info.bb_size <= 5)  score += 3;
    else if (parsed->src_info.bb_size <= 10) score += 2;
    else if (parsed->src_info.bb_size > 15)  score -= 3;
    if (parsed->src_info.hir_size > 100)     score -= 6;
    score -= parsed->src_info.loop_count * (parsed->src_info.loop_nested + 1) * 2; /* If we have a loop in the source function  */
    score += parsed->dst_info.loop_nested * parsed->dst_info.loop_nested;          /* If we're in a loop at the destination pos */
    return score >= 3;
}

static int _inline_model_desider(int* data, int size) {
    if (!data || size != sizeof(inline_candidate_info_t)) return 0;
    inline_candidate_info_t* parsed = (inline_candidate_info_t*)data;

    double x[INLINE_MODEL_FEATURE_COUNT] = { 0 };
    x[0] = parsed->general_info.in_same_file;
    x[1] = parsed->general_info.distance;
    x[2] = parsed->src_info.funccals;
    x[3] = parsed->src_info.has_inline_mod;
    x[4] = parsed->src_info.ast.node_count;
    x[5] = parsed->src_info.var_decls;
    x[6] = parsed->src_info.params_count;
    x[7] = parsed->src_info.ast.cparams_count;

    return inline_model_should_inline(x);
}

static inline symbol_id_t _create_inline_result(func_info_t* fi, sym_table_t* smt) {
    token_type_t type         = U64_TYPE_TOKEN;
    basic_object_info_t flags = EMPTY_BASIC_FLAGS;
    symbol_id_t type_id       = NO_SYMBOL_ID;
    if (fi && fi->rtype && fi->rtype->t) {
        type      = fi->rtype->t->t_type;
        flags.ptr = fi->rtype->t->flags.ptr;
        type_id   = fi->rtype->sinfo.t_id;
    }

    symbol_id_t result_vid = VRTB_add_info(NULL, type, NO_SYMBOL_ID, flags, &smt->v);
    if (result_vid != NO_SYMBOL_ID && type_id != NO_SYMBOL_ID) {
        VRTB_update_type(result_vid, FIELD_NO_CHANGE, type_id, &smt->v);
    }

    return result_vid;
}

int HIR_FUNC_perform_inline(cfg_ctx_t* cctx, ltree_ctx_t* lctx, sym_table_t* smt) {
    foreach (cfg_func_t* fb, &cctx->funcs) {
        symbol_id_t result_vid = NO_SYMBOL_ID;
        /* Collect information about the environment
           - Basic information about the loops */
        foreach (cfg_block_t* bb, &fb->blocks) {
            iterate_hir_instructions (bb) {
                if (HIR_is_funccall(hh->op)) {
                    func_info_t trg_fi;
                    if (!FNTB_get_info_id(hh->sarg->storage.str.s_id, &trg_fi, &smt->f)) continue;
                    cfg_func_t* trg;
                    if (!map_get(&cctx->fmap, hh->sarg->storage.str.s_id, (void**)&trg)) continue;
                    if (fb == trg) continue;

                    if (
                        trg_fi.flags.inln == ALWAYS_INLINE ||
                        (
                            trg_fi.flags.inln != NEVER_INLINE &&
                            _inline_candidate(
                                trg, bb, hh, lctx, smt, 
                                trg_fi.flags.inln == MODEL_INLINE ? _inline_model_desider : _inline_heuristic_desider
                            )
                        )
                    ) {
                        symbol_id_t call_result_vid = NO_SYMBOL_ID;
                        if (
                            hh->op == HIR_STORE_FCLL || 
                            hh->op == HIR_STORE_ECLL
                        ) {
                            if (result_vid == NO_SYMBOL_ID) {
                                result_vid = _create_inline_result(&trg_fi, smt);
                            }

                            call_result_vid = result_vid;
                        }

                        map_t var_map, label_map;
                        map_init(&var_map, MAP_NO_CMP);
                        map_init(&label_map, MAP_NO_CMP);
                        _inline_arguments(trg, &hh->targ->storage.list.h, hh, &var_map, smt);
                        _inline_function(trg, call_result_vid, hh, &var_map, &label_map, smt);
                        map_free(&var_map);
                        map_free_force_op(&label_map, (int (*)(void*))HIR_unload_subject);
                        hh->unused = 1;
                    }
                }
            }
        }
    }

    return 1;
}
