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
    ast_node_t* fname = nd->c;
    if (!fname) return 1;

    func_info_t fi;
    if (!FNTB_get_info_id(fname->sinfo.v_id, &fi, &ctx->smt->f)) {
        SEMANTIC_ERROR(
            " %s Function='%s' is not registered for some reason! Check previous logs!",
            FMT_LOC(&fname->t->finfo), fname->t->body->body
        );

        return 0;
    }

    if (
        fi.name->body[0] == '_' && 
        (fi.name->len(fi.name) > 0 && fi.name->body[1] == '_')
    ) {
        SEMANTIC_WARNING(
            " %s Function '%s' has an underscore symbol at the name's start! These functions (with an underscore) are allocated for the compiler. "
            "Consider to rename it, or save the same name and igone this warning, but be ready to face some possible fatal outcomes. In other words: "
            "This action will have consequences.",
            FMT_LOC(&fname->t->finfo), fname->t->body->body
        );
    }

    if (fi.name->requals(fi.name, "chloe")) {
        SEMANTIC_INFO(
            " %s Used 'Chloe' as a function name, and I'm not happy about it.",
            FMT_LOC(&fname->t->finfo)
        );
    }
    else if (fi.name->requals(fi.name, "max&chloe")) {
        SEMANTIC_INFO(
            " %s Used 'Max' and 'Chloe' as a function name, and this is the worst name that is possible.", 
            FMT_LOC(&fname->t->finfo)
        );
    }
    else if (fi.name->requals(fi.name, "fang")) {
        SEMANTIC_INFO(
            " %s Used 'Fang' as a function dragon-name, and now let's play some guitar songs, I guess? "
            "Also, this type of a warning is pretty annoing, isn't it? But why did you call a function with such a name?", 
            FMT_LOC(&fname->t->finfo)
        );
    }
    
    int name_format = _determine_string_style(fi.name->body);
    if (name_format != 3) {
        SEMANTIC_INFO(
            " %s Function name='%s' isn't in the 'snake' case! Current case is '%s', consider to rename the function.", 
            FMT_LOC(&fname->t->finfo), fi.name->body, _format_name(name_format)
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
