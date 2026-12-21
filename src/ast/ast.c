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

static ast_node_t* _copy_node(ast_node_t* n, int sp, int sib, int chld, ast_node_t* stp, map_t* copied);

static ast_node_t* _copy_child(ast_node_t* child, ast_node_t* stp, map_t* copied) {
    if (!child || (child->t && child == stp)) return NULL;

    ast_node_t* existing = NULL;
    if (map_get(copied, (long)child, (void**)&existing)) return existing;
    return _copy_node(child, 0, 0, 1, stp, copied);
}

static void _copy_list(list_t* src, list_t* dst, ast_node_t* stp, map_t* copied) {
    list_init(dst);
    foreach (ast_node_t* child, src) {
        ast_node_t* copy = _copy_child(child, stp, copied);
        if (copy) list_add(dst, copy);
    }
}

static ast_node_t* _copy_node(ast_node_t* n, int sp, int sib, int chld, ast_node_t* stp, map_t* copied) {
    if (!n) return NULL;

    ast_node_t* existing = NULL;
    if (map_get(copied, (long)n, (void**)&existing)) return existing;

    ast_node_t* dst = AST_create_node(TKN_copy_token(n->t));
    if (!dst) return NULL;
    map_put(copied, (long)n, dst);

    dst->bt = dst->t;
    str_memcpy(&dst->sinfo, &n->sinfo, sizeof(syntax_info_t));

    if (chld && n->c) {
        if (!(n->c->t && n->c == stp)) {
            dst->c = _copy_node(n->c, 0, 1, 1, stp, copied);
            ast_node_t* cn = dst->c;
            while (cn) {
                cn->p = dst;
                cn = cn->siblings.n;
            }
        }
    }

    if (sib && n->siblings.n) {
        if (!(n->siblings.n->t && n->siblings.n == stp)) {
            dst->siblings.n = _copy_node(n->siblings.n, 0, 1, 1, stp, copied);

            ast_node_t* tail = dst->siblings.n;
            while (tail && tail->siblings.n) {
                tail = tail->siblings.n;
            }

            dst->siblings.t = tail;
        }
    }

    switch (n->bt ? (int)n->bt->t_type : (n->t ? (int)n->t->t_type : -1)) {
        case START_TOKEN: {
            _copy_list(&n->start_node.args, &dst->start_node.args, stp, copied);
            dst->start_node.body = _copy_child(n->start_node.body, stp, copied);
            break;
        }
        case SWITCH_TOKEN: {
            dst->switch_node.cond = _copy_child(n->switch_node.cond, stp, copied);
            _copy_list(&n->switch_node.cases, &dst->switch_node.cases, stp, copied);
            break;
        }
        case SCOPE_TOKEN:       _copy_list(&n->scope_node.body, &dst->scope_node.body, stp, copied);               break;
        case SYSCALL_TOKEN:     _copy_list(&n->syscall_node.args, &dst->syscall_node.args, stp, copied);           break;
        case INITIALIZER_TOKEN: _copy_list(&n->decl_value_node.values, &dst->decl_value_node.values, stp, copied); break;
        case FUNC_NAME_TOKEN:
        case CALL_ADDR_TOKEN: {
            dst->func_name_node.ret_type = _copy_child(n->func_name_node.ret_type, stp, copied);
            _copy_list(&n->func_name_node.generics, &dst->func_name_node.generics, stp, copied);
            break;
        }
        default: {
            ast_node_t** src_ext = (ast_node_t**)&n->array_decl_node;
            ast_node_t** dst_ext = (ast_node_t**)&dst->array_decl_node;
            for (int i = 0; i < (int)(sizeof(ast_array_decl_node_t) / sizeof(ast_node_t*)); i++) {
                dst_ext[i] = _copy_child(src_ext[i], stp, copied);
            }

            break;
        }
    }

    if (sp) dst->p = NULL;
    return dst;
}

ast_node_t* AST_copy_node(ast_node_t* n, int sp, int sib, int chld, ast_node_t* stp) {
    if (!n) return NULL;
    map_t copied;
    if (!map_init(&copied, MAP_NO_CMP)) return NULL;
    ast_node_t* dst = _copy_node(n, sp, sib, chld, stp, &copied);
    map_free(&copied);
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

    if (found) child->siblings.n = child->p = NULL;
    return found;
}

static void _unload_node(ast_node_t* node, set_t* visited);

static void _unload_list(list_t* list, set_t* visited) {
    foreach (ast_node_t* child, list) {
        _unload_node(child, visited);
    }

    list_free(list);
}

static void _unload_node(ast_node_t* node, set_t* visited) {
    if (!node || set_has(visited, node)) return;
    set_add(visited, node);

    _unload_node(node->c, visited);
    _unload_node(node->siblings.n, visited);

    switch (node->bt ? (int)node->bt->t_type : -1) {
        case START_TOKEN: {
            _unload_list(&node->start_node.args, visited);
            _unload_node(node->start_node.body, visited);
            break;
        }
        case SWITCH_TOKEN: {
            _unload_node(node->switch_node.cond, visited);
            _unload_list(&node->switch_node.cases, visited);
            break;
        }
        case SCOPE_TOKEN:       _unload_list(&node->scope_node.body, visited);        break;
        case SYSCALL_TOKEN:     _unload_list(&node->syscall_node.args, visited);      break;
        case INITIALIZER_TOKEN: _unload_list(&node->decl_value_node.values, visited); break;
        case FUNC_NAME_TOKEN:
        case CALL_ADDR_TOKEN: {
            _unload_node(node->func_name_node.ret_type, visited);
            _unload_list(&node->func_name_node.generics, visited);
            break;
        }
        default: {
            ast_node_t** ext = (ast_node_t**)&node->array_decl_node;
            for (int i = 0; i < (int)(sizeof(ast_array_decl_node_t) / sizeof(ast_node_t*)); i++) {
                _unload_node(ext[i], visited);
            }

            break;
        }
    }

    TKN_unload_token(node->bt);
    list_free_force_op(&node->annots, (int (*)(void*))ANNOT_destroy_annotation);
    mm_free(node);
}

int AST_unload(ast_node_t* node) {
    if (!node) return 0;
    set_t visited;
    set_init(&visited, SET_NO_CMP);
    _unload_node(node, &visited);
    set_free(&visited);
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
static hash_t _hash_ast_node(ast_node_t* n, int s, int no_name, token_type_t stp);

static int _hash_child(ast_node_t* child, hash_t* hash, int no_name, token_type_t stp) {
    *hash ^= _hash_ast_node(child, 0, no_name, stp) + 0xDEAD;
    return 1;
}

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
    AST_visit_node(n, _hash_child, &hash, no_name, stp);
    return hash;
}

hash_t AST_hash_node(ast_node_t* node) {
    return _hash_ast_node(node, 0, 0, -1);
}

hash_t AST_hash_node_stop(ast_node_t* node, int no_name, token_type_t stp) {
    return _hash_ast_node(node, 1, no_name, stp);
}