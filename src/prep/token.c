/* This is the main token generation script.
   In the nutshell - this is a DFA (Deterministic finite automaton).
   
   The first thing that we must to do - is reading. This module reads an
   input file by chunks. Chunks can be set with the BUFFER_SIZE macros in 
   the `token.h` file. */
#include <prep/token.h>

typedef enum {
    CHAR_PP,         /* Pre-processor symbol: #          */
    CHAR_ALPHA,      /* Any alphabet character: [A-Za-z] */
    CHAR_DIGIT,      /* Any digit: [0-9]                 */
    CHAR_QUOTE,      /* Quote: "                         */
    CHAR_OTHER,      /* Unknown character type           */
    CHAR_SPACE,      /* Space: ' '                       */
    CHAR_COMMA,      /* Comma: ,                         */
    CHAR_BRACKET,    /* Bracket: [ [, {, (, ), }, ] ]    */
    CHAR_NEWLINE,    /* New line character (\n)          */
    CHAR_DELIMITER,  /* Delimiter character: ;           */
    CHAR_BACKSLASH,  /* Backslash: \                     */
    CHAR_SING_QUOTE, /* Single quote: '                  */
    CHAR_SIGN,       /* Signs: -, +                      */
} char_type_t;

/* Give a character type depends on the input character.
Params:
    - `ch` - Input character.

Returns character type */
static char_type_t _get_char_type(unsigned char ch) {
    if (str_isalpha(ch) || ch == '_') return CHAR_ALPHA;
    else if (str_isdigit(ch))         return CHAR_DIGIT;
    
    switch (ch) {
        case '#':  return CHAR_PP;
        case '\n': return CHAR_NEWLINE;
        case '\\': return CHAR_BACKSLASH;
        case '\'': return CHAR_SING_QUOTE;
        case ',':  return CHAR_COMMA;
        case '"':  return CHAR_QUOTE;
        case ';':  return CHAR_DELIMITER;
        case ' ':  case '\t': return CHAR_SPACE;
        case '(':  case '[':
        case '{':  case ')':
        case ']':  case '}':  return CHAR_BRACKET;
        case '-':  case '+':  
        case '/':  case '*':
        case '%':  case '=':
        case '<':  case '>':
        case '^':  case '!':
        case '&':  case '|':  
        case '~':  return CHAR_SIGN;
        default:   return CHAR_OTHER;
    }
}

typedef struct {
    char         squt     : 1; /* Is signle quote has started?     */
    char         mqut     : 1; /* Is quote has started?            */
    char         is_spec  : 1; /* Is this is a special char?       */
    char         in_token : 1; /* Are we in a token?               */
    char         is_pp    : 1; /* Is this a pp directive?          */
    short        token_len;    /* Token len                        */
    token_type_t ttype;
} tkn_ctx_t;

token_t* TKN_copy_token(token_t* src) {
    if (!src) return NULL;
    token_t* tkn = mm_malloc(sizeof(token_t));
    if (!tkn) return NULL;
    str_memcpy(tkn, src, sizeof(token_t));
    if (src->body) {
        tkn->body = src->body->copy(src->body);
        if (!tkn->body) {
            mm_free(tkn);
            return NULL;
        }
    }

    return tkn;
}

typedef struct {
    const char*   suffix;
    unsigned long len;
    token_type_t  type;
} unknown_numeric_suffixes;

static unknown_numeric_suffixes _siffixes[] = {
    { I8_VARIABLE,  2, UNKNOWN_I8NUMERIC_TOKEN  },
    { I16_VARIABLE, 3, UNKNOWN_I16NUMERIC_TOKEN },
    { I32_VARIABLE, 3, UNKNOWN_I32NUMERIC_TOKEN },
    { I64_VARIABLE, 3, UNKNOWN_I64NUMERIC_TOKEN },
    { U8_VARIABLE,  2, UNKNOWN_U8NUMERIC_TOKEN  },
    { U16_VARIABLE, 3, UNKNOWN_U16NUMERIC_TOKEN },
    { U32_VARIABLE, 3, UNKNOWN_U32NUMERIC_TOKEN },
    { U64_VARIABLE, 3, UNKNOWN_U64NUMERIC_TOKEN }
};

static int _suffix_equal(const char* value, unsigned long len, const char* suffix, unsigned long suffix_len) {
    if (len <= suffix_len) return 0;
    unsigned long off = len - suffix_len;
    for (unsigned long i = 0; i < suffix_len; ++i) {
        if (value[off + i] != suffix[i]) {
            return 0;
        }
    }

    return 1;
}

