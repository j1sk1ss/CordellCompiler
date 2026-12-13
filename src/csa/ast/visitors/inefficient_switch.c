#include <csa/ast/visitors/checkers.h>

static int _check(AST_VISITOR_ARGS) {
    AST_VISITOR_ARGS_USE;
    int case_count = 0;
    for (
        ast_node_t* ccase = nd->c->siblings.n->c; 
        ccase; 
        ccase = ccase->siblings.n
    ) case_count++;
    
    int straight = 0, binary = 0, jtable = 0;
    foreach (annotation_t* annot, &nd->annots) {
        if (annot->t == SWITCH_ANNOTATION) {
            annotations_summary_t as;
            ANNOT_read_annotation(annot, &as);
            switch (as.switch_type) {
                case SELECT_JTABLE:   jtable   = 1; break;
                case SELECT_BINARY:   binary   = 1; break;
                case SELECT_STRAIGHT: straight = 1; break;
            }

            break;
        }
    }

    if (!straight && !binary && !jtable) return 1;
    else {
        SEMANTIC_WARNING(
            " %s Switch statement here has a custom annotation. Be aware that it will change code generation and may lower the final performance!", 
            FMT_LOC(&nd->t->finfo)
        );
    }

    if (case_count < 5 && binary) {
        SEMANTIC_WARNING(
            " %s Switch statement here has '%i' cases and uses the binary search. Consider to use @[select(straight)].", 
            FMT_LOC(&nd->t->finfo), case_count
        );
        REBUILD_CODE_1TRG(nd, nd);
        return 0;
    }

    if (case_count > 10 && straight) {
        SEMANTIC_WARNING(
            " %s Switch statement here has '%i' cases and uses the straight search. Consider to use @[select(binary)].", 
            FMT_LOC(&nd->t->finfo), case_count
        );
        REBUILD_CODE_1TRG(nd, nd);
        return 0;
    }

    return 1;
}

static ast_visitor_t _visitor = {
    .name    = "ast.inefficient_switch",
    .trg     = SWITCH_NODE,
    .level   = ATTENTION_LOW_LEVEL,
    .perform = _check,
};

ast_visitor_t* ASTVIS_INEFFICIENT_SWITCH_get_visitor() {
    return &_visitor;
}
