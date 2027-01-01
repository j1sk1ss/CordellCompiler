/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef UTILS_H_
#define UTILS_H_

typedef unsigned long      hash_t;   // hash values
typedef unsigned long long big_id_t; // any very big value

typedef __int128 big_int_t __attribute__((aligned(8)));

#define _CONDITIONAL_CASE_1(a)          case a:
#define _CONDITIONAL_CASE_2(a, ...)     case a: _CONDITIONAL_CASE_1(__VA_ARGS__)
#define _CONDITIONAL_CASE_3(a, ...)     case a: _CONDITIONAL_CASE_2(__VA_ARGS__)
#define _CONDITIONAL_CASE_4(a, ...)     case a: _CONDITIONAL_CASE_3(__VA_ARGS__)
#define _CONDITIONAL_CASE_5(a, ...)     case a: _CONDITIONAL_CASE_4(__VA_ARGS__)
#define _CONDITIONAL_CASE_6(a, ...)     case a: _CONDITIONAL_CASE_5(__VA_ARGS__)
#define _CONDITIONAL_CASE_7(a, ...)     case a: _CONDITIONAL_CASE_6(__VA_ARGS__)
#define _CONDITIONAL_CASE_8(a, ...)     case a: _CONDITIONAL_CASE_7(__VA_ARGS__)
#define _CONDITIONAL_CASE_N(_1, _2, _3, _4, _5, _6, _7, _8, N, ...) N
#define _CONDITIONAL_CASE_COUNT(...) _CONDITIONAL_CASE_N(__VA_ARGS__, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#define _CONDITIONAL_CASE_CAT(a, b)  a##b
#define _CONDITIONAL_CASE_CAT_(a, b) _CONDITIONAL_CASE_CAT(a, b)
#define _CONDITIONAL_CASE_CASES(...) \
    _CONDITIONAL_CASE_CAT_(_CONDITIONAL_CASE_, _CONDITIONAL_CASE_COUNT(__VA_ARGS__))(__VA_ARGS__)

/* If case options are used only under a condition, this macro will
   simplify them. Options are passed as a parenthesized list. */
#define CONDITIONAL_CASE(options, condition, ...)           \
    _CONDITIONAL_CASE_CASES options                         \
    if ((condition)) {                                      \
        __VA_ARGS__                                         \
    } else {                                                \
        break;                                              \
    }

#define ACTION_ON_BITNESS(val, c, uc, s, us, i, ui, l, ul) \
    do {                                                   \
        if (val <= CHAR_MAX)       { c  }                  \
        else if (val <= UCHAR_MAX) { uc }                  \
        else if (val <= SHRT_MAX)  { s  }                  \
        else if (val <= USHRT_MAX) { us }                  \
        else if (val <= INT_MAX)   { i  }                  \
        else if (val <= UINT_MAX)  { ui }                  \
        else if (val <= LONG_MAX)  { l  }                  \
        else                       { ul }                  \
    } while (0);

/* General status-code collection. Can be used in every function
   that returns a value like a status code. */
typedef enum {
    CRITICAL_ERROR  = -1,
    GENERAL_ERROR   = 0,
    GENERAL_SUCCESS = 1
} status_code_t;

#endif