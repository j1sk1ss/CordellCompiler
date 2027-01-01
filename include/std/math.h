/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef MATH_H_
#define MATH_H_

#define ALIGN(x, b)     (((x) + (b) - 1) & ~((b) - 1))
#define ALIGN_MOD(a, b) (((a) % (b)) < 0 ? (((a) % (b)) + 16 ): ((a) % (b)))
#define MIN(a,b)        (((a) < (b)) ? (a) : (b))
#define MAX(a,b)        (((a) > (b)) ? (a) : (b))
#define ABS(x)          ((x) < 0 ? -(x) : (x))

double mth_pow(double base, int exp);
long mth_log2(long x);
long mth_sqrt(long x);

#endif