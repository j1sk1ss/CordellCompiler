#ifndef ASTGEN_EXPR_NODE_H_
#define ASTGEN_EXPR_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* left;
    ast_node_t* right;
} ast_binary_node_t;

typedef struct {
    ast_node_t* target;
    ast_node_t* index;
} ast_indexation_node_t;

typedef struct {
    ast_node_t* owner;
    ast_node_t* member;
} ast_member_access_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
