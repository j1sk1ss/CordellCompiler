#include <hir/hirgens/hirgens.h>

/* Check whether a generated HIR argument has the AST argument shape.
Compares pointer depth and scalar conversion class.
Params:
    - `arg` - AST argument node.
    - `hir_arg` - Generated HIR argument subject.

Returns 0 if shapes match, otherwise -1 */
static inline int _fit_arg_shape(ast_node_t* arg, hir_subject_t* hir_arg) {
    if (arg->t->flags.ptr != hir_arg->ptr) return -1;
    if (
        HIR_get_convop(HIR_get_tmp_type(hir_arg->t)) != /* Provided */
        HIR_get_convop(HIR_get_tmptype_tkn(arg->t, 0))  /* Expected */
    ) return -1;
    return 0;
}

/* Score a custom type argument match for overload resolution.
Params:
    - `arg` - AST argument node.
    - `hir_arg` - Generated HIR argument subject.
    - `smt` - Symtable.

Returns 1 for an exact custom type match, -1 for mismatch, or 0 if not applicable */
static inline int _fit_custom_type(ast_node_t* arg, hir_subject_t* hir_arg, sym_table_t* smt) {
    if (!HIR_is_vartype(hir_arg->t)) return 0;
    variable_info_t vi;
    if (!VRTB_get_info_id(hir_arg->storage.var.v_id, &vi, &smt->v)) return 0;
    if (arg->sinfo.t_id == NO_SYMBOL_ID || vi.t_id == NO_SYMBOL_ID) return -1;
    return TPTB_resolve_parent(arg->sinfo.t_id, &smt->t) == TPTB_resolve_parent(vi.t_id, &smt->t) ? 
            1 : /* If types are equal */
            -1; /* otherwise - punish */
}

typedef struct {
    symbol_id_t        f_id;
    hir_subject_type_t t;
    token_type_t       tt;
    int                ptr;
    int                resolved : 1;
} ret_type_t;

static inline ret_type_t _convert_type_to_htype(symbol_id_t t_id, sym_table_t* smt) {
    t_id = TPTB_resolve_parent(t_id, &smt->t);

    type_info_t ti;
    if (TPTB_get_info_id(t_id, &ti, &smt->t)) {
        switch (ti.t) {
            case TYPE_PRIMITIVE: {
                token_t _ = { .t_type = ti.body.primitive.token, .flags.ptr = ti.ptr };
                return (ret_type_t) { .f_id = NO_SYMBOL_ID, .ptr = ti.ptr, .t = HIR_get_tmptype_tkn(&_, 0), .tt = _.t_type, .resolved = 1 };
            }
            case TYPE_SIGNATURE: return _convert_type_to_htype(ti.body.signature.ret_type, smt);
            case TYPE_CUSTOM:    return (ret_type_t) { .f_id = NO_SYMBOL_ID, .ptr = ti.ptr, .t = HIR_STKVARU8, .tt = U8_TYPE_TOKEN, .resolved = 1 };
            default:             return (ret_type_t) { .f_id = NO_SYMBOL_ID, .ptr = 0, .t = HIR_STKVARU64, .tt = U64_TYPE_TOKEN, .resolved = 1 };
        }
    }

    return (ret_type_t) { .f_id = NO_SYMBOL_ID, .ptr = 0, .t = HIR_STKVARU64, .tt = U64_TYPE_TOKEN, .resolved = 0 };
}

