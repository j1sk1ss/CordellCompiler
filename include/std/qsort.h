/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef QSORT_H_
#define QSORT_H_

#include <std/mm.h>

int sort_qsort(void* arr, int arr_size, int el_size, int (*cmp)(const void*, const void*));

#endif