static token_type_t _get_numeric_type(const char* value, unsigned long len, unsigned long* number_len) {
    *number_len = len;
    for (size_t i = 0; i < sizeof(_siffixes) / sizeof(_siffixes[0]); ++i) {
        if (_suffix_equal(value, len, _siffixes[i].suffix, _siffixes[i].len)) {
            *number_len = len - _siffixes[i].len;
            return _siffixes[i].type;
        }
    }

    return UNKNOWN_NUMERIC_TOKEN;
}

token_t* TKN_create_token(token_type_t type, const char* value, file_position_t* finfo) {
    token_t* tkn = mm_malloc(sizeof(token_t));
    if (!tkn) return NULL;
    str_memset(tkn, 0, sizeof(token_t));
    
    tkn->t_type = type;
    if (finfo) str_memcpy(&tkn->finfo, finfo, sizeof(file_position_t));
    if (!value) return tkn;

    string_t* input = create_string((char*)value);
    if (!input) {
        mm_free(tkn);
        return NULL;
    }

    switch (type) {
        case UNKNOWN_NUMERIC_TOKEN: {
            unsigned long number_len;
            token_type_t numeric_type = _get_numeric_type(value, str_strlen(value), &number_len);
            if (numeric_type != UNKNOWN_NUMERIC_TOKEN) {
                char number[64];
                if (number_len >= (unsigned long)sizeof(number)) {
                    destroy_string(input);
                    mm_free(tkn);
                    return NULL;
                }

                str_memcpy(number, value, number_len);
                number[number_len] = 0;

                string_t* numeric = create_string(number);
                if (!numeric) {
                    destroy_string(input);
                    mm_free(tkn);
                    return NULL;
                }

                int is_float = 0;
                tkn->body = numeric->from_number(numeric, &is_float);
                tkn->t_type = numeric_type;

                destroy_string(numeric);
                destroy_string(input);
                break;
            }

            int is_float = 0;
            tkn->body = input->from_number(input, &is_float);
            if (is_float) tkn->t_type = UNKNOWN_FLOAT_NUMERIC_TOKEN;
            destroy_string(input);
            break;
        }
        case CHAR_VALUE_TOKEN: {
            tkn->body   = create_string_from_int(input->body[0]);
            tkn->t_type = UNKNOWN_NUMERIC_TOKEN;
            destroy_string(input);
            break;
        }
        case UNKNOWN_SIGN_TOKEN: {
            tkn->body = input;
            tkn->t_type = UNKNOWN_CHAR_TOKEN;
            break;
        }
        default: {
            tkn->body = input;
            break;
        }
    }
    
    return tkn;
}

/* Reset the input ctx to zero.
Params:
    - `ctx` - Token's context */
static inline void _reset_tkn_ctx(tkn_ctx_t* ctx) {
    ctx->in_token  = 0;
    ctx->token_len = 0;
    ctx->ttype     = LINE_BREAK_TOKEN;
}

/* Get a new type for a symbol according to the current token type and 
   a new type of a symbol. */
#define PROPOGATE_SYMBOL_TYPE(curr, new, res) \
    if (                                      \
        ctx->ttype == curr &&                 \
        char_type == new                      \
    ) char_type = res;

/* Get a new type for the token according to the current token type and 
   a new type of a symbol. */
#define PROPOGATE_TOKEN_TYPE(curr, new, res) \
    if (                                     \
        ctx->ttype == curr &&                \
        char_type == new                     \
    ) ctx->ttype = res;

static inline int _allowed_character_in_token(char c) {
    switch (c) {
        case '\\':
        case '\'':
        case '\"': return 0;
        default:   return 1;
    }
}

static char _token_buf[BUFFER_SIZE] = { 0 };

/* Give the next token from the provided buffer.
   Params:
       - `buffer` - Source pre-processed buffer of the code.
       - `bytes_read` - Buffer's size.
       - `off` - Current offset in the buffer.
       - `finfo` - Current information about a position in a file.
   
   Returns a new token or the 'NULL' value */
