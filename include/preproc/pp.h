/*
License:
    MIT License. See LICENSE file in project root.
    Copyright (c) 2025 Nikolay
*/

#ifndef PP_H_
#define PP_H_

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <libgen.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/stat.h>

#include <std/str.h>
#include <std/stack.h>
#include <preproc/mctb.h>
#include <preproc/directives.h>

#define IS_PP_DERICTIVE(s, der) !strncmp(s, der, sizeof(der) - 1) &&     \
                          (                                              \
                              !s[sizeof(der) - 1] ||                     \
                              isspace((unsigned char)s[sizeof(der) - 1]) \
                          )
#define PP_GET_DERICTIVE_OFF(der) sizeof(der) - 1
#define PP_MV_LINE_DIR(s, der) s + (PP_GET_DERICTIVE_OFF(der))

#define PP_PATH_MAX        256
#define SCOPE_GUARDER_INIT -93

typedef struct {
    int            in_colon       : 1; /* In comment section        */
    int            in_colon_slash : 1; /* Big comment section       */
    int            in_str         : 1; /* In string                 */
    int            in_chr         : 1; /* In character              */
    int            esc            : 1; /* Backslash                 */
    sstack_t       skips;
} pp_cmt_state_t;

typedef struct {
    FILE*          f;                  /* descriptor                */
    int            l;                  /* line                      */
    char*          n;                  /* file name                 */
    pp_cmt_state_t cst;                /* Context for comment rm    */
} source_pos_info_t;

typedef struct {
    /* Lines information */
    char*          line;               /* Current line              */
    size_t         size;               /* Current line size         */
    char*          clean;              /* Cleaned from cmt line     */
    size_t         clean_size;         /* Cleaned line size         */
    char*          defined;            /* Line with defined data    */
    size_t         defined_size;       /* Defined line size         */

    /* File information */
    int            fd;                 /* Input file descriptor     */
    sstack_t       sources;            /* Sources stack             */
    FILE*          out;                /* Target file pointer       */
} pp_ctx_t;

int PP_init_pp_ctx(pp_ctx_t* ctx);
int PP_unload_pp_ctx(pp_ctx_t* ctx);

/* Create and open temp file near to the source fd file.
   Returns FD of a tmp file or -1. */
int PP_create_tmp_file();

/* Grub a path from the fp.
   Params:
       - `fp` - File pointer.
       - `out` - Output file path.
       - `out_sz` - Max output file path size.
   
   Returns 1 on success, otherwise 0. */
int PP_file_path_from_fp(FILE* fp, char* out, size_t out_sz);

/* Get a derictive from the line.
   Params:
       - `line` - Line to consider.
   
   Returns a directive start symbol. */
char* PP_get_directive_from_line(char* line);

/* Parse the include directive.
   Include can be:
       - #include "file.cpl"
       - #include <file.cpl> [WIP]
   
   Params:
       - `p` - Directive line.
       - `out` - Include path output.
       - `out_sz` - Include path max size.
       - `is_system` - Is this is a system lib? <>
   
   Returns 1 on success, otherwise 0. */
int PP_parse_include_arg(const char* p, char* out, size_t out_sz, int* is_system);

/* Clean the input buffer from a comment section.
   Note: Will allocate buffer for the output.
   Params:
       - `in` - Input buffer.
       - `st` - Comment state.
       - `out` - Output clean line.
       - `out_cap` - Output line max size.
   
   Returns 0 on failure, otherwise 1. */
int PP_strip_colon_comments(const char* in, pp_cmt_state_t* st, char** out, size_t* out_cap);

/* Parse the 'define'-like directive.
   Params:
       - `p` - Input line.
       - `name_out` - Variable/Macro name.
       - `name_sz` - Max variable name size.
       - `value_out` - Value body.
       - `value_sz` - Max value body size.
   
   Returns 1 on success, otherwise 0. */
int PP_parse_define_arg(const char* p, char* name_out,  size_t name_sz, char* value_out, size_t value_sz);
int PP_register_define(const char* p, deftb_t* macros);

/* Replace all existing defines from the line with their values.
   Params:
       - `in` - Input line.
       - `in_cap` - Input line size.
       - `out` - Output finished line.
       - `out_cap` - Output size.
       - `dtcx` - Define table context.
   
   Returns 0 on failure, 1 on success, or 2 when a macro body needs
   more source lines appended to `in`. */
int PP_resolve_defines(char** in, size_t* in_cap, char** out, size_t* out_cap, deftb_t* dctx);

/* Structure which helps to hind headers
   that were used in the file */
typedef struct {
    const char* bpath; /* User include directory (-I)                  */
    const char* spath; /* Compiler-provided standard library directory */
} header_finder_ctx_t;

/* Predefine a macro with the provided replacement value.
   Params:
       - `macros` - Macro table.
       - `name` - Macro name.
       - `value` - Replacement value.

   Returns 1 on success, otherwise 0. */
int PP_predefine_value(deftb_t* macros, char* name, char* value);

/* Predefine a flag macro with the value '1'.
   Params:
       - `macros` - Macro table.
       - `name` - Macro name.

   Returns 1 on success, otherwise 0. */
int PP_predefine_flag(deftb_t* macros, char* name);

/* Run the preprocessor over the provided input file descriptor.
   Note: Returns a temporary file descriptor with the preprocessed output.
   Params:
       - `fd` - Input file descriptor.
       - `fctx` - Include search paths.
       - `ppctx` - Preprocessor context.
       - `macros` - Macro table.

   Returns temporary output file descriptor on success, otherwise -1. */
int PP_perform(int fd, header_finder_ctx_t* fctx, pp_ctx_t* ppctx, deftb_t* macros);

#endif
