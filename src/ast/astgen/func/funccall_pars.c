#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_call_arguments, {
    int* args = (int*)carry;
    ast_node_t* base = AST_create_node_bt(CREATE_SCOPE_TOKEN);
    list_init(&base->call_args_node.args);
    while (CURRENT_TOKEN && CURRENT_TOKEN->t_type != CLOSE_BRACKET_TOKEN) {
        ast_node_t* arg = cpl_parse_expression(it, ctx, smt, 1);
        PARSER_ASSERT(!arg, base, "Error during the call argument parsing! <arg>!");
        list_add(&base->call_args_node.args, arg);

        if (args) {
            (*args)++;
        }

        if (CURRENT_TOKEN->t_type == COMMA_TOKEN) {
            forward_token(it, 1);
        }
    }

    PARSER_ASSERT(!CURRENT_TOKEN || CURRENT_TOKEN->t_type != CLOSE_BRACKET_TOKEN, base, "Expected the ')' token after the call arguments!");
    forward_token(it, 1);
    return base;
})
