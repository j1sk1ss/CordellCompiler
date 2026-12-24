#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_asm, {
    ast_node_t* base = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!base, NULL, "Can't create a base for the 'asm' structure!");
    PARSER_ASSERT(
        !consume_token_before(it, OPEN_BRACKET_TOKEN), base,
        "Expected the '(' token while parse of the 'asm' statement!"
    );

    consume_token_after(it, OPEN_BRACKET_TOKEN);
    ast_node_t* args = cpl_parse_call_arguments(it, ctx, smt, 0);
    PARSER_ASSERT(!args, base, "Error during the 'asm' argument value parsing! Provide variables or values.");
    base->asm_node.args = args;

    ast_node_t* body = AST_create_node_bt(CREATE_SCOPE_TOKEN);
    PARSER_ASSERT(!body, base, "Can't create a body for the 'asm' structure!");
    list_init(&body->scope_node.body);
    base->asm_node.body = body;

    PARSER_ASSERT(
        !CURRENT_TOKEN || !consume_token_after(it, OPEN_BLOCK_TOKEN), base,
        "Expected the '{' token while parse of the 'asm' statement!"
    );

    while (CURRENT_TOKEN && CURRENT_TOKEN->t_type != CLOSE_BLOCK_TOKEN) {
        PARSER_ASSERT(
            !CURRENT_TOKEN || CURRENT_TOKEN->t_type != STRING_VALUE_TOKEN, base,
            "Expected a string value in the 'asm's body!"
        );

        ast_node_t* arg = AST_create_node(CURRENT_TOKEN);
        if (arg) arg->sinfo.v_id = STTB_add_info(CURRENT_TOKEN->body, STR_RAW_ASM, &smt->s);
        PARSER_ASSERT(
            !arg || arg->sinfo.v_id == NO_SYMBOL_ID, base, 
            "Can't create a body for the 'asm'-string!"
        );

        list_add(&body->scope_node.body, arg);
        consume_token_after(it, STRING_VALUE_TOKEN);
        if (CURRENT_TOKEN) consume_token_after(it, COMMA_TOKEN);
    }

    PARSER_ASSERT(
        !CURRENT_TOKEN || !consume_token_after(it, CLOSE_BLOCK_TOKEN), base,
        "Expected the '}' token after the 'asm' body!"
    );
    return base;
})
