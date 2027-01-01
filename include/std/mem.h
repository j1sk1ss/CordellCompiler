/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef MEM_H_
#define MEM_H_

void* str_memcpy(void* dst, const void* src, unsigned long n);
int str_memcmp(void* dst, const void* src, unsigned long n);
void* str_memset(void* ptr, unsigned char v, unsigned long n);
unsigned long long str_dob2bits(double d);
double str_bits2dob(unsigned long long b);

#endif