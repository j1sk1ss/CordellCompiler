/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef WARNS_H_
#define WARNS_H_

typedef enum {
    ATTENTION_UNKNOWN_LEVEL = 0, /* Unknown attention level. Will fire a warning only with all warns enabled  */
    ATTENTION_LOW_LEVEL     = 1, /* Low level of an attantion. Will fire a warning with a low level enabled   */
    ATTENTION_MEDIUM_LEVEL  = 2, /* Mid level of an attantion. Will fire a warning with a mid level enabled   */
    ATTENTION_HIGH_LEVEL    = 3, /* High level of an attantion. Will fire a warning with a high level enabled */
    ATTENTION_BLOCK_LEVEL   = 4  /* Will block the code compilation if it fires                               */
} attention_level_t;

/* Check whether a checker with the provided attention level is enabled.
   Params:
       - `configured` - Current CONF_get_attention_level() value.
       - `level` - Checker attention level.

   Returns 1 if the checker must be registered. */
static inline int CSA_attention_enabled(int configured, attention_level_t level) {
    return configured == 0 || (int)level > configured;
}

#endif
