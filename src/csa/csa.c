#include <csa/csa.h>

int SEM_perform_ast_check(ast_ctx_t* actx, sym_table_t* smt, csa_conf_t conf) {
    ast_walker_t walker;
    ASTWLK_init_ctx(&walker, actx, smt, conf);

    ast_visitor_t* visitors[] = {
        ASTVIS_VALID_FUNCTION_NAME_get_visitor(),
        ASTVIS_DUPLICATED_BRANCHES_get_visitor(),
        ASTVIS_INEFFICIENT_WHILE_get_visitor(),
        ASTVIS_INEFFICIENT_SWITCH_get_visitor(),
        ASTVIS_NON_IDIOMATIC_CAST_get_visitor(),
        ASTVIS_NON_IDIOMATIC_EXIT_get_visitor(),
        ASTVIS_SELF_INIT_get_visitor(),
        ASTVIS_RTYPE_ASSIGN_get_visitor(),
        ASTVIS_NOT_INIT_get_visitor(),
        ASTVIS_INCORRECT_ALIGN_get_visitor(),
        ASTVIS_WRONG_RTYPE_get_visitor(),
        ASTVIS_DEADCODE_get_visitor(),
        ASTVIS_BREAK_WITHOUT_STATEMENT_get_visitor(),
        ASTVIS_WRONG_ARG_TYPE_get_visitor(),
        ASTVIS_RO_ASSIGN_get_visitor(),
        ASTVIS_NO_EXIT_get_visitor(),
        ASTVIS_WRONG_EXIT_get_visitor(),
        ASTVIS_MISSING_CPLLIB_INCLUDE_get_visitor(),
    };

    for (unsigned i = 0; i < sizeof(visitors) / sizeof(visitors[0]); i++) {
        if (!ASTWLK_attach_visitor(&walker, visitors[i])) {
            ASTWLK_unload_ctx(&walker);
            return 0;
        }
    }

    int res = ASTWLK_walk(&walker);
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
        HIRVIS_NULL_GDREF_get_visitor(),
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
