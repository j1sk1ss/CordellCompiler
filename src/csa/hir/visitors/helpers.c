#include <csa/hir/visitors/common.h>

int HIRVIS_HELPERS_resolve_named_variable_info(symbol_id_t id, sym_table_t* smt, variable_info_t* out) {
    variable_info_t vi;
    int found = 0;
    while (VRTB_get_info_id(id, &vi, &smt->v)) {
        if (!TKN_is_tmp_type(vi.type)) {
            if (out) str_memcpy(out, &vi, sizeof(variable_info_t));
            found = 1;
        }

        if (vi.p_id == NO_SYMBOL_ID) break;
        id = vi.p_id;
    }

    return found;
}

char* HIRVIS_HELPERS_resolve_variable_name(symbol_id_t id, sym_table_t* smt) {
    variable_info_t vi;
    if (HIRVIS_HELPERS_resolve_named_variable_info(id, smt, &vi)) return vi.name->body;
    return "no-name";
}

int HIRVIS_HELPERS_resolve_subject_value(hir_subject_t* s, sym_table_t* smt, defined_variable_t* out) {
    if (HIR_is_vartype(s->t)) {
        variable_info_t vi;
        if (!VRTB_get_info_id(s->storage.var.v_id, &vi, &smt->v) || !vi.vdi.defined) return 0;
        else {
            out->const_value   = vi.vdi.definition;
            out->defined_value = vi.vdi.defined == DEFINED_VARIABLE ? 2 : 3;
        }
    }
    else {
        out->defined_value = 1;
        switch (HIR_is_defined_type(s->t)) {
            case 1: out->const_value = s->storage.num.value->to_llong(s->storage.num.value); break;
            case 2: out->const_value = s->storage.cnst.value; break;
            default: return 0;
        }
    }

    return 1;
}

int HIRVIS_HELPERS_subject_is_statically_known_not_value(hir_subject_t* s, sym_table_t* smt, long long value) {
    defined_variable_t di;
    if (!HIRVIS_HELPERS_resolve_subject_value(s, smt, &di)) return 0;
    return (di.defined_value == 1 || di.defined_value == 2) && di.const_value != value;
}

int HIRVIS_HELPERS_sparce_find_variable_define_location(hir_block_t* b, symbol_id_t v_id, file_position_t* loc) {
    int found = 0;
    while (b) {
        if (found && b->op == HIR_SETPOS) {
            loc->line   = b->farg->storage.pos.line;
            loc->column = b->farg->storage.pos.column;
            loc->file   = b->farg->storage.pos.file;
            break;
        }
        else {
            if (
                b->op != HIR_PHI_PREAMBLE &&
                (
                    (b->op == HIR_PHI && b->sarg->storage.var.v_id == v_id) ||
                    (b->farg && HIR_is_vartype(b->farg->t) && b->farg->storage.var.v_id == v_id)
                )
            ) found = 1;
        }

        b = b->prev;
    }

    return found;
}

file_position_t HIRVIS_HELPERS_find_variable_define_location_or_current(hir_block_t* b, symbol_id_t v_id, file_position_t* current) {
    file_position_t loc;
    str_memcpy(&loc, current, sizeof(file_position_t));
    HIRVIS_HELPERS_sparce_find_variable_define_location(b, v_id, &loc);
    return loc;
}

char* HIRVIS_HELPERS_value_name_or_numeric(long long value, char* value_name, char* buffer, int buffer_size) {
    if (value_name) return value_name;
    snprintf(buffer, buffer_size, "'%lli'", value);
    return buffer;
}

symbol_id_t HIRVIS_HELPERS_get_parent_id(symbol_id_t v_id, sym_table_t* smt) {
    variable_info_t vi;
    if (VRTB_get_info_id(v_id, &vi, &smt->v)) return vi.p_id;
    return NO_SYMBOL_ID;
}

