/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef FILE_H_
#define FILE_H_

#include <std/str.h>
#include <sys/stat.h>

int is_same_file(string_t* a, string_t* b);
int is_same_dir(string_t* a, string_t* b);
int get_dir_distance(string_t* a, string_t* b);

#endif
