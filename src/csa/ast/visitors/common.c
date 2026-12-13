#include <csa/ast/visitors/common.h>

char* ASTVIS_format_location(ast_walker_t* ctx, file_position_t* p) {
    static char buff[256] = { 0 };
    char* curr_buffer = buff;
    curr_buffer += sprintf(curr_buffer, "[");

    int need_comma = 0;
    if (p->file && ctx->config.l_conf.provide_files) {
        curr_buffer += sprintf(curr_buffer, "%s", p->file->body);
        need_comma  = 1;
    }

    if (ctx->config.l_conf.provide_lines) {
        if (need_comma) curr_buffer += sprintf(curr_buffer, ":");
        curr_buffer += sprintf(curr_buffer, "%ld", p->line);
        need_comma  = 1;
    }

    if (ctx->config.l_conf.provide_rows) {
        if (need_comma) curr_buffer += sprintf(curr_buffer, ":");
        curr_buffer += sprintf(curr_buffer, "%ld", p->column);
    }

    curr_buffer += sprintf(curr_buffer, "]");
    return buff;
}
