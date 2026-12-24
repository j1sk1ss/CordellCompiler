#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_conv, {
    ast_node_t* base = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!base, NULL, "Can't create a base for a cast!");

    consume_token_after(it, CONVERT_TOKEN);
    symbol_id_t type = type_lookup(CURRENT_TOKEN, ctx, smt);
    PARSER_ASSERT(
        CURRENT_TOKEN && (!TKN_is_builtin_type(CURRENT_TOKEN) && type == NO_SYMBOL_ID), base,
        "Expected a type of a token in a cast!"
    );

    ast_node_t* type_node = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!type_node, base, "Can't create a base for a type in a cast!");

    base->conv_node.type = type_node;
    if (type != NO_SYMBOL_ID) {
        type_node->sinfo.t_id = type;
        type_node->t->t_type  = EXTRACT_TYPE_TYPE(type, smt);
    }

    forward_token(it, 1);
    return base;
})