/* De-overload for functions in HIR.
The idea to determine which function is beign called:
```cpl
function foo(i32 a) -> i0;  : id=0 :
function foo(i32 a) -> i32; : id=1 :
function foo(i8 a) -> 0;    : id=2 :

{
    foo(10 as i32);         : id=0 :
    i32 a = foo(10 as i32); : id=1 :
    foo(1 as i8);           : id=2 :
}
```

Note: De-overload works only with determined arguments. To determine arguments,
the user must use the 'as' keyword for convertion.

The function will change the call function id based on the provided arguemnts and the return type.
Params:
    - `cctx` - CFG context.
    - `smt` - Symtable.

Returns 1 if succeeds */
static ret_type_t _resolve_function_overload(hir_subject_t* callee, func_info_t* target_fi, hir_subject_t* args, sym_table_t* smt) {
    if (!callee) return (ret_type_t) { .f_id = NO_SYMBOL_ID, .ptr = 0, .t = HIR_STKVARU64 };

    ret_type_t info = { .ptr = 0, .t = HIR_STKVARU64, .tt = U64_TYPE_TOKEN };
    if (callee->t != HIR_FNAME && target_fi->id == NO_SYMBOL_ID) {
        info = (ret_type_t) { .ptr = 0, .t = HIR_STKVARU64 };
        variable_info_t vi;
        if (
            HIR_is_vartype(callee->t) && 
            VRTB_get_info_id(callee->storage.var.v_id, &vi, &smt->v)
        ) info = _convert_type_to_htype(vi.t_id, smt);
        return info;
    }

    if (target_fi->rtype) {
        info     = _convert_type_to_htype(target_fi->rtype->sinfo.t_id, smt);
        info.ptr = target_fi->rtype->t->flags.ptr;
    }

    list_t funcs;
    list_init(&funcs);
    if (!FNTB_collect_info(target_fi->name, target_fi->s_id, &funcs, &smt->f, &smt->sc)) info.f_id = callee->storage.str.s_id;
    else {
        if (list_size(&funcs) == 1) info.f_id = ((func_info_t*)list_get_head(&funcs))->id;
        else {
            func_info_t* resolved = NULL;
            int most_fit = -999, arg_count = list_size(&args->storage.list.h);
            foreach (func_info_t* func, &funcs) {
                int fargs = func->args ? list_size(&func->args->scope_node.body) : 0;

                int arg_index = 0, fits = 0;
                if (arg_count == fargs) fits++;
                void** fl_args = list_flatten(&args->storage.list.h);
                if (fl_args) {
                    fn_iterate_args (func) {
                        if (arg_count <= arg_index || arg->t->t_type == VAR_ARGUMENTS_TOKEN) break;
                        hir_subject_t* hir_arg = (hir_subject_t*)fl_args[arg_index++];
                        if (hir_arg) switch (arg->t->t_type) {
                            case CUSTOM_TYPE_TOKEN: fits += _fit_custom_type(arg, hir_arg, smt); break;
                            default:                fits += _fit_arg_shape(arg, hir_arg);        break;
                        }
                    }

                    mm_free(fl_args);
                }

                if (fits > most_fit) {
                    resolved = func;
                    most_fit = fits;
                }
            }

            if (resolved) {
                if (resolved->rtype) info = _convert_type_to_htype(resolved->rtype->sinfo.t_id, smt);
                info.f_id = resolved->id;
                callee->storage.str.s_id = resolved->id;
            }
        }
    }

    list_free(&funcs);
    return info;
}

