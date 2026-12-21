#include <ast/devirt.h>

static int _find_and_register_template(ast_node_t* node, sym_table_t* smt, devirt_ctx_t* ctx);

static int _register_template_child(ast_node_t* child, sym_table_t* smt, devirt_ctx_t* ctx) {
    return _find_and_register_template(child, smt, ctx);
}

/* Search for templates in an AST tree and register them.
   Params:
       - `node` - Root node.
       - `smt` - Symtable.
       - `ctx` - Devirt context.
   
   Returns 1 if succeeds. */
static int _find_and_register_template(ast_node_t* node, sym_table_t* smt, devirt_ctx_t* ctx) {
    if (!node) return 0;
    AST_visit_node(node, _register_template_child, smt, ctx);
    if (!node->t) return 0;

    switch (node->t->t_type) {
        case FUNC_TOKEN:
        case FUNC_PROT_TOKEN: {
            ast_node_t* name = node->function_node.name;
            if (!name) break;
            func_info_t fi;
            if (
                !FNTB_get_info_id(name->sinfo.v_id, &fi, &smt->f) ||
                !fi.flags.generic
            ) break;

            AST_DVRT_register_template(fi.id, node->t->t_type == FUNC_TOKEN ? node : NULL, ctx);
            break;
        }
        default: break;
    }

    return 1;
}

int AST_DVRT_find_templates(ast_node_t* root, sym_table_t* smt, devirt_ctx_t* ctx) {
    return _find_and_register_template(root, smt, ctx);
}

static inline int _generic_functions_count(list_t* funcs) {
    int c = 0;
    foreach (func_info_t* fi, funcs) {
        if (fi->flags.generic) c++;
    }

    return c;
}

static int _find_and_register_resolved_call(ast_node_t* node, sym_table_t* smt, devirt_ctx_t* ctx);

static int _resolve_call_child(ast_node_t* child, sym_table_t* smt, devirt_ctx_t* ctx) {
    return _find_and_register_resolved_call(child, smt, ctx);
}

/* Find a call of a generic function and create an implementation.
   Params:
       - `node` - Root node.
       - `smt` - Symtable.
       - `ctx` - Devirt context.
   
   Returns 1 if succeeds. */
static int _find_and_register_resolved_call(ast_node_t* node, sym_table_t* smt, devirt_ctx_t* ctx) {
    if (!node) return 0;
    AST_visit_node(node, _resolve_call_child, smt, ctx);
    if (!node->t) return 0;

    ast_node_t* name = NULL;
    if (
        node->t->t_type == CALLING_TOKEN &&
        node->call_node.callee && node->call_node.callee->t &&
        node->call_node.callee->t->t_type == FUNC_NAME_TOKEN
    ) name = node->call_node.callee;
    else if (node->t->t_type == CALL_ADDR_TOKEN) name = node;

    if (name && list_size(&name->func_name_node.generics)) {
        func_info_t fi;
        if (
            !FNTB_get_info_id(name->sinfo.v_id, &fi, &smt->f) ||
            !fi.flags.generic
        ) return 1;

        list_t types;
        list_init(&types);
        foreach (ast_node_t* type_node, &name->func_name_node.generics) {
            if (!type_node || !type_node->t || type_node->t->t_type == GENERIC_TYPE_TOKEN) {
                list_free(&types);
                return 0;
            }

            list_add(&types, (void*)type_node->t->t_type);
        }

        string_t* section = SCTB_get_section_name(name->sinfo.v_id, SECTION_ELEMENT_FUNCTION, &smt->c);
        if (!section) section = create_string(CONF_get_code_section());
        else          section = section->copy(section);

        list_t resolved_copies;
        list_init(&resolved_copies);
        if (
            FNTB_collect_info(name->t->body, name->sinfo.s_id, &resolved_copies, &smt->f, &smt->sc) &&
            _generic_functions_count(&resolved_copies) > 1
        ) {
            printf("Found more than one function as a candidate for a %s!\tPlease, remove the second function or rename it!\n", name->t->body->body);
            foreach (func_info_t* ex_fi, &resolved_copies) {
                printf("Candidate: %s\n", ex_fi->virt->body);
            }

            list_free(&resolved_copies);
            destroy_string(section);
            list_free(&types);
            return 0;
        }

        list_free(&resolved_copies);
        symbol_id_t base = name->sinfo.v_id;
        name->sinfo.v_id = FNTB_create_resolved_copy(base, &types, &smt->f);
        name->sinfo.s_id = NO_SYMBOL_ID;
        AST_DVRT_register_implementation(name->sinfo.v_id, base, ctx);

        SCTB_add_to_section(section, SMT_NULL, name->sinfo.v_id, SECTION_ELEMENT_FUNCTION, &smt->c);
        destroy_string(section);
        list_free(&types);
    }

    return 1;
}

int AST_DVRT_resolve_calls(ast_node_t* root, sym_table_t* smt, devirt_ctx_t* ctx) {
    return _find_and_register_resolved_call(root, smt, ctx);
}
