/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef MARKUP_H_
#define MARKUP_H_

#include <std/map.h>
#include <std/str.h>
#include <std/hash.h>
#include <std/list.h>
#include <prep/dict.h>
#include <prep/token.h>

/* Preparing tokens list for parsing tree.
   We mark every token by command / symbol ar value type.
   Params:
       - `tkn` - Tokens list.
   
   Return -1 if something goes wrong.
   Returns 1 if markup succeeds. */
int MRKP_mnemonics(list_t* tkn);

/* Iterate throught tokens and mark variables. 
   Params:
       - `tkn` - Tokens list.
   
   Return -1 if something goes wrong.
   Returns 1 if markup succeeds. */
int MRKP_variables(list_t* tkn);

#endif