int HIRVIS_HELPERS_format_dag_subject_name_rec(hir_subject_t* s, sym_table_t* smt, dag_ctx_t* dctx, char* buff, int buff_size, int depth) {
    if (!s || !dctx || !buff || buff_size <= 0 || depth > 8) return 0;
    dag_node_t* nd = DAG_ACQUIRE_NODE(dctx, s);
    if (!nd) return 0;

    switch (nd->op) {
        case HIR_REF: {
            foreach (dag_node_t* arg, &nd->args) {
                if (!arg || !arg->src || !HIR_is_vartype(arg->src->t)) continue;
                variable_info_t vi;
                if (HIRVIS_HELPERS_resolve_named_variable_info(arg->src->storage.var.v_id, smt, &vi)) {
                    snprintf(buff, buff_size, "&%s", vi.name->body);
                    return 1;
                }
            }

            break;
        }
        case HIR_STORE:
        case HIR_TPTR:
        case HIR_TF64: case HIR_TF32:
        case HIR_TI64: case HIR_TI32: case HIR_TI16: case HIR_TI8:
        case HIR_TU64: case HIR_TU32: case HIR_TU16: case HIR_TU8: {
            foreach (dag_node_t* arg, &nd->args) {
                if (arg && HIRVIS_HELPERS_format_dag_subject_name_rec(arg->src, smt, dctx, buff, buff_size, depth + 1)) {
                    return 1;
                }
            }

            break;
        }
        default: break;
    }

    return 0;
}

char* HIRVIS_HELPERS_format_subject_name(hir_subject_t* s, sym_table_t* smt, dag_ctx_t* dctx, char* buff, int buff_size) {
    if (!s) return "Value";
    defined_variable_t di;
    if (
        HIRVIS_HELPERS_resolve_subject_value(s, smt, &di) &&
        (di.defined_value == 1 || di.defined_value == 2)
    ) return HIRVIS_HELPERS_value_name_or_numeric(di.const_value, NULL, buff, buff_size);

    if (HIR_is_vartype(s->t)) {
        variable_info_t vi;
        if (HIRVIS_HELPERS_resolve_named_variable_info(s->storage.var.v_id, smt, &vi)) return vi.name->body;
        if (HIRVIS_HELPERS_format_dag_subject_name_rec(s, smt, dctx, buff, buff_size, 0)) return buff;
    }

    return "Value";
}

file_position_t HIRVIS_HELPERS_find_instruction_location_or_current(hir_block_t* b, file_position_t* current) {
    file_position_t loc;
    str_memcpy(&loc, current, sizeof(file_position_t));
    while (b) {
        if (b->op == HIR_SETPOS && b->farg) {
            str_memcpy(&loc, &b->farg->storage.pos, sizeof(file_position_t));
            break;
        }
        b = b->prev;
    }

    return loc;
}

hir_subject_t* HIRVIS_HELPERS_get_call_arg_at(hir_block_t* call, long index) {
    if (!call || !call->targ || call->targ->t != HIR_ARGLIST || index < 0) return NULL;

    long curr = 0;
    foreach (hir_subject_t* arg, &call->targ->storage.list.h) {
        if (curr == index) return arg;
        curr++;
    }

    return NULL;
}

int HIRVIS_HELPERS_is_direct_call_to(hir_block_t* h, symbol_id_t f_id) {
    return (
        h && (h->op == HIR_FCLL || h->op == HIR_STORE_FCLL || h->op == HIR_ECLL || h->op == HIR_STORE_ECLL) &&
        h->sarg && h->sarg->t == HIR_FNAME && (h->sarg->storage.str.s_id == f_id || f_id == NO_SYMBOL_ID)
    );
}

int HIRVIS_HELPERS_find_formal_argument_index(cfg_func_t* function, hir_subject_t* subject, long* index) {
    if (!function || !subject || !HIR_is_vartype(subject->t) || !index) return 0;

    foreach (cfg_block_t* bb, &function->blocks) {
        iterate_hir_instructions (bb) {
            if (
                hh->op == HIR_FARGLD                                    &&
                hh->farg                                                &&
                HIR_is_vartype(hh->farg->t)                             &&
                hh->farg->storage.var.v_id == subject->storage.var.v_id &&
                hh->sarg
            ) {
                *index = hh->sarg->storage.cnst.value;
                return 1;
            }
        }
    }

    return 0;
}

symbol_id_t HIRVIS_HELPERS_formal_argument_variable_id(ast_node_t* arg) {
    if (!arg) return NO_SYMBOL_ID;
    ast_node_t* name = arg->var_decl_node.name;
    if (name && name->sinfo.v_id != NO_SYMBOL_ID) return name->sinfo.v_id;
    return arg->sinfo.v_id;
}

