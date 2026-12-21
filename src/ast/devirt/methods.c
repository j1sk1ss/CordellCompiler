#include <ast/devirt.h>

static int _cut_container_node(ast_node_t* node, string_t* container, queue_t* funcs);

static int _cut_child(ast_node_t* child, string_t* container, queue_t* funcs) {
    return _cut_container_node(child, container, funcs);
}

static int _cut_container_list(list_t* body, string_t* container, queue_t* funcs) {
    list_t cut;
    list_init(&cut);
    foreach (ast_node_t* child, body) {
        if (
            container && child && child->t &&
            (child->t->t_type == FUNC_PROT_TOKEN || child->t->t_type == FUNC_TOKEN)
        ) {
            method_t* pack = (method_t*)mm_malloc(sizeof(method_t));
            if (pack) {
                pack->func   = child;
                pack->prefix = container;
                queue_push(funcs, pack);
                list_add(&cut, child);
            }

            continue;
        }

        _cut_container_node(child, container, funcs);
    }

    foreach (ast_node_t* child, &cut) list_remove(body, child);
    list_free(&cut);
    return 1;
}

static int _cut_container_node(ast_node_t* node, string_t* container, queue_t* funcs) {
    if (!node) return 0;
    if (node->t && node->t->t_type == CONTAINER_TOKEN) {
        ast_node_t* name = node->container_node.name;
        ast_node_t* body = node->container_node.body;
        string_t* cname = name && name->t ? name->t->body : container;
        if (body && body->t && body->t->t_type == SCOPE_TOKEN) {
            _cut_container_list(&body->scope_node.body, cname, funcs);
        }

        return 1;
    }

    if (node->t && node->t->t_type == SCOPE_TOKEN) {
        _cut_container_list(&node->scope_node.body, container, funcs);
        return 1;
    }

    AST_visit_node(node, _cut_child, container, funcs);
    return 1;
}

int AST_DVRT_move_container_functions(ast_node_t* root, queue_t* out) {
    return _cut_container_node(root, NULL, out);
}
