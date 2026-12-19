#include <hir/hirgens/hirgens.h>

/* Generate HIR for a string declaration.
Global strings are also copied into array metadata for static initialization.
Params:
    - `node` - Declaration AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns 1 if succeeds. */
static int _str_declaration(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    ast_node_t* name  = node->array_decl_node.name;
    ast_node_t* size  = node->array_decl_node.length;
    ast_node_t* value = node->array_decl_node.init;
    ast_node_t* string = value->decl_value_node.values;
    HIR_BLOCK2(ctx, HIR_STRDECL, HIR_SUBJ_ASTVAR(name), HIR_SUBJ_STRING(string));

    long size_cap    = size->t->body->to_llong(size->t->body);
    int use_size_cap = size_cap != 0;

    variable_info_t vi;
    if (VRTB_get_info_id(name->sinfo.v_id, &vi, &smt->v) && vi.vfs.glob) {
        char* head = string->t->body->body;
        while (
            head && *head && 
            (!use_size_cap || size_cap-- > 0)
        ) ARTB_add_elems(vi.v_id, (array_elem_info_t){ .s.value = *(head++), .t = ARRAY_ELEM_CONST_TYPE }, &smt->a);
        ARTB_add_elems(vi.v_id, (array_elem_info_t){ .s.value = 0, .t = ARRAY_ELEM_CONST_TYPE }, &smt->a); /* C-string */
    }

    return 1;
}

/* Generate HIR subjects for declaration initializer elements.
Global initializers are copied into array metadata, while local initializers
are collected into a HIR subject list.
Params:
    - `vi` - Variable metadata for the declaration.
    - `elems` - AST node that contains initializer elements.
    - `ctx` - HIR context.
    - `smt` - Symtable.
    - `static_init` - Whether we're able to emit instructions for an element or not.

Returns a HIR subject list with local initializer elements. */
static hir_subject_t* _generate_init_args(variable_info_t* vi, ast_node_t* elems, hir_ctx_t* ctx, sym_table_t* smt, int static_init, hir_subject_t* init_elems) {
    if (!elems) return init_elems;
    for (ast_node_t* ast_el = elems->decl_value_node.values; ast_el; ast_el = ast_el->siblings.n) {
        if (
            static_init                                      &&
            ast_el->t->t_type == REF_TYPE_TOKEN              &&
            ast_el->unary_node.operand && ast_el->unary_node.operand->t &&
            ast_el->unary_node.operand->t->t_type == STRING_VALUE_TOKEN
        ) {
            ARTB_add_elems(vi->v_id, (array_elem_info_t){ .s.s_id = ast_el->unary_node.operand->sinfo.v_id, .t = ARRAY_ELEM_STRING_TYPE }, &smt->a);
            continue;
        }

        hir_subject_t* el = HIR_generate_elem(ast_el, ctx, smt);
        if (!el) continue;
        if (static_init) {
            if (HIR_is_defined_type(el->t)) ARTB_add_elems(vi->v_id, (array_elem_info_t){ .s.value = el->storage.num.value->to_llong(el->storage.num.value), .t = ARRAY_ELEM_CONST_TYPE  }, &smt->a);
            else if (el->t == HIR_STRING)   ARTB_add_elems(vi->v_id, (array_elem_info_t){ .s.s_id = el->storage.str.s_id,                                    .t = ARRAY_ELEM_STRING_TYPE }, &smt->a);
            else                            HIRGEN_ERROR(ctx, "Global initializer element must be a constant numeric value or string!");
            HIR_unload_subject(el);
        }
        else {
            hir_subject_t* curr_el = el;
            if (!HIR_is_defined_type(curr_el->t)) {
                HIR_BLOCK1(ctx, HIR_VRUSE, curr_el);
                curr_el = HIR_copy_subject(curr_el);
            }

            list_add(&init_elems->storage.list.h, curr_el);
        }
    }

    return init_elems;
} 

/* Generate HIR for an array declaration and its initializer.
Global arrays receive constant initializer values in array metadata; local
arrays keep runtime initializer subjects in the HIR declaration.
Params:
    - `node` - Declaration AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns 1 if succeeds. */
static int _arr_declaration(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    ast_node_t* name  = node->array_decl_node.name;
    ast_node_t* size  = node->array_decl_node.length;
    ast_node_t* type  = node->array_decl_node.type;
    ast_node_t* elems = node->array_decl_node.init;

    if (
        elems && elems->decl_value_node.values &&
        elems->decl_value_node.values->t->t_type == STRING_VALUE_TOKEN &&
        type->t->t_type == I8_TYPE_TOKEN          &&
        !type->t->flags.ptr
    ) return _str_declaration(node, ctx, smt);
    
    array_info_t ai;
    variable_info_t vi;
    if (
        VRTB_get_info_id(name->sinfo.v_id, &vi, &smt->v) && 
        ARTB_get_info(vi.v_id, &ai, &smt->a)
    ) {
        hir_subject_t* alloc_size = NULL;
        if (
            ai.vla || 
            vi.t_id == NO_SYMBOL_ID
        ) alloc_size = HIR_generate_elem(size, ctx, smt);
        else {
            long type_size = TPTB_get_memory_size_id(vi.t_id, &smt->t);
            if (type_size == SMT_NULL) type_size = 0;
            alloc_size = HIR_SUBJ_CONST(type_size);
        }

        hir_subject_t* init_elems = HIR_SUBJ_LIST();
        HIR_BLOCK3(ctx, HIR_ARRDECL, HIR_SUBJ_ASTVAR(name), alloc_size, _generate_init_args(&vi, elems, ctx, smt, vi.vfs.glob, init_elems));
    }

    return 1;
}

