#ifndef ASTGEN_ARRDECL_NODE_H_
#define ASTGEN_ARRDECL_NODE_H_

typedef struct ast_node ast_node_t;

typedef struct {
    ast_node_t* length;
    ast_node_t* type;
} ast_array_type_node_t;

typedef struct {
    ast_node_t* name;
    ast_node_t* length;
    ast_node_t* type;
    ast_node_t* init;
} ast_array_decl_node_t;

#ifndef AST_NODE_PARS_INCLUDE
#include <ast/astgen/astgen.h>
#endif

#endif
