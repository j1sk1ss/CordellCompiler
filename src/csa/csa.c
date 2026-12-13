#include <csa/csa.h>

int SEM_perform_ast_check(ast_ctx_t* actx, sym_table_t* smt, csa_conf_t conf) {
    ast_walker_t walker;
    ASTWLK_init_ctx(&walker, smt);

    walker.flags.config = conf;

    switch (CONF_get_attention_level()) {
        case 0:
            ASTWLK_register_visitor(DECLARATION_NODE | ASSIGN_NODE | EXPRESSION_NODE, ASTWLKR_rtype_assign,              &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(DECLARATION_NODE,                                 ASTWLKR_not_init,                  &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(FUNCTION_NODE,                                    ASTWLKR_valid_function_name,       &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(IF_NODE,                                          ASTWLKR_duplicated_branches,       &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(WHILE_NODE,                                       ASTWLKR_inefficient_while,         &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(DECLARATION_NODE,                                 ASTWLKR_incorrect_align,           &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(SWITCH_NODE,                                      ASTWLKR_inefficient_switch,        &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(CAST_NODE,                                        ASTWLKR_non_idiomatic_cast,        &walker, ATTENTION_LOW_LEVEL);
            ASTWLK_register_visitor(TERM_NODE,                                        ASTWLKR_non_idiomatic_exit,        &walker, ATTENTION_LOW_LEVEL);
            __attribute__((fallthrough));
        case 1:
            ASTWLK_register_visitor(FUNCTION_NODE,                                    ASTWLKR_wrong_rtype,               &walker, ATTENTION_MEDIUM_LEVEL);
            ASTWLK_register_visitor(TERM_NODE,                                        ASTWLKR_deadcode,                  &walker, ATTENTION_MEDIUM_LEVEL);
            ASTWLK_register_visitor(BREAK_NODE,                                       ASTWLKR_break_without_statement,   &walker, ATTENTION_MEDIUM_LEVEL);
            ASTWLK_register_visitor(DECLARATION_NODE,                                 ASTWLKR_self_init,                 &walker, ATTENTION_MEDIUM_LEVEL);
            __attribute__((fallthrough));
        case 2:
            ASTWLK_register_visitor(CALL_NODE,                                        ASTWLKR_wrong_arg_type,            &walker, ATTENTION_HIGH_LEVEL);
            __attribute__((fallthrough));
        case 3:
            ASTWLK_register_visitor(ASSIGN_NODE,                                      ASTWLKR_ro_assign,                 &walker, ATTENTION_BLOCK_LEVEL);
            ASTWLK_register_visitor(START_NODE,                                       ASTWLKR_no_exit,                   &walker, ATTENTION_BLOCK_LEVEL);
            ASTWLK_register_visitor(START_NODE | FUNCTION_NODE,                       ASTWLKR_wrong_exit,                &walker, ATTENTION_BLOCK_LEVEL);
        default: break;
    }

    int res = ASTWLK_walk(actx, &walker);
    ASTWLK_unload_ctx(&walker);
    return res;
}

int SEM_perform_hir_check(cfg_ctx_t* ctx, dag_ctx_t* dctx, sym_table_t* smt, csa_conf_t conf) {
    hir_walker_t walker;
    HIRWLK_init_ctx(&walker, dctx, smt, conf);

    hir_visitor_t* visitors[] = {
        HIRVIS_CONSTANT_IF_get_visitor(),
        HIRVIS_WRONG_ARG_TYPE_get_visitor(),
        HIRVIS_UNUSED_RTYPE_get_visitor(),
        HIRVIS_REF_TO_EXPRESSION_get_visitor(),
        HIRVIS_DIVISION_BY_ONE_get_visitor(),
        HIRVIS_ILLEGAL_STORE_get_visitor(),
        HIRVIS_SYSCALL_get_visitor(),
        HIRVIS_NORET_ASSIGN_get_visitor(),
        HIRVIS_GDREF_get_visitor(),
        HIRVIS_LDREF_get_visitor(),
        HIRVIS_NULL_NOTNULL_get_visitor(),
        HIRVIS_BAD_BUFFER_MOVE_get_visitor(),
        HIRVIS_DIVISION_BY_ZERO_get_visitor(),
        HIRVIS_GLIBC_get_visitor(),
    };

    for (unsigned i = 0; i < sizeof(visitors) / sizeof(visitors[0]); i++) {
        if (!HIRWLK_attach_visitor(&walker, visitors[i])) {
            HIRWLK_unload_ctx(&walker);
            return 0;
        }
    }

    int res = HIRWLK_walk(ctx, &walker);
    HIRWLK_unload_ctx(&walker);
    return res;
}