static token_t* _give_next_token(char* buffer, ssize_t bytes_read, ssize_t* off, file_position_t* finfo, tkn_ctx_t* ctx) {
    if (!buffer && bytes_read == -1 && !off && !finfo) goto _force_token_creation;
    for (ssize_t i = *off; i < bytes_read; ++i) {
        char ch = buffer[i];
        char_type_t ct = _get_char_type(ch);
        int was_spec = ctx->is_spec;
        finfo->column++;

        if (!was_spec && !ctx->squt && !ctx->mqut && ct == CHAR_PP) {
            ctx->is_pp = 1;
            continue;
        }

        if (
            ctx->in_token && !ctx->squt && !ctx->mqut &&
            (ct == CHAR_SING_QUOTE || ct == CHAR_QUOTE)
        ) goto _force_token_creation;
        
        if (was_spec) {
            if (ch >= '0' && ch <= '7') {
                unsigned char value = ch - '0';
                for (int j = 0; j < 2 && i + 1 < bytes_read; j++) {
                    char next = buffer[i + 1];
                    if (next < '0' || next > '7') break;
                    value = (value << 3) + (next - '0');
                    i++;
                    finfo->column++;
                }

                ch = value;
            }
            else {
                switch (ch) {
                    case 'b': ch = '\b'; break;
                    case 'n': ch = '\n'; break;
                    case 't': ch = '\t'; break;
                    case 'r': ch = '\r'; break;
                    default: break;
                }
            }

            ctx->is_spec = 0;
        }

        /* Special character logic
            proceeding. Also, if we encounter backslash,
            we must skip it. */
        if (!was_spec && ct == CHAR_BACKSLASH) {
            ctx->is_spec = 1;
            continue;
        }

        /* Markdown routine (quotes and comment flags handler) */
        if (!was_spec && ct == CHAR_SING_QUOTE && !ctx->mqut) {
            ctx->squt = !ctx->squt;
            continue;
        }

        if (!was_spec && ct == CHAR_QUOTE && !ctx->squt) {
            ctx->mqut     = !ctx->mqut;
            ctx->in_token = 1;
            ctx->ttype    = STRING_VALUE_TOKEN;
            continue;
        }
        
        /* Determine character type 
            and act according to the logic. 
            - If this is a new line, reset the column counter 
                and increment the line counter. */
        if (!ctx->in_token && ct == CHAR_NEWLINE) {
            finfo->line++;
            finfo->column = 1;
        }
        
        /* Read and convert the input character type to a
            defined token type. */
        token_type_t char_type;
        if (ctx->squt)               char_type = CHAR_VALUE_TOKEN;
        else if (ctx->mqut)          char_type = STRING_VALUE_TOKEN;
        else {
            switch (ct) {
                case CHAR_ALPHA:     char_type = UNKNOWN_STRING_TOKEN;  break;
                case CHAR_DIGIT:     char_type = UNKNOWN_NUMERIC_TOKEN; break;
                case CHAR_DELIMITER: char_type = DELIMITER_TOKEN;       break;
                case CHAR_COMMA:     char_type = COMMA_TOKEN;           break;
                case CHAR_BRACKET:   char_type = UNKNOWN_BRACKET_VALUE; break;
                case CHAR_SPACE:
                case CHAR_NEWLINE:   char_type = LINE_BREAK_TOKEN;      break;
                case CHAR_SIGN:      char_type = UNKNOWN_SIGN_TOKEN;    break;
                default:             char_type = UNKNOWN_CHAR_TOKEN;    break;
            }

            PROPOGATE_SYMBOL_TYPE(UNKNOWN_NUMERIC_TOKEN, UNKNOWN_CHAR_TOKEN, UNKNOWN_NUMERIC_TOKEN);
            PROPOGATE_TOKEN_TYPE(UNKNOWN_SIGN_TOKEN, UNKNOWN_NUMERIC_TOKEN, UNKNOWN_NUMERIC_TOKEN);
            PROPOGATE_SYMBOL_TYPE(UNKNOWN_STRING_TOKEN, UNKNOWN_NUMERIC_TOKEN, UNKNOWN_STRING_TOKEN);
            PROPOGATE_SYMBOL_TYPE(UNKNOWN_NUMERIC_TOKEN, UNKNOWN_STRING_TOKEN, UNKNOWN_NUMERIC_TOKEN);
        }
        
        /* Create a new token.
            Here we can proccess token's content before create it
            and push it to the list. */
        if (
            ctx->in_token &&                          /* If we're in the token        */
            (
                char_type == LINE_BREAK_TOKEN      || /* We've found a break token    */
                char_type == UNKNOWN_BRACKET_VALUE || /* or unknown token.            */
                ctx->ttype != char_type               /* Or we've found another char. */
            )
        ) {
_force_token_creation: {}
            /* Token data preparation
                We need to be sure:
                - This is a correct column is used
                - This is a correct buffer is used */
            _token_buf[ctx->token_len] = 0; /* Set the end of the token */

            /* Special case. If this is a directive (any directive),
               we force type to the 'PP_TOKEN' type */
            if (ctx->is_pp) {
                ctx->ttype = PP_TOKEN;
                ctx->is_pp = 0;
            }

            token_t* nt = TKN_create_token(ctx->ttype, _token_buf, finfo);
            if (!nt) {
                print_error("Can't create a token! tt=%i, tb=[%s], tl=%i", ctx->ttype, _token_buf, ctx->token_len);
                TKN_unload_token(nt);
                return NULL;
            }

            _reset_tkn_ctx(ctx);
            if (off) *off = i;
            return nt;
        }

        if (char_type == LINE_BREAK_TOKEN) continue;
        if (!ctx->in_token) {
            ctx->ttype    = char_type;
            ctx->in_token = 1;
        }

        if (ctx->token_len + 1 > BUFFER_SIZE) {
            print_error("Token [t=%.32s...] is too big!", _token_buf);
            return NULL;
        }
        
        if (
            _allowed_character_in_token(ch)                ||
            (was_spec && !_allowed_character_in_token(ch)) ||
            (ctx->squt && ct == CHAR_QUOTE)                ||
            (ctx->mqut && ct == CHAR_SING_QUOTE)
        ) _token_buf[ctx->token_len++] = ch;
    }

    return NULL;
}

