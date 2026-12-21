#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    if (nd->t->t_type != CALLING_TOKEN) return 1;

    ast_node_t* callee = nd->call_node.callee;
    if (!callee || !callee->t || callee->t->t_type != UNKNOWN_STRING_TOKEN) return 1;
    if (!callee->t->body) return 1;

    cpllib_symbol_t* symbol = CPLLIB_DB_find(callee->t->body);
    if (!symbol) return 1;

    char headers[512] = { 0 };
    size_t offset = 0;
    int count = 0;
    for (int i = 0; symbol->headers[i]; i++) {
        offset += snprintf(headers + offset, sizeof(headers) - offset, "%s<%s>", i ? ", " : "", symbol->headers[i]);
        if (offset >= sizeof(headers)) break;
        count++;
    }

    if (count == 1) {
        ASTVIS_WARNING(
            ctx, &callee->t->finfo,
            "Unknown function '%s'. It may be declared in %s; add '#include <%s>'.",
            symbol->name, headers, symbol->headers[0]
        );
    }
    else {
        ASTVIS_WARNING(
            ctx, &callee->t->finfo,
            "Unknown function '%s'. It may be declared in one of %s; add the matching include.",
            symbol->name, headers
        );
    }

    REBUILD_CODE_1TRG(nd, callee);
    return 0;
}

static ast_visitor_t _visitor = {
    .name    = "ast.missing_cpllib_include",
    .trg     = CALL_NODE,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_MISSING_CPLLIB_INCLUDE_get_visitor() {
    return &_visitor;
}