hir_subject_t* HIR_generate_funccall(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt, int ret) {
    HIR_SET_CURRENT_POS(ctx, node);
    hir_subject_t* call_subj = NULL;
    hir_operation_t st_op    = HIR_STORE_UFCLL, op = HIR_UFCLL;
    if (!node || !node->call_node.callee || !node->call_node.args) {
        HIRGEN_ERROR(ctx, "Malformed AST node (AST -> HIR)!");
        return NULL;
    }

    ast_node_t* callee = node->call_node.callee;
    func_info_t fi = { .id = NO_SYMBOL_ID, 0 };
    hir_subject_t* self_ptr = NULL;

    if ( /* Get function from the expression */
        callee->t->t_type != FUNC_NAME_TOKEN ||
        !FNTB_get_info_id(callee->sinfo.v_id, &fi, &smt->f)
    ) call_subj = HIR_generate_elem(callee, ctx, smt);
    else {
        type_info_t self_ti;
        int vtable_index;
        ast_node_t* self_node = node->call_node.self;

        if (self_node) {
            /* Pass embedded containers by their field address. */
            if (
                self_node->t->t_type == MEMBER_ACCESS_TOKEN &&
                TPTB_get_info_id(self_node->sinfo.t_id, &self_ti, &smt->t) && !self_ti.ptr
            ) self_ptr = HIR_point_to_field(self_node, ctx, &self_ti, smt);
            else self_ptr = HIR_generate_elem(self_node, ctx, smt);

            if (!self_ptr) {
                HIRGEN_ERROR(ctx, "Self argument generation error (AST -> HIR)!");
                return NULL;
            }

            if (!self_ptr->ptr) {
                hir_subject_t* self = self_ptr;
                self_ptr = HIR_reference_subject(self, smt, 1);
                HIR_BLOCK2(ctx, HIR_REF, self_ptr, self);
            }
        }

        if ( /* Get function from the virtual table */
            self_node &&
            TPTB_get_info_id(TPTB_resolve_parent(self_node->sinfo.t_id, &smt->t), &self_ti, &smt->t) &&
            (vtable_index = TPTB_get_vtable_index(self_ti.id, callee->sinfo.v_id, &smt->t)) != SMT_NULL
        ) {
            hir_subject_t* vtable_entry = HIR_add_to_subject(
                HIR_gdref_subject(HIR_copy_subject(self_ptr), smt, ctx, 1),
                smt, vtable_index * CONF_get_full_bytness(), ctx
            );
            call_subj = HIR_gdref_subject(vtable_entry, smt, ctx, 1);
        } /* Get function from the name */
        else {
            op        = fi.flags.external ? HIR_ECLL       : HIR_FCLL;
            st_op     = fi.flags.external ? HIR_STORE_ECLL : HIR_STORE_FCLL;
            call_subj = HIR_SUBJ_FUNCNAME(callee);
            if (callee->sinfo.s_id != NO_SYMBOL_ID) fi.s_id = callee->sinfo.s_id;
        }
    }
    
    if (!call_subj) {
        HIRGEN_ERROR(ctx, "Callee generation error (AST -> HIR)!");
        return NULL;
    }

    hir_subject_t* args = HIR_SUBJ_LIST();
    if (self_ptr) {
        HIR_BLOCK1(ctx, HIR_VRUSE, self_ptr);
        list_add(&args->storage.list.h, HIR_copy_subject(self_ptr));
    }

    foreach (ast_node_t* arg, &node->call_node.args->call_args_node.args) {
        hir_subject_t* el = HIR_generate_elem(arg, ctx, smt);
        if (!el) {
            HIRGEN_ERROR(ctx, "Argument generation error (AST -> HIR)!");
            HIR_unload_subject(args);
            HIR_unload_subject(call_subj);
            return NULL;
        }

        if (!HIR_is_defined_type(el->t)) {
            HIR_BLOCK1(ctx, HIR_VRUSE, el);
            el = HIR_copy_subject(el);
        }
        
        list_add(&args->storage.list.h, el);
    }
    
    func_info_t resolved;
    ret_type_t ret_info = _resolve_function_overload(call_subj, &fi, args, smt);
    if (FNTB_get_info_id(ret_info.f_id, &resolved, &smt->f)) {
        int arg_offset = 0, arg_count = list_size(&args->storage.list.h);
        fn_iterate_args (&resolved) {
            if (arg_offset++ < arg_count || !arg->var_decl_node.init) continue;
            hir_subject_t* el = HIR_generate_elem(
                list_get_head(&arg->var_decl_node.init->decl_value_node.values), ctx, smt
            );
            if (!HIR_is_defined_type(el->t)) {
                HIR_BLOCK1(ctx, HIR_VRUSE, el);
                el = HIR_copy_subject(el);
            }
            
            list_add(&args->storage.list.h, el);
        }
    }

    if (!ret && !ret_info.resolved) {
        HIR_BLOCK3(ctx, op, NULL, call_subj, args);
        return NULL;
    }

    hir_subject_t* res = HIR_SUBJ_TMPVAR(
        ret_info.t, 
        VRTB_add_info(NULL, ret_info.tt, NO_SYMBOL_ID, (basic_object_info_t) { .ptr = ret_info.ptr }, &smt->v)
    );
    
    res->ptr = ret_info.ptr;
    HIR_BLOCK3(ctx, st_op, res, call_subj, args);
    if (!ret) {
        HIR_BLOCK1(ctx, HIR_VRUSE, HIR_copy_subject(res));
        return NULL;
    }

    return res;
}
