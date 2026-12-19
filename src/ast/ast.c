#include <ast/ast.h>

ast_node_t* AST_create_node(token_t* tkn) {
    ast_node_t* node = mm_malloc(sizeof(ast_node_t));
    if (!node) return NULL;
    str_memset(node, 0, sizeof(ast_node_t));
    node->t          = tkn;
    node->sinfo.v_id = node->sinfo.t_id = node->sinfo.s_id = NO_SYMBOL_ID;
    list_init(&node->annots);
    return node;
}

ast_node_t* AST_create_node_bt(token_t* tkn) {
    ast_node_t* node = AST_create_node(tkn);
    if (!node) return NULL;
    node->bt = tkn;
    return node;
}

static ast_node_t* _find_copied_node(ast_node_t* src, ast_node_t* dst, ast_node_t* target) {
    if (!src || !dst || !target) return NULL;
    if (src == target) return dst;

    ast_node_t *sc = src->c, *dc = dst->c;
    while (sc && dc) {
        if (sc == target) return dc;
        sc = sc->siblings.n;
        dc = dc->siblings.n;
    }

    sc = src->c;
    dc = dst->c;
    while (sc && dc) {
        ast_node_t* found = _find_copied_node(sc, dc, target);
        if (found) return found;
        sc = sc->siblings.n;
        dc = dc->siblings.n;
    }

    return NULL;
}

static void _sync_scope_node(ast_node_t* node) {
    if (!node || !node->t || node->t->t_type != SCOPE_TOKEN) return;
    node->scope_node.body = node->c;
    node->block_node.body = node->c;
    node->call_args_node.args = node->c;
}

ast_node_t* AST_copy_node(ast_node_t* n, int sp, int sib, int chld, ast_node_t* stp) {
    if (!n) return NULL;
    ast_node_t* dst = AST_create_node(TKN_copy_token(n->t));
    if (!dst) return NULL;

    dst->bt = dst->t;
    str_memcpy(&dst->sinfo, &n->sinfo, sizeof(syntax_info_t));

    if (chld && n->c) {
        if (!(n->c->t && n->c == stp)) {
            dst->c = AST_copy_node(n->c, 0, 1, 1, stp);
            ast_node_t* cn = dst->c;
            while (cn) {
                cn->p = dst;
                cn = cn->siblings.n;
            }
        }
    }

    if (sib && n->siblings.n) {
        if (!(n->siblings.n->t && n->siblings.n == stp)) {
            dst->siblings.n = AST_copy_node(n->siblings.n, 0, 1, 1, stp);

            ast_node_t* tail = dst->siblings.n;
            while (tail && tail->siblings.n) {
                tail = tail->siblings.n;
            }

            dst->siblings.t = tail;
        }
    }

    ast_node_t** src_ext = (ast_node_t**)&n->array_decl_node;
    ast_node_t** dst_ext = (ast_node_t**)&dst->array_decl_node;
    for (int i = 0; i < (int)(sizeof(ast_array_decl_node_t) / sizeof(ast_node_t*)); i++) {
        dst_ext[i] = src_ext[i] ? _find_copied_node(n, dst, src_ext[i]) : NULL;
    }

    _sync_scope_node(dst);
    if (sp) dst->p = NULL;
    return dst;
}

int AST_add_node(ast_node_t* parent, ast_node_t* child) {
    if (!parent || !child) return 0;
    child->p = parent;
    if (!parent->c) parent->c = child;
    else {
        ast_node_t* sibling = parent->c;
        if (!sibling->siblings.n) {
            sibling->siblings.n = child;
            sibling->siblings.t = child;
        }
        else {
            sibling->siblings.t->siblings.n = child;
            sibling->siblings.t = child;
        }
    }

    _sync_scope_node(parent);
    return 1;
}

int AST_insert_node(ast_node_t* parent, ast_node_t* child) {
    if (!parent || !child) return 0;
    child->p = parent;
    if (!parent->c) {
        parent->c         = child;
        child->siblings.n = child->siblings.t = NULL;
    }
    else {
        ast_node_t* old_first = parent->c;
        child->siblings.n     = old_first;
        child->siblings.t     = old_first->siblings.t ? old_first->siblings.t : old_first;
        parent->c             = child;
    }

    _sync_scope_node(parent);
    return 1;
}

int AST_remove_node(ast_node_t* parent, ast_node_t* child) {
    if (!parent || !child) return 0;

    int found = 0;
    ast_node_t* prev    = NULL;
    ast_node_t* current = parent->c;
    while (current) {
        if (current == child) {
            if (prev) prev->siblings.n = current->siblings.n;
            else      parent->c = current->siblings.n;
            found = 1;
            break;
        }

        prev    = current;
        current = current->siblings.n;
    }

    if (found) {
        child->siblings.n = child->p = NULL;
        _sync_scope_node(parent);
    }

    return found;
}

int AST_unload(ast_node_t* node) {
    if (!node) return 0;
    AST_unload(node->c);
    AST_unload(node->siblings.n);
    TKN_unload_token(node->bt);
    list_free_force_op(&node->annots, (int (*)(void*))ANNOT_destroy_annotation);
    mm_free(node);
    return 1;
}

/* Recursively hash the input node.
   Params:
       - `n` - Input node.
       - `s` - Hash the sibling node?
               Note: If 1 - This function will use
                     a hash from the sibling node.
       - `stp` - Stop token type.
   
   Returns a hash based on the provided node. */
static hash_t _hash_ast_node(ast_node_t* n, int s, int no_name, token_type_t stp) {
    if (!n || !n->t || n->t->t_type == stp) return 0;
    hash_t hash = 0xF123;
    if (n->t && n->t->t_type == CUSTOM_VARIABLE_TOKEN) {
        if (
            no_name && 
            n->p && n->p->t && n->p->t->body
        ) hash ^= n->p->t->body->hash;
        else hash *= n->sinfo.t_id;
    }

    if (n->t) hash ^= TKN_hash_token(n->t, no_name);
    hash += crc64((const unsigned char*)&hash, sizeof(hash_t), 0xDEAD);
    hash *= 0x123321;
    if (s) hash ^= _hash_ast_node(n->siblings.n, 1, no_name, stp) + 0xDEAD;
    hash ^= _hash_ast_node(n->c, 1, no_name, stp) + 0xDEAD;
    return hash;
}

hash_t AST_hash_node(ast_node_t* node) {
    return _hash_ast_node(node, 0, 0, -1);
}

hash_t AST_hash_node_stop(ast_node_t* node, int no_name, token_type_t stp) {
    return _hash_ast_node(node, 1, no_name, stp);
}