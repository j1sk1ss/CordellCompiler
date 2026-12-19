#include <ast/astgen/nodes/sizeof_node.h>

DEFINE_PARSER(cpl_parse_sizeof, {
    ast_node_t* base = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!base, NULL, "Can't create a base for the sizeof command!");
    PARSER_ASSERT(!consume_token(it, OPEN_BRACKET_TOKEN), base, "Expected the 'OPEN_BRACKET_TOKEN'!");
    
    forward_token(it, 1);
    ast_node_t* body = cpl_parse_expression(it, ctx, smt, 1);
    PARSER_ASSERT(!body, base, "Error during the sizeof body parse! sizeof(<exp>)!");

    AST_add_node(base, body);
    base->sizeof_node.operand = body;
    if (body->sinfo.t_id == NO_SYMBOL_ID) {
        body->sinfo.t_id = type_lookup(body->t, ctx, smt);
    }

    forward_token(it, 1);
    return base;
})
