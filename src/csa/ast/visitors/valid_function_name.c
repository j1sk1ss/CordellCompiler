#include <csa/ast/visitors/checkers.h>

static inline char* _format_name(int t) {
    switch (t) {
        case 0:  return "camelCase";
        case 1:  return "PascalCase";
        case 2:  return "Kebab-Case";
        case 3:  return "snake_case";
        default: return "unknown";
    }
}

static int _determine_string_style(char* s) {
    int has_upper      = 0;
    int has_hyphen     = 0;
    int has_underscore = 0;
    if (!s || !*s) return -1;

    for (char *p = s; *p; p++) {
        if (str_isupper(*p)) has_upper      = 1;
        if (*p == '-')       has_hyphen     = 1;
        if (*p == '_')       has_underscore = 1;
    }

    if (has_hyphen && !has_underscore) {
        for (char *p = s; *p; p++) {
            if (*p != '-' && !str_islower((unsigned char)*p) && !str_isdigit((unsigned char)*p)) {
                return -1;
            }
        }

        return 2;
    }

    if ((!has_upper || has_underscore) && !has_hyphen) {
        int at_start = 1;
        for (char *p = s; *p; p++) {
            if (*p != '_' && !str_islower((unsigned char)*p) && !str_isdigit((unsigned char)*p) && !at_start) {
                return -1;
            }

            if (*p != '_' && str_islower((unsigned char)*p)) at_start = 0;
        }

        return 3;
    }

    if (!has_hyphen && !has_underscore && str_islower((unsigned char)s[0])) {
        for (char *p = s; *p; p++) {
            if (!str_isalnum((unsigned char)*p)) {
                return -1;
            }
        }

        return 0;
    }

    if (!has_hyphen && !has_underscore && str_isupper((unsigned char)s[0])) {
        for (char *p = s; *p; p++) {
            if (!str_isalnum((unsigned char)*p)) {
                return -1;
            }
        }

        return 1;
    }

    return -1;
}

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    ast_node_t* fname = nd->function_node.name;
    if (!fname) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(fname->sinfo.v_id, &fi, &ctx->smt->f)) {
        ASTVIS_ERROR(
            ctx, &fname->t->finfo,
            "Function '%s' is not registered. Check previous logs.",
            fname->t->body->body
        );

        return 0;
    }

    if (
        fi.name->body[0] == '_' && 
        (fi.name->len(fi.name) > 0 && fi.name->body[1] == '_')
    ) {
        ASTVIS_WARNING(
            ctx, &fname->t->finfo,
            "Function '%s' starts with an underscore. Names beginning with an underscore are reserved for the compiler. "
            "Rename it or ignore this warning at your own risk.",
            fname->t->body->body
        );
    }

    if (fi.name->requals(fi.name, "chloe")) {
        ASTVIS_INFO(ctx, &fname->t->finfo, "You used 'Chloe' as a function name, and I'm not happy about it.");
    }
    else if (fi.name->requals(fi.name, "max&chloe")) {
        ASTVIS_INFO(
            ctx, &fname->t->finfo,
            "You used 'Max' and 'Chloe' as a function name; this is the worst possible name."
        );
    }
    else if (fi.name->requals(fi.name, "fang")) {
        ASTVIS_INFO(
            ctx, &fname->t->finfo,
            "You used 'Fang' as a function dragon-name. Now let's play some guitar songs, I guess? "
            "Also, this type of warning is pretty annoying, isn't it? But why did you call a function with such a name?"
        );
    }

    int name_format = _determine_string_style(fi.name->body);
    if (name_format != 3) {
        ASTVIS_INFO(
            ctx, &fname->t->finfo,
            "Function name '%s' is not in snake_case (current style: '%s'). Consider renaming the function.",
            fi.name->body, _format_name(name_format)
        );
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.valid_function_name",
    .trg     = FUNCTION_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_VALID_FUNCTION_NAME_get_visitor() {
    return &_visitor;
}
