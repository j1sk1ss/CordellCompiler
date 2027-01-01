/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef SECTB_H_
#define SECTB_H_

#include <std/mm.h>
#include <std/map.h>
#include <std/set.h>
#include <std/str.h>
#include <std/list.h>
#include <symtab/symtab_id.h>

typedef enum {
    SECTION_ELEMENT_VARIABLE,
    SECTION_ELEMENT_FUNCTION,
    SECTION_ELEMENT_STRING,
    SECTION_ELEMENT_VTABLE
} section_elem_type_t;

typedef struct {
    string_t*  name;
    set_t      vars; /* :symbol_id_t */
    set_t      func; /* :symbol_id_t */
    set_t      strs; /* :symbol_id_t */
    set_t      vtab; /* :symbol_id_t */
    int        align;
    struct {
        list_t vars;
        list_t func;
        list_t strs;
        list_t vtab;
    } sorted;
} section_info_t;

typedef struct {
    map_t      sectb;    /* :section_info_t */
    struct {
        list_t sectb;
    } sorted;
} sectb_ctx_t;

int SCTB_move_to_section(string_t* section, int align, symbol_id_t id, section_elem_type_t t, sectb_ctx_t* ctx);
int SCTB_add_to_section(string_t* section, int align, symbol_id_t id, section_elem_type_t t, sectb_ctx_t* ctx);
string_t* SCTB_get_section_name(symbol_id_t id, section_elem_type_t t, sectb_ctx_t* ctx);
int SCTB_get_section(list_t* out, string_t* section, section_elem_type_t t, sectb_ctx_t* ctx);
int SCTB_unload(sectb_ctx_t* ctx);

#endif
