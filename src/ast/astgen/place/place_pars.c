#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_place, {
    ast_node_t* base = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!base, NULL, "Can't create a base for a palce!");
    PARSER_ASSERT(!consume_token_before(it, OPEN_BRACKET_TOKEN), base, "Expected the 'OPEN_BRACKET_TOKEN'!");
    
    consume_token_after(it, OPEN_BRACKET_TOKEN);
    ast_node_t* buffer = cpl_parse_expression(it, ctx, smt, 1);
    PARSER_ASSERT(!buffer, base, "Error during the sizeof body parse! place(<exp>, <type>)!");
    base->place_node.buffer = buffer;

    consume_token_after(it, COMMA_TOKEN);
    ast_node_t* type = cpl_parse_expression(it, ctx, smt, 1);
    PARSER_ASSERT(!type, base, "Error during the sizeof body parse! place(<exp>, <type>)!");
    base->place_node.type = type;
    type->sinfo.t_id = type_lookup(type->t, ctx, smt);

    consume_token_after(it, CLOSE_BRACKET_TOKEN);
    return base;
})