int TKN_tokenize(int fd, list_t* tkn) {
    tkn_ctx_t tkn_ctx = { 0 };
    _reset_tkn_ctx(&tkn_ctx);

    file_position_t finfo = { .column = 1, .line = 1, .file = NULL };
    off_t input_size = lseek(fd, 0, SEEK_END);
    size_t buffer_size = input_size > BUFFER_SIZE ? (size_t)input_size : BUFFER_SIZE;
    char* buffer = mm_malloc(buffer_size);
    if (!buffer) return 0;
    str_memset(buffer, 0, buffer_size);

    int file_offset = 0;
    ssize_t bytes_read = 0;
    while ((bytes_read = pread(fd, buffer, buffer_size, file_offset)) > 0) {
        ssize_t buffer_off = 0;
        token_t* token;
        while ((token = _give_next_token(buffer, bytes_read, &buffer_off, &finfo, &tkn_ctx))) {
            switch (token->t_type) {
                /* If we meet such a token type, we need to
                   take the next token and reset our file info. */
                case PP_TOKEN: {
                    if (!token->body->requals(token->body, PP_LINE_DIRECTIVE)) {
                        TKN_unload_token(token);
                        break;
                    }

                    token_t* fline = _give_next_token(buffer, bytes_read, &buffer_off, &finfo, &tkn_ctx);
                    token_t* fname = _give_next_token(buffer, bytes_read, &buffer_off, &finfo, &tkn_ctx);
                    if (!fline || !fname) {
                        print_error("Incorrect the 'PP_TOKEN' token is found! Must be 'PP_TOKEN' <int> 'file_name'!");
                        TKN_unload_token(token);
                        TKN_unload_token(fline);
                        TKN_unload_token(fname);
                        list_free_force_op(tkn, (int (*)(void*))TKN_unload_token);
                        mm_free(buffer);
                        return 0;
                    }

                    finfo.column = 1;
                    finfo.line   = fline->body->to_llong(fline->body);
                    finfo.file   = fname->body;

                    TKN_unload_token(token);
                    TKN_unload_token(fline);

                    fname->t_type = INCLUDE_FILE_TOKEN;
                    list_add(tkn, fname);
                    break;
                }
                default: list_add(tkn, token); break;
            }
        }

        file_offset += bytes_read;
    }

    list_add(tkn, _give_next_token(NULL, -1, NULL, NULL, &tkn_ctx));
    list_add(tkn, TKN_create_token(EOF_TOKEN, NULL, NULL));
    mm_free(buffer);
    return 1;
}

hash_t TKN_hash_token(token_t* t, int no_body) {
    file_position_t tmp = { .column = t->finfo.column, .line = t->finfo.line, .file = t->finfo.file };
    str_memset(&t->finfo, 0, sizeof(file_position_t));

    hash_t hash = crc64((const unsigned char*)&t->flags, sizeof(basic_object_info_t), 0);
    if (
        t->body && 
        !no_body
    ) hash ^= t->body->hash;
    hash ^= t->t_type * 0xD0ED0E1;
    
    t->finfo.line   = tmp.line;
    t->finfo.column = tmp.column;
    t->finfo.file   = tmp.file;
    return hash;
}

int TKN_unload_token(token_t* t) {
    if (!t) return 0;
    destroy_string(t->body);
    return mm_free(t);
}
