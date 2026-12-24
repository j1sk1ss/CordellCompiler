#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_switch, {
    token_t* tkn = TKN_copy_token(CURRENT_TOKEN);
    PARSER_ASSERT(!tkn, NULL, "Can't copy the 'switch' statement token!");
    ast_node_t* base = AST_create_node_bt(tkn);
    PARSER_ASSERT(!base, NULL, "Can't create a base for a 'switch' structure!");
 
    stack_top(&ctx->scopes.stack, (void**)&base->sinfo.s_id);
    DUMP_ANNOTATION_TO_NODE(ctx, base);

    consume_token_after(it, SWITCH_TOKEN);
    ast_node_t* stmt = cpl_parse_expression(it, ctx, smt, 1);
    PARSER_ASSERT(!stmt, base, "Error during the parsing of the 'switch' statement!");
    base->switch_node.cond = stmt;
    list_init(&base->switch_node.cases);

    PARSER_ASSERT(
        !consume_token_before(it, OPEN_BLOCK_TOKEN), base,
        "Expected the 'OPEN_BLOCK_TOKEN' token during parse of the 'switch' statement!"
    );

    consume_token_after(it, OPEN_BLOCK_TOKEN);
    while (
        CURRENT_TOKEN->t_type == CASE_TOKEN    || 
        CURRENT_TOKEN->t_type == DEFAULT_TOKEN ||
        CURRENT_TOKEN->t_type == ANNOTATION_TOKEN 
    ) {
        if (CURRENT_TOKEN->t_type == ANNOTATION_TOKEN) {
            cpl_parse_annot(it, ctx, smt, carry);
            continue;
        }

        ast_node_t* case_node = AST_create_node(CURRENT_TOKEN);
        PARSER_ASSERT(!case_node, base, "Can't create a base for the case in the 'switch' statement!");
        list_add(&base->switch_node.cases, case_node);

        DUMP_ANNOTATION_TO_NODE(ctx, case_node);

        if (CURRENT_TOKEN && consume_token_after(it, CASE_TOKEN)) {
            ast_node_t* case_stmt = cpl_parse_expression(it, ctx, smt, 1);
            case_node->case_node.value = case_stmt;
        }

        ast_node_t* case_body = NULL;
        if (!consume_token_before(it, OPEN_BLOCK_TOKEN)) case_body = cpl_parse_line_scope(it, ctx, smt, 1);
        else                                             case_body = cpl_parse_scope(it, ctx, smt, 1);

        PARSER_ASSERT(!case_body, base, "Error during the parsing process for the case!");
        case_node->case_node.body = case_body;
    }

    consume_token_after(it, CLOSE_BLOCK_TOKEN);
    return base;
})
