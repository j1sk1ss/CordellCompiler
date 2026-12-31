/* Basically, this is the main logic of the compiler.
   There you can see how CLI arguments affect the process,
   changes the output and invoke optimizations.

   If you want to alter the file, feel free to do so. But, remember
   to split logic among the files (in the directory). Previous
   versions of the builder were huge and I was forced to split
   it to different files.  */
#include <builder.h>
// idk
#include <gem_data.h>

static const char* _disabled_backend(arch_type_t target) {
    switch (target) {
        case LINUX64: {
#ifdef CPL_DISABLE_X86_64_GNU_NASM
            return "x86_64_gnu_nasm";
#else
            return NULL;
#endif
        }
        case I386: {
#ifdef CPL_DISABLE_I386_GNU_NASM
            return "i386_gnu_nasm";
#else
            return NULL;
#endif
        }
        case MACHO64: {
#ifdef CPL_DISABLE_X86_64_MACHO_NASM
        return "x86_64_macho_nasm";
#else
        return NULL;
#endif
        }
        default: return NULL;
    }
}

static void _close_code_files(list_t* files) {
    foreach (int fd, files) {
        if (fd >= 0) close(fd);
    }

    list_free(files);
}

static int _open_code_files(options_t* opts, list_t* out) {
    foreach (char* input_file, &opts->locations.files) {
        int fd = open(input_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "File %s isn't found!\n", input_file);
            return 0;
        }

        if (!list_add(out, (void*)(long)fd)) {
            fprintf(stderr, "Can't save input file descriptor\n");
            close(fd);
            return 0;
        }
    }

    return 1;
}

static int _run_pp(options_t* opts, deftb_t* macros, list_t* files /* NOTE: this is a list of FileDescriptors!!! */ ) {
    header_finder_ctx_t finctx = {
        .bpath = opts->locations.include,
        .spath = opts->locations.stdlib
    };

    foreach (int fd, files) {
        pp_ctx_t ppctx;
        PP_init_pp_ctx(&ppctx);

        int ffd = PP_perform(fd, &finctx, &ppctx, macros);
        if (ffd < 0) {
            fprintf(stderr, "Failed to preprocess %d\n", fd);
            return 0;
        }

        if (!opts->flags.preprocess_only) {
            if (!list_replace(files, (void*)(long)fd, (void*)(long)ffd)) {
                close(ffd);
                return 0;
            }

            close(fd);
            continue;
        }

        FILE* output = stdout;
        if (opts->locations.output) {
            output = fopen(opts->locations.output, "w");
            if (!output) {
                fprintf(stderr, "Can't open output file %s: %s\n", opts->locations.output, strerror(errno));
                close(ffd);
                return 0;
            }
        }

        if (!BUILD_copy_fd_to_stream(ffd, output)) {
            fprintf(stderr, "Can't write preprocessed output for %d\n", fd);
            if (output != stdout) fclose(output);
            close(ffd);
            return 0;
        }

        if (output != stdout) fclose(output);
        if (!list_replace(files, (void*)(long)fd, (void*)(long)-1)) {
            close(ffd);
            return 0;
        }

        close(fd);
        close(ffd);
    }

    return 1;
}

static int _tokenize_files(list_t* files, list_t* out) {
    foreach (int fd, files) {
        list_t* tokens = (list_t*)mm_malloc(sizeof(list_t));
        if (!tokens) {
            fprintf(stderr, "Can't allocate token list\n");
            return 0;
        }

        list_init(tokens);
        if (!list_push_back(out, tokens)) {
            mm_free(tokens);
            fprintf(stderr, "Can't save token list\n");
            return 0;
        }

        if (
            !TKN_tokenize(fd, tokens) || 
            !list_size(tokens)
        ) {
            fprintf(stderr, "ERROR! tkn == NULL!\n");
            return 0;
        }

        MRKP_mnemonics(tokens);
        MRKP_variables(tokens);

        if (!list_replace(files, (void*)(long)fd, (void*)(long)-1)) return 0;
        close(fd);
    }

    return 1;
}