int HIRVIS_HELPERS_formal_argument_is_not_null(ast_node_t* arg, sym_table_t* smt, variable_info_t* out) {
    symbol_id_t v_id = HIRVIS_HELPERS_formal_argument_variable_id(arg);
    variable_info_t vi;
    if (
        v_id == NO_SYMBOL_ID                  ||
        !VRTB_get_info_id(v_id, &vi, &smt->v) ||
        !vi.csa.not_null
    ) return 0;

    if (out) str_memcpy(out, &vi, sizeof(variable_info_t));
    return 1;
}

char* HIRVIS_HELPERS_z3_answer_phrase(int z3_answer) {
    switch (z3_answer) {
        case Z3A_YES: return "is";
        case Z3A_NO:  return "cannot be";
        default:      return "may be";
    }
}

int HIRVIS_HELPERS_raw_streq(char* a, char* b) {
    if (!a || !b) return 0;
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }

    return *a == *b;
}

int HIRVIS_HELPERS_add_interprocedural_value_notes_rec(
    trace_t* trace, trace_id_t trace_id, cfg_block_t* bb, hir_subject_t* subject, sym_table_t* smt,
    hir_walker_t* ctx, long long value, char* value_repr, int depth
) {
    if (
        !trace || trace_id == TRACE_NO_ID || !bb   ||
        !bb->pfunc || !subject || !ctx || !ctx->z3 ||
        !ctx->z3->cfg_ctx || depth >= 8
    ) return 1;

    long arg_index = -1;
    if (!HIRVIS_HELPERS_find_formal_argument_index(bb->pfunc, subject, &arg_index)) return 1;

    func_info_t callee_info;
    char* function_name = "function";
    if (FNTB_get_info_id(bb->pfunc->f_id, &callee_info, &smt->f) && callee_info.name) {
        function_name = callee_info.name->body;
    }

    int found = 0;
    foreach (cfg_func_t* caller, &ctx->z3->cfg_ctx->funcs) {
        foreach (cfg_block_t* call_bb, &caller->blocks) {
            iterate_hir_instructions (call_bb) {
                if (!HIRVIS_HELPERS_is_direct_call_to(hh, bb->pfunc->f_id)) continue;
                hir_subject_t* actual = HIRVIS_HELPERS_get_call_arg_at(hh, arg_index);
                if (!actual) continue;

                int actual_answer = Z3_check_subject_eq_llong_at_block(ctx->z3, caller, call_bb, actual, value);
                char arg_name[96] = { 0 };
                char* actual_name = HIRVIS_HELPERS_format_subject_name(actual, smt, ctx->dctx, arg_name, sizeof(arg_name));
                if (actual_answer == Z3A_YES && HIRVIS_HELPERS_raw_streq(actual_name, "Value")) actual_name = value_repr;
                file_position_t call_loc = HIRVIS_HELPERS_find_instruction_location_or_current(hh, &ctx->curr_location);
                TRACE_add_note(
                    trace, trace_id, &call_loc,
                    "Call to '%s' passes argument #%li as %s, which %s %s here.",
                    function_name, arg_index + 1, actual_name, HIRVIS_HELPERS_z3_answer_phrase(actual_answer), value_repr
                );

                found = 1;
                if (caller != bb->pfunc) {
                    HIRVIS_HELPERS_add_interprocedural_value_notes_rec(
                        trace, trace_id, call_bb, actual, smt, ctx, value, value_repr, depth + 1
                    );
                }
            }
        }
    }

    if (!found) {
        file_position_t loc = HIRVIS_HELPERS_find_instruction_location_or_current(bb->hmap.entry, &ctx->curr_location);
        TRACE_add_note(trace, trace_id, &loc, "No direct call site for this argument was found.");
    }

    return 1;
}

int HIRVIS_HELPERS_add_interprocedural_value_notes(
    trace_t* trace, trace_id_t trace_id, cfg_block_t* bb, hir_subject_t* subject, sym_table_t* smt,
    hir_walker_t* ctx, long long value, char* value_repr
) {
    return HIRVIS_HELPERS_add_interprocedural_value_notes_rec(trace, trace_id, bb, subject, smt, ctx, value, value_repr, 0);
}

