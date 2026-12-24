#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_breakpoint, {
    ast_node_t* node = AST_create_node(CURRENT_TOKEN);
    PARSER_ASSERT(!node, NULL, "Can't create a base for a 'lis' statement!");
    
    if (consume_token_before(it, STRING_VALUE_TOKEN)) {
        ast_node_t* info = AST_create_node(CURRENT_TOKEN);
        PARSER_ASSERT(!info, node, "Can't create a base for a 'lis' message!");
        PARSER_ASSERT(
            (info->sinfo.v_id = STTB_add_info(info->t->body, STR_COMMENT, &smt->s)) == NO_SYMBOL_ID, node,
            "Can't register a comment for a 'lis' statement!"
        );

        node->breakpoint_node.message = info;
        consume_token_after(it, STRING_VALUE_TOKEN);
    }

    consume_token_after(it, DELIMITER_TOKEN);
    return node;
})
