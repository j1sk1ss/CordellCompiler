#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_defer, {
    ast_node_t* base = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!base, NULL, "Can't create a base for a defer!");
    
    consume_token_after(it, DEFER_TOKEN);
    ast_node_t* buffer = cpl_parse_expression(it, ctx, smt, 1);
    PARSER_ASSERT(!buffer, base, "Error during the defer body parse! defer call()!");
    base->defer_node.call = buffer;

    PARSER_ASSERT(buffer->t->t_type != CALLING_TOKEN, base, "Defer works only with function calls!");
    if (CURRENT_TOKEN) consume_token_after(it, DELIMITER_TOKEN);
    return base;
})