int HIR_SEM_check_subject_value_and_provide_trace_ex(
    hir_block_t* hb, cfg_block_t* bb, hir_subject_t* s, sym_table_t* smt, hir_walker_t* ctx,
    long long value, char* value_name, hir_value_trace_mode_t mode, char* error
) {
    if (!s) return 1;
    if (HIR_is_arrtype(s->t) || s->t == HIR_STRING) return 1;

    char value_buffer[32];
    char* value_repr = HIRVIS_HELPERS_value_name_or_numeric(value, value_name, value_buffer, sizeof(value_buffer));

    queue_t work_vars;
    queue_init(&work_vars);

    trace_t trace;
    TRACE_init_trace(&trace, TO_TRACE_CONF(ctx->config));

    defined_variable_t di;
    if (HIRVIS_HELPERS_resolve_subject_value(s, smt, &di)) {
        switch (di.defined_value) {
            /* Number defined   */
            case 1: {
                if (di.const_value == value) {
                    TRACE_create_root(&trace, TRACE_SEVERITY_WARNING, &ctx->curr_location,  "%s: %s", HIRWLK_visitor(ctx)->name, error);
                    TRACE_print_and_free_trace(&trace);
                    queue_free(&work_vars);
                    return 0;
                }

                TRACE_unload_trace(&trace);
                queue_free(&work_vars);
                return 1;
            }
            /* Variable defined */
            case 2: {
                if (di.const_value != value) {
                    TRACE_unload_trace(&trace);
                    queue_free(&work_vars);
                    return 1;
                }

                file_position_t loc = HIRVIS_HELPERS_find_variable_define_location_or_current(hb, s->storage.var.v_id, &ctx->curr_location);
                trace_id_t trace_id = TRACE_create_root(&trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
                    "%s: %s (variable '%s' is %s)", HIRWLK_visitor(ctx)->name,
                    error, HIRVIS_HELPERS_resolve_variable_name(s->storage.var.v_id, smt), value_repr
                );
                TRACE_add_note(
                    &trace, trace_id, &loc, "Variable '%s' is assigned %s here.",
                    HIRVIS_HELPERS_resolve_variable_name(s->storage.var.v_id, smt), value_repr
                );
                TRACE_print_and_free_trace(&trace);
                queue_free(&work_vars);
                return 0;
            }
            /* Overdefined */
            case 3: {
                queue_push(&work_vars, (void*)di.const_value);
                break;
            }
            default: break;
        }
    }

    int z3_answer = Z3_check_subject_eq_llong_at_block(ctx->z3, bb->pfunc, bb, s, value);
    char subject_name[96] = { 0 };
    char* display_name = HIRVIS_HELPERS_format_subject_name(s, smt, ctx->dctx, subject_name, sizeof(subject_name));
    trace_id_t trace_id = TRACE_create_root(
        &trace, TRACE_SEVERITY_WARNING, &ctx->curr_location, 
        "%s: %s%s (variable '%s' is %s)", HIRWLK_visitor(ctx)->name,
        z3_answer == Z3A_MAYBE ? "Possible " : "", error,
        display_name, value_repr
    );

    int has_static_possible_match = 0;
    if (!queue_isempty(&work_vars)) {
        symbol_id_t v_id, prev_id = s->storage.var.v_id;
        while (queue_pop(&work_vars, (void**)&v_id)) {
            list_t* possible_definitions;
            if (map_get(&ctx->definitions, (long)v_id, (void**)&possible_definitions)) {
                file_position_t loc = HIRVIS_HELPERS_find_variable_define_location_or_current(hb, prev_id, &ctx->curr_location);
                if (
                    HIRVIS_HELPERS_get_parent_id(prev_id, smt) != HIRVIS_HELPERS_get_parent_id(v_id, smt)
                ) TRACE_add_note(
                    &trace, trace_id, &loc, "Variable '%s' is assigned '%s' here.",
                    HIRVIS_HELPERS_resolve_variable_name(prev_id, smt), HIRVIS_HELPERS_resolve_variable_name(v_id, smt)
                );

                foreach (symbol_id_t p_id, possible_definitions) {
                    queue_push(&work_vars, (void*)p_id);
                }
            }

            variable_info_t vi;
            if (!VRTB_get_info_id(v_id, &vi, &smt->v) || vi.vdi.defined == UNDEFINED_VARIABLE) continue;
            else {
                if (vi.vdi.defined == OVERDEFINED_VARIABLE && vi.vdi.definition != vi.v_id) {
                    queue_push(&work_vars, (void*)vi.vdi.definition);
                    prev_id = v_id;
                }
                else if (vi.vdi.defined == DEFINED_VARIABLE && vi.vdi.definition == value) {
                    has_static_possible_match = 1;
                    file_position_t loc = HIRVIS_HELPERS_find_variable_define_location_or_current(hb, vi.v_id, &ctx->curr_location);
                    TRACE_add_note(&trace, trace_id, &loc, "Variable '%s' becomes %s.", vi.name->body, value_repr);
                }
            }
        }
    }

    int should_report = mode == HIR_VALUE_TRACE_EXACT
        ? z3_answer == Z3A_YES
        : has_static_possible_match || z3_answer == Z3A_YES || z3_answer == Z3A_MAYBE;

    if (!should_report) TRACE_unload_trace(&trace);
    else {
        HIRVIS_HELPERS_add_interprocedural_value_notes(&trace, trace_id, bb, s, smt, ctx, value, value_repr);
        TRACE_print_and_free_trace(&trace);
    }

    queue_free(&work_vars);
    return 1;
}

int HIR_SEM_check_subject_value_and_provide_trace(
    hir_block_t* hb, cfg_block_t* bb, hir_subject_t* s, sym_table_t* smt, hir_walker_t* ctx,
    long long value, char* error
) {
    return HIR_SEM_check_subject_value_and_provide_trace_ex(
        hb, bb, s, smt, ctx, value, NULL, HIR_VALUE_TRACE_POSSIBLE, error
    );
}

int HIRVIS_HELPERS_create_type_name(hir_subject_type_t t, int ptr, char* buffer, int buffer_size) {
    for (int i = 0; i < ptr; i++) {
        buffer += snprintf(buffer, buffer_size, "ptr ");
    }

    switch (t) {
        case HIR_GLBVARARR: case HIR_STKVARARR:
        case HIR_TMPVARARR:  buffer += snprintf(buffer, buffer_size, "arr"); break;
        case HIR_STKVARF64: case HIR_TMPVARF64: case HIR_F64NUMBER:
        case HIR_GLBVARF64:  buffer += snprintf(buffer, buffer_size, "f64"); break;
        case HIR_STKVARU64: case HIR_TMPVARU64: case HIR_U64NUMBER:
        case HIR_GLBVARU64:  buffer += snprintf(buffer, buffer_size, "u64"); break;
        case HIR_STKVARI64: case HIR_TMPVARI64: case HIR_I64NUMBER:
        case HIR_GLBVARI64:  buffer += snprintf(buffer, buffer_size, "i64"); break;
        case HIR_STKVARF32: case HIR_TMPVARF32: case HIR_F32NUMBER:
        case HIR_GLBVARF32:  buffer += snprintf(buffer, buffer_size, "f32"); break;
        case HIR_STKVARU32: case HIR_TMPVARU32: case HIR_U32NUMBER:
        case HIR_GLBVARU32:  buffer += snprintf(buffer, buffer_size, "u32"); break;
        case HIR_STKVARI32: case HIR_TMPVARI32: case HIR_I32NUMBER:
        case HIR_GLBVARI32:  buffer += snprintf(buffer, buffer_size, "i32"); break;
        case HIR_STKVARU16: case HIR_GLBVARU16: case HIR_U16NUMBER:
        case HIR_TMPVARU16:  buffer += snprintf(buffer, buffer_size, "u16"); break;
        case HIR_GLBVARI16: case HIR_TMPVARI16: case HIR_I16NUMBER:
        case HIR_STKVARI16:  buffer += snprintf(buffer, buffer_size, "i16"); break;
        case HIR_GLBVARU8:  case HIR_STKVARU8:  case HIR_U8NUMBER:
        case HIR_TMPVARU8:   buffer += snprintf(buffer, buffer_size, "u8");  break;
        case HIR_STKVARI8:  case HIR_GLBVARI8:  case HIR_I8NUMBER:
        case HIR_TMPVARI8:   buffer += snprintf(buffer, buffer_size, "i8");  break;
        case HIR_STKVARI0:  case HIR_TMPVARI0:
        case HIR_GLBVARI0:   buffer += snprintf(buffer, buffer_size, "i0");  break;
        case HIR_NUMBER:     buffer += snprintf(buffer, buffer_size, "num"); break;
        case HIR_U8CONSTVAL:  case HIR_I8CONSTVAL:
        case HIR_U16CONSTVAL: case HIR_I16CONSTVAL:
        case HIR_U32CONSTVAL: case HIR_I32CONSTVAL:
        case HIR_U64CONSTVAL: case HIR_I64CONSTVAL:
            buffer += snprintf(buffer, buffer_size, "cnt"); break;
        default: break;
    }

    return 1;
}