static int _generate_ast(ast_ctx_t* sctx, sym_table_t* smt, list_t* ttokens) {
    foreach (list_t* tokens, ttokens) {
        if (!AST_parse_tokens(tokens, sctx, smt)) {
            fprintf(stderr, "AST tree creation error!\n");
            return 0;
        }
    }

    return 1;
}

int BUILD_start(int argc, char* argv[]) {
    if (argc == 1) {
        BUILD_print_help_message();
        return EXIT_FAILURE;
    }

    mm_init();

    options_t options;
    if (!BUILD_parse_input_args(argv, argc, &options)) {
        fprintf(stderr, "Can't parse input arguments\n");
        return EXIT_FAILURE;
    }

    if (options.flags.show_help) {
        BUILD_print_help_message();
        BUILD_unload_options(&options);
        return EXIT_SUCCESS;
    }
    else if (options.flags.show_something) {
        fwrite(gem_data, 1, gem_data_len, stdout);
        BUILD_unload_options(&options);
        return EXIT_SUCCESS;
    }
    else if (options.flags.show_version) {
        BUILD_print_version(stdout);
        BUILD_unload_options(&options);
        return EXIT_SUCCESS;
    }

    char stdlib_path[PATH_MAX] = { 0 }, runtime_path[PATH_MAX] = { 0 };
    options.locations.stdlib   = BUILD_find_stdlib(argv[0], stdlib_path, sizeof(stdlib_path));
    options.locations.runtime  = BUILD_find_runtime_library(argv[0], runtime_path, sizeof(runtime_path));

    if (options.flags.print_stdlib) {
        if (options.locations.stdlib) {
            puts(options.locations.stdlib);
            BUILD_unload_options(&options);
            return EXIT_SUCCESS;
        }

        fprintf(stderr, "CPL standard library isn't found\n");
        BUILD_unload_options(&options);
        return EXIT_FAILURE;
    }

    if (!list_size(&options.locations.files)) {
        fprintf(stderr, "No input files\n");
        BUILD_unload_options(&options);
        return EXIT_FAILURE;
    }

    const char* disabled_backend = _disabled_backend(options.config.sys_type);
    if (disabled_backend && !options.flags.preprocess_only && options.build_mode != BUILD_MODE_ANALYSIS) {
        fprintf(stderr, "Backend %s is disabled in this build\n", disabled_backend);
        BUILD_unload_options(&options);
        return EXIT_FAILURE;
    }

    CONF_set_config(BUILD_make_config(&options));

    deftb_t macros;
    MCTB_init(&macros);
    
    switch (CONF_get_system_type()) {
        case LINUX64:   PP_predefine_flag(&macros, "CCPL_GNU64");     goto _predefine_64size;
        case WINDOWS64: PP_predefine_flag(&macros, "CCPL_WINDOWS64"); goto _predefine_64size;
        case MACHO64: {
            PP_predefine_flag(&macros, "CCPL_MACHO64");
_predefine_64size: {}
            PP_predefine_value(&macros, "usize", "u64");
            PP_predefine_value(&macros, "isize", "i64");
            break;
        }
        case I386: {
            PP_predefine_flag(&macros, "CCPL_GNUI386");
            PP_predefine_value(&macros, "usize", "u32");
            PP_predefine_value(&macros, "isize", "i32");
        }
        default: break;
    }

    foreach (cli_define_t* define, &options.locations.defines) {
        MCTB_put_define(define->name,  define->value,  &macros);
    }

    list_t token_lists, object_files, code_files;
    list_init(&token_lists);
    list_init(&object_files);
    list_init(&code_files);

    sym_table_t smt;
    SMT_init(&smt);

    ast_ctx_t sctx;
    AST_init_ctx(&sctx);

    if (
        !_open_code_files(&options, &code_files)         ||
        !_run_pp(&options, &macros, &code_files)         ||
        (!options.flags.preprocess_only && (
            !_tokenize_files(&code_files, &token_lists)  ||
            !_generate_ast(&sctx, &smt, &token_lists)
        ))
    ) {
        _close_code_files(&code_files);
        BUILD_unload_token_lists(&token_lists);
        AST_unload_ctx(&sctx);
        SMT_unload(&smt);
        MCTB_unload(&macros);
        list_free(&object_files);
        BUILD_unload_options(&options);
        return EXIT_FAILURE;
    }

    if (options.flags.preprocess_only) {
        _close_code_files(&code_files);
        AST_unload_ctx(&sctx);
        SMT_unload(&smt);
        goto _exit;
    }

    if (!AST_finalize_parse(&sctx, &smt)) {
        fprintf(stderr, "AST finalization error!\n");
        return 1;
    }

    if (
        list_size(&options.locations.symtab_types) &&
        !BUILD_emit_requested_symtabs(&smt, &options.locations.symtab_types)
    ) {
        fprintf(stderr, "Symtab dump emission failed\n");
        return 1;
    }

    if (!BUILD_emit_ast(&sctx, &options)) return 1;

    if (options.flags.ast_analysis && (STRICT_ACTION(SEM_perform_ast_check(&sctx, &smt, DEF_CONF) <= 0))) {
        fprintf(stderr, "CSA: AST analysis failed\n");
        return 1;
    }

    hir_ctx_t hirctx = { 0 };
    HIR_generate(&sctx, &hirctx, &smt);
    cfg_ctx_t cfgctx = { .cid = 0 };
    HIR_CFG_build(&hirctx, &cfgctx, &smt);
    call_graph_t callctx;
    HIR_CG_build(&cfgctx, &callctx, &smt);

    // High function preparation
    HIR_FUNC_set_unused_duplicated_functions(&cfgctx);       // clear functions (after generic resolution)
    HIR_FUNC_set_last_return(&cfgctx);                       // last return
    if (!HIR_FUNC_generate_test_function(&hirctx, &cfgctx, &smt)) { // @[test] functions
        fprintf(stderr, "Test entry generation failed\n");
        HIR_CG_unload(&callctx);
        HIR_CFG_unload(&cfgctx);
        HIR_unload_blocks(hirctx.hot.h);
        BUILD_unload_token_lists(&token_lists);
        AST_unload_ctx(&sctx);
        SMT_unload(&smt);
        return 1;
    }

    // OPT: Tail recursion elimination
    if (options.config.tre) {
        HIR_FUNC_perform_tre(&cfgctx, &smt);
    }

    RELOAD_CFG;

    HIR_CFG_create_domdata(&cfgctx);
    HIR_FUNC_set_defer_calls(&cfgctx);
        
    ltree_ctx_t lctx;
    map_init(&lctx.lmap, MAP_NO_CMP);
    HIR_LOOP_mark_loops(&cfgctx, &lctx);

    // OPT: Function inline optimization
    if (options.config.finline) {
        HIR_FUNC_perform_inline(&cfgctx, &lctx, &smt);
        HIR_LTREE_unload_ctx(&lctx);
        RELOAD_CFG;
        HIR_CFG_create_domdata(&cfgctx);
        map_init(&lctx.lmap, MAP_NO_CMP);
        HIR_LOOP_mark_loops(&cfgctx, &lctx);
    }

    HIR_LTREE_canonicalization(&cfgctx, &lctx);

    HIR_CFG_unload_domdata(&cfgctx);
    HIR_CFG_finalize_before_dom(&cfgctx);
    HIR_CFG_create_domdata(&cfgctx);

    ssa_ctx_t ssactx;
    map_init(&ssactx.vers, MAP_NO_CMP);
    HIR_SSA_insert_phi(&cfgctx, &smt);
    HIR_SSA_rename(&cfgctx, &ssactx, &smt);
    map_free_force(&ssactx.vers);
    HIR_compute_homes(&hirctx);

    // OPT: LICM
    if (
        options.config.licm &&
        options.config.constant // licm without constant will break the code
    ) HIR_LTREE_licm(&cfgctx, &lctx, &smt);

#ifndef CPL_ENABLE_Z3
    if (options.config.z3opt) {
        fprintf(stderr, "'--z3opt' flag is active, but Z3 isn't installed! Install Z3 to use Z3 optimizations!\n");
    }
#endif

    HIR_CFG_make_allias(&cfgctx, &smt);
    dag_ctx_t dagctx = { .curr_id = 0 };
    HIR_DAG_init(&dagctx);

    int needs_hir_analysis = options.flags.hir_analysis || options.build_mode == BUILD_MODE_ANALYSIS;
    while (1) {
        if (
            options.config.constant || // constfold uses DAG info
            needs_hir_analysis      || // HIR CSA uses DAG info
            options.config.z3opt
        ) HIR_DAG_generate(&cfgctx, &dagctx, &smt);

        if (options.config.constant || needs_hir_analysis) {
            HIR_DAG_CFG_rebuild(&cfgctx, &dagctx);
            HIR_DAG_mark_unused_entries(&cfgctx, &dagctx);
            int folded = 0;
            do {
                folded = 0;
                HIR_sparse_const_propagation(&cfgctx, &dagctx, &smt);
                folded = HIR_sparse_const_funcall_propagation(&cfgctx, &smt) || folded;
                folded = HIR_sparce_const_fret_propagation(&cfgctx, &smt)    || folded;
            } while (folded);
        }

        int changed = FUNC_HIR_deadbranch(&cfgctx, &smt);
        if (options.config.z3opt) changed = FUNC_HIR_Z3OP_deadbranch(&cfgctx, &smt) || changed;
        if (!changed) break;

        HIR_DAG_unload(&dagctx);
        HIR_DAG_init(&dagctx);
        HIR_CFG_unload_domdata(&cfgctx);
        HIR_CFG_finalize_before_dom(&cfgctx);
        HIR_CFG_create_domdata(&cfgctx);
        HIR_LTREE_unload_ctx(&lctx);
        map_init(&lctx.lmap, MAP_NO_CMP);
        HIR_LOOP_mark_loops(&cfgctx, &lctx);
        HIR_LTREE_canonicalization(&cfgctx, &lctx);
    }

    if ((options.config.constant || needs_hir_analysis) && options.config.licm) HIR_LOOP_perform_dle(&lctx, &smt);
    HIR_DAG_mark_unused_entries(&cfgctx, &dagctx);

    if (needs_hir_analysis && (STRICT_ACTION(SEM_perform_hir_check(&cfgctx, &dagctx, &smt, DEF_CONF) <= 0))) {
        fprintf(stderr, "CSA: HIR analysis failed\n");
        return 1;
    }

    // OPT: Loop unroll
    if (options.config.unroll) {
        int unrolled = HIR_LTREE_unroll(&lctx, &smt);
        if (unrolled < 0) {
            fprintf(stderr, "Loop unrolling failed\n");
            HIR_DAG_unload(&dagctx);
            HIR_LTREE_unload_ctx(&lctx);
            HIR_CG_unload(&callctx);
            HIR_CFG_unload(&cfgctx);
            HIR_unload_blocks(hirctx.hot.h);
            BUILD_unload_token_lists(&token_lists);
            AST_unload_ctx(&sctx);
            SMT_unload(&smt);
            return 1;
        }
        else if (unrolled > 0) {
            HIR_compute_homes(&hirctx);
            HIR_LTREE_unload_ctx(&lctx);
            HIR_CFG_unload_domdata(&cfgctx);
            HIR_CFG_create_domdata(&cfgctx);
            map_init(&lctx.lmap, MAP_NO_CMP);
            HIR_LOOP_mark_loops(&cfgctx, &lctx);
        }
    }

    HIR_CFG_squeeze_blocks(&cfgctx);

    if (!BUILD_emit_hir(&hirctx, &cfgctx, &smt, &options)) return 1;

    if (options.build_mode == BUILD_MODE_ANALYSIS) {
        HIR_DAG_unload(&dagctx);
        HIR_LTREE_unload_ctx(&lctx);
        HIR_CG_unload(&callctx);
        HIR_CFG_unload(&cfgctx);
        HIR_unload_blocks(hirctx.hot.h);
        BUILD_unload_token_lists(&token_lists);
        AST_unload_ctx(&sctx);
        SMT_unload(&smt);
        goto _exit;
    }

    lir_ctx_t lirctx = { 0 };
    LIR_generate(&cfgctx, &lirctx, &smt);

    // OPT: Const propagation -- part 2
    if (options.config.constant) {
        LIR_apply_sparse_const_propagation(&cfgctx, &smt);
    }

    // OPT: Tail Call Optimization
    if (options.config.tco) {
        LIR_FUNC_perform_tco(&cfgctx, &smt);
    }

    // OPT: Copy propagation
    if (options.config.copy_prop) {
        LIR_variable_copy_propagation(&cfgctx, &smt);
        LIR_drop_unused_variables(&cfgctx);
    }

    inst_selector_t  inst_sel;
    register_saver_t reg_save;
    mem_selector_t   mem_sel;
    peephole_t       pph;
    asm_gen_t        asmgen;
    long             (*precolor)(lir_registers_t);
    switch (CONF_get_system_type()) {
#ifndef CPL_DISABLE_X86_64_MACHO_NASM
        default:
        case MACHO64: {
            inst_sel.select_instructions = x86_64_macho_nasm_instruction_selection;
            reg_save.save_registers      = x86_64_macho_nasm_caller_saving;
            mem_sel.select_memory        = x86_64_macho_nasm_memory_selection;
            mem_sel.validate_memory      = x86_64_macho_nasm_memory_validation;
            asmgen.generator             = x86_64_macho_nasm_generate_asm;
            precolor                     = x86_64_gnu_precolored_reg_to_color;
            pph.perform_peephole         = x86_64_gnu_nasm_peephole_optimization;
            break;
        }
#else
        default: return EXIT_FAILURE;
#endif
#ifndef CPL_DISABLE_X86_64_GNU_NASM
        case LINUX64: {
            inst_sel.select_instructions = x86_64_gnu_nasm_instruction_selection;
            reg_save.save_registers      = x86_64_gnu_nasm_caller_saving;
            mem_sel.select_memory        = x86_64_gnu_nasm_memory_selection;
            mem_sel.validate_memory      = x86_64_gnu_nasm_memory_validation;
            asmgen.generator             = x86_64_gnu_nasm_generate_asm;
            precolor                     = x86_64_gnu_precolored_reg_to_color;
            pph.perform_peephole         = x86_64_gnu_nasm_peephole_optimization;
            break;
        }
#endif
#ifndef CPL_DISABLE_I386_GNU_NASM
        case I386: {
            inst_sel.select_instructions = i386_gnu_nasm_instruction_selection;
            reg_save.save_registers      = i386_gnu_nasm_caller_saving;
            mem_sel.select_memory        = i386_gnu_nasm_memory_selection;
            mem_sel.validate_memory      = i386_gnu_nasm_memory_validation;
            asmgen.generator             = i386_gnu_nasm_generate_asm;
            precolor                     = i386_gnu_precolored_reg_to_color;
            pph.perform_peephole         = x86_64_gnu_nasm_peephole_optimization;
            break;
        }
#endif
    }

    if (!LIR_select_instructions(&cfgctx, &smt, &inst_sel)) return EXIT_FAILURE;

    LIR_DFG_compute_inout(&cfgctx);
    LIR_DFG_create_deall(&cfgctx, &smt);

    if (!BUILD_emit_lir(&lirctx, &cfgctx, &smt, &options)) return 1;

    map_t colors;
    map_init(&colors, MAP_NO_CMP);
    LIR_RA_init_colors(&colors, &smt, precolor);

    LIR_regalloc(&cfgctx, &smt, &colors);
    LIR_RA_sort_phi_movs(&cfgctx, &colors);
    LIR_select_memory(&cfgctx, &colors, &smt, &mem_sel);

    // OPT: Copy propagation -- part 2
    if (options.config.copy_prop) {
        LIR_register_copy_propagation(&cfgctx);
    }

    LIR_destroy_ssa(&cfgctx);
    if (!LIR_save_registers(&cfgctx, &smt, &reg_save)) return EXIT_FAILURE;

    // OPT: Peephole optimization
    if (options.config.peephole) {
        LIR_peephole_optimization(&cfgctx, &pph);
    }
        
    if (!LIR_validate_memory(&cfgctx, &smt, &mem_sel)) return EXIT_FAILURE;
    LIR_clear_global_variables(&cfgctx, &smt);

    char *asm_path = BUILD_make_temp_path(), *obj_path = BUILD_make_temp_path();
    if (!asm_path || !obj_path) {
        fprintf(stderr, "Can't create temporary files\n");
        return 1;
    }

    FILE* asm_file = fopen(asm_path, "w");
    if (!asm_file) {
        fprintf(stderr, "Can't open temporary asm file %s: %s\n", asm_path, strerror(errno));
        return 1;
    }

    ASM_generate(&cfgctx, &smt, &asmgen, asm_file);
    if (options.config.emit_asm) {
        const char* asm_output = BUILD_output_path_or_default(options.locations.asm_output, "output.s");
        FILE* asm_emit = fopen(asm_output, "w");
        if (!asm_emit) {
            fprintf(stderr, "Can't open ASM output file %s: %s\n", asm_output, strerror(errno));
            return 1;
        }

        ASM_generate(&cfgctx, &smt, &asmgen, asm_emit);
        fclose(asm_emit);
    }

    fclose(asm_file);

    if (!BUILD_compile_asm_to_object(&options, asm_path, obj_path)) {
        fprintf(stderr, "ASM compilation failed\n");
        return 1;
    }

    unlink(asm_path);
    mm_free(asm_path);
    if (options.build_mode != BUILD_MODE_OBJECT) {
        if (!list_push_back(&object_files, obj_path)) {
            mm_free(obj_path);
            fprintf(stderr, "Can't save object file path\n");
            return 1;
        }
    }
    else {
        const char* object_output = BUILD_output_path_or_default(options.locations.output, "output.o");
        if (!BUILD_move_file_path(obj_path, object_output)) {
            fprintf(stderr, "Can't write object file %s: %s\n", object_output, strerror(errno));
            mm_free(obj_path);
            return 1;
        }

        mm_free(obj_path);
    }

    map_free(&colors);
    LIR_unload_blocks(lirctx.h);
    HIR_DAG_unload(&dagctx);
    HIR_LTREE_unload_ctx(&lctx);
    HIR_CG_unload(&callctx);
    HIR_CFG_unload(&cfgctx);
    HIR_unload_blocks(hirctx.hot.h);
    BUILD_unload_token_lists(&token_lists);
    AST_unload_ctx(&sctx);

    SMT_unload(&smt);
    _close_code_files(&code_files);

_exit: {}

    if (
        options.build_mode == BUILD_MODE_EXECUTABLE &&
        !options.flags.preprocess_only              &&
        list_size(&object_files) > 0
    ) {
        if (!BUILD_link_objects(&options, &object_files)) {
            fprintf(stderr, "Linking failed\n");
            return 1;
        }
    }

    foreach (char* object_file, &object_files) {
        if (object_file) {
            unlink(object_file);
            mm_free(object_file);
        }
    }

    MCTB_unload(&macros);
    list_free(&object_files);
    BUILD_unload_token_lists(&token_lists);
    BUILD_unload_options(&options);
    return EXIT_SUCCESS;
}
