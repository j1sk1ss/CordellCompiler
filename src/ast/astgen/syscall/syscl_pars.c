#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_syscall, {
    token_t* tkn = TKN_copy_token(CURRENT_TOKEN);
    PARSER_ASSERT(!tkn, NULL, "Can't copy the 'syscall' statement token!");
    ast_node_t* base = AST_create_node_bt(tkn);
    PARSER_ASSERT(!base, NULL, "Can't create a base for the syscall statement!");
    PARSER_ASSERT(
        !consume_token_before(it, OPEN_BRACKET_TOKEN), base,
        "Expected the 'OPEN_BRACKET_TOKEN' token during a parse of the 'syscall' statement!"
    );

    consume_token_after(it, OPEN_BRACKET_TOKEN);
    list_init(&base->syscall_node.args);
    while (CURRENT_TOKEN && CURRENT_TOKEN->t_type != CLOSE_BRACKET_TOKEN) {
        if (CURRENT_TOKEN && consume_token_after(it, COMMA_TOKEN)) continue;

        ast_node_t* arg = cpl_parse_expression(it, ctx, smt, 1);
        PARSER_ASSERT(!arg, base, "Error during the syscall's argument parsing! syscall(<statement>)!");
        list_add(&base->syscall_node.args, arg);
    }

    PARSER_ASSERT(!CURRENT_TOKEN || !consume_token_after(it, CLOSE_BRACKET_TOKEN), base, "Expected the ')' token after the syscall arguments!");
    return base;
})