int HIRVIS_HELPERS_create_type_name_from_tid(symbol_id_t t_id, sym_table_t* smt, char* buffer, int buffer_size) {
    type_info_t ti;
    if (!TPTB_get_info_id(t_id, &ti, &smt->t)) return 0;
    for (int i = 0; i < ti.ptr; i++) {
        buffer += snprintf(buffer, buffer_size, "ptr ");
    }

    switch (ti.t) {
        case TYPE_PRIMITIVE: buffer += snprintf(buffer, buffer_size, "%s", DUMP_format_token_type(ti.body.primitive.token)); break;
        case TYPE_CUSTOM:    buffer += snprintf(buffer, buffer_size, "%s", ti.name->body);                                   break;
        default: break;
    }

    return 1;
}

int HIRVIS_HELPERS_compare_expected_with_provided(symbol_id_t t_id, hir_subject_t* provided, sym_table_t* smt) {
    type_info_t ti;
    if (!TPTB_get_info_id(t_id, &ti, &smt->t)) return 0;

    if (ti.ptr != provided->ptr) return 0;
    if (ti.t != TYPE_CUSTOM && ti.ptr > 0) return 1;
    if (ti.t == TYPE_PRIMITIVE) {
        token_t _ = { .t_type = ti.body.primitive.token };
        return HIR_get_type_size(HIR_get_tmptype_tkn(&_, 0)) ==
               HIR_get_type_size(HIR_get_tmp_type(provided->t));
    }

    variable_info_t pvi;
    if (
        HIR_is_vartype(provided->t) &&
        VRTB_get_info_id(provided->storage.var.v_id, &pvi, &smt->v)
    ) return TPTB_resolve_parent(t_id, &smt->t) == TPTB_resolve_parent(pvi.t_id, &smt->t);
    return 0;
}

int HIRVIS_HELPERS_is_library_syscall_call(hir_block_t* b, sym_table_t* smt) {
    if (
        b->op != HIR_FCLL  && b->op != HIR_STORE_FCLL &&
        b->op != HIR_ECLL  && b->op != HIR_STORE_ECLL &&
        b->op != HIR_UFCLL && b->op != HIR_STORE_UFCLL
    ) return 0;
    if (!b->sarg || b->sarg->t != HIR_FNAME) return 0;

    func_info_t fi;
    if (!FNTB_get_info_id(b->sarg->storage.str.s_id, &fi, &smt->f)) return 0;
    return fi.name && fi.name->requals(fi.name, "syscall");
}

int HIRVIS_HELPERS_resolve_array_source(hir_subject_t* subject, sym_table_t* smt, symbol_id_t* array_id, array_info_t* ai) {
    if (!subject || !HIR_is_vartype(subject->t)) return 0;

    symbol_id_t source_id = subject->storage.var.v_id;
    if (ARTB_get_info(source_id, ai, &smt->a)) {
        if (array_id) *array_id = source_id;
        return 1;
    }

    set_t slaves;
    int found = 0;
    ALLIAS_get_slaves(source_id, &slaves, &smt->m);
    set_foreach (symbol_id_t slave, &slaves) {
        if (ARTB_get_info(slave, ai, &smt->a)) {
            if (array_id) *array_id = slave;
            found = 1;
            break;
        }
    }

    set_free(&slaves);
    return found;
}

int HIRVIS_HELPERS_subject_can_be_ge_llong_at_block(
    z3_analyzer_t* z3, cfg_func_t* function, cfg_block_t* block, hir_subject_t* subject, sym_table_t* smt, long long value
) {
    defined_variable_t di;
    if (HIRVIS_HELPERS_resolve_subject_value(subject, smt, &di)) {
        if (di.defined_value == 1 || di.defined_value == 2) {
            return di.const_value >= value;
        }
    }

    int z3_answer = Z3_check_subject_ge_llong_at_block(z3, function, block, subject, value);
    return z3_answer == Z3A_YES || 
           z3_answer == Z3A_MAYBE;
}