/* Generate allocation HIR for a custom container declaration.
Params:
    - `node` - Declaration AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns 1 if succeeds, otherwise 0. */
static int _cnt_declaration(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    ast_node_t* name  = node->var_decl_node.name;
    ast_node_t* elems = node->var_decl_node.init;
    type_info_t ti;
    if (!TPTB_get_info_id(TPTB_resolve_parent(node->sinfo.t_id, &smt->t), &ti, &smt->t)) return 0;
    variable_info_t vi;
    if (!VRTB_get_info_id(name->sinfo.v_id, &vi, &smt->v)) return 0;

    hir_subject_t* init_elems = HIR_SUBJ_LIST();
    if (
        ti.t == TYPE_CUSTOM && init_elems && 
        ti.body.custom.layout.vtable
    ) {
        hir_subject_t* vtable = HIR_load_vtable(&ti, ctx, &vi, smt);
        if (vtable) list_add(&init_elems->storage.list.h, vtable);
    }

    _generate_init_args(&vi, elems, ctx, smt, vi.vfs.glob || !TKN_in_stack(name->t), init_elems);
    HIR_BLOCK3(ctx, HIR_ARRDECL, HIR_SUBJ_ASTVAR(name), HIR_SUBJ_CONST(TPTB_get_memory_size_id(ti.id, &smt->t)), init_elems);
    return 1;
}

/* Dispatch declarations that need storage larger than a scalar stack slot.
Params:
    - `node` - Declaration AST node.
    - `ctx` - HIR context.
    - `smt` - Symtable.

Returns 1 if succeeds. */
static inline int _starr_declaration(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    switch (node->t->t_type) {
        case ARRAY_TYPE_TOKEN:  return _arr_declaration(node, ctx, smt);
        case CUSTOM_TYPE_TOKEN: return _cnt_declaration(node, ctx, smt);
        default:                return 0;
    }
}

int HIR_generate_declaration_block(ast_node_t* node, hir_ctx_t* ctx, sym_table_t* smt) {
    HIR_SET_CURRENT_POS(ctx, node);
    ast_node_t* name = node->t->t_type == ARRAY_TYPE_TOKEN ? node->array_decl_node.name : node->var_decl_node.name;
    ast_node_t* init = node->t->t_type == ARRAY_TYPE_TOKEN ? node->array_decl_node.init : node->var_decl_node.init;
    if (!TKN_is_one_slot(name->t)) {
        return _starr_declaration(node, ctx, smt);
    }

    /* Do not declare a variable if it is global.
       All essential info already in the symtable. */
    if (!TKN_in_stack(name->t)) {
        variable_info_t vi;
        if (
            VRTB_get_info_id(name->sinfo.v_id, &vi, &smt->v) && 
            vi.vfs.glob && init
        ) VRTB_update_definition(
            vi.v_id,
            init->decl_value_node.values->t->body->to_llong(init->decl_value_node.values->t->body),
            NO_SYMBOL_ID, &smt->v, 0
        );
        return 1;
    }
    
    HIR_BLOCK1(ctx, HIR_VARDECL, HIR_SUBJ_ASTVAR(name));
    HAS_ANNOTATION(POPARG_ANNOTATION, node, {
        if (!ctx->carry.varg) {
            HIRGEN_ERROR(ctx, POPRG_ANNOTATION_COMMAND " can't be used in this function!");
            return 0;
        }

        hir_subject_t* decl = HIR_SUBJ_ASTVAR(name);
        HIR_BLOCK2(ctx, HIR_GDREF, decl, HIR_copy_subject(ctx->carry.varg));
        hir_subject_t* res = HIR_add_to_subject(HIR_copy_subject(ctx->carry.varg), smt, CONF_get_full_bytness(), ctx);
        HIR_BLOCK2(ctx, HIR_STORE, HIR_copy_subject(ctx->carry.varg), res);
        return 1;
    });

    HAS_ANNOTATION(POPREG_ANNOTATION, node, {
        hir_subject_t* decl = HIR_SUBJ_ASTVAR(name);
        hir_subject_t* reg_src = HIR_SUBJ_TMPVAR(
            HIR_get_tmp_type(decl->t), 
            VRTB_add_info(NULL, TKN_get_tmp_type(name->t->t_type), NO_SYMBOL_ID, EMPTY_BASIC_FLAGS, &smt->v)
        );
        variable_info_t vi;
        if (
            !VRTB_get_info_id(reg_src->storage.var.v_id, &vi, &smt->v) ||
            !VRTB_update_memory(vi.v_id, FIELD_NO_CHANGE, FIELD_NO_CHANGE, annot->data.regval, FIELD_NO_CHANGE, &smt->v)
        ) return 0;
        HIR_BLOCK2(ctx, HIR_STORE, decl, reg_src);
        return 1;
    });

    if (!init) return 1;
    hir_subject_t* src = HIR_generate_elem(init->decl_value_node.values, ctx, smt);
    if (!src) {
        HIRGEN_ERROR(ctx, "Assign: The right part generation error!");
        return 0;
    }
    
    return HIR_generate_store_block(name, src, ctx, smt);
}
