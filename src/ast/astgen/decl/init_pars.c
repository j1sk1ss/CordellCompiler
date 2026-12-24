#include <ast/astgen/astgen.h>

DEFINE_PARSER(cpl_parse_declaration_value, {
    long long const_length = -1;
    if (carry) const_length = *((long long*)carry);
    ast_node_t* base = NULL;

    if (consume_token_before(it, ASSIGN_TOKEN)) {
        token_t* tkn = TKN_copy_token(CURRENT_TOKEN);
        PARSER_ASSERT(!tkn, NULL, "Can't copy the declaration value token!");
        tkn->t_type = INITIALIZER_TOKEN;
        base = AST_create_node_bt(tkn);
        PARSER_ASSERT(!base, NULL, "Can't create a base for a declaration value!");
        list_init(&base->decl_value_node.values);

        forward_token(it, 1);
        switch (CURRENT_TOKEN->t_type) {
            case OPEN_BLOCK_TOKEN: {
                long long act_size = 0;
                forward_token(it, 1);
                while (CURRENT_TOKEN && CURRENT_TOKEN->t_type != CLOSE_BLOCK_TOKEN) {
                    if (CURRENT_TOKEN->t_type == COMMA_TOKEN) {
                        forward_token(it, 1);
                        continue;
                    }

                    ast_node_t* elem = cpl_parse_expression(it, ctx, smt, 1);
                    PARSER_ASSERT(!elem, base, "Error during parsing of the array's initial element!");
                    list_add(&base->decl_value_node.values, elem);
                    const_length = MAX(const_length, act_size++);
                }

                PARSER_ASSERT(
                    !CURRENT_TOKEN || CURRENT_TOKEN->t_type != CLOSE_BLOCK_TOKEN, base,
                    "Expected the '}' token after the declaration value!"
                );
                forward_token(it, 1);
                break;
            }
            case STRING_VALUE_TOKEN: {
                ast_node_t* elem = AST_create_node(CURRENT_TOKEN);
                PARSER_ASSERT(!elem, base, "Error during parsing of the array's initial element!");
                var_lookup(elem, ctx, smt);
                list_add(&base->decl_value_node.values, elem);
                const_length = MAX(const_length, CURRENT_TOKEN->body->len(CURRENT_TOKEN->body) + 1);
                forward_token(it, 1);
                break;
            }
            default: {
                ast_node_t* value_node = cpl_parse_expression(it, ctx, smt, 1);
                PARSER_ASSERT(!value_node, base, "Error during parsing of a declaration statement!");
                list_add(&base->decl_value_node.values, value_node);
                break;
            }
        }
    }

    if (carry) *((long long*)carry) = const_length;
    return base;
})
