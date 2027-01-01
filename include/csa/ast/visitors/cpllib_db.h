/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef AST_VISITORS_CPLLIB_DB_H_
#define AST_VISITORS_CPLLIB_DB_H_

#include <std/map.h>
#include <std/str.h>

typedef struct {
    char*  name;
    char** headers; /* NULL-terminated list of declaring headers */
} cpllib_symbol_t;

cpllib_symbol_t* CPLLIB_DB_find(string_t* name);

#endif
