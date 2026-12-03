#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

#include <preproc/pp.h>
#include <prep/token.h>
#include <prep/markup.h>
#include <ast/ast.h>
#include <ast/astgen.h>
#include <ast/dump.h>
#include <ast/astgen/astgen.h>

#include <hir/hirgen.h>
#include <hir/hirgens/hirgens.h>
#include <hir/cfg.h>
#include <hir/ssa.h>
#include <hir/func.h>

#include <hir/dag.h>
#include <hir/constfold.h>
#include "../../../../misc/cfg_helper.h"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Not enough arguments! Expected 3, got %i!\n", argc);
        return 1;
    }

    mm_init();

    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "File [name=%s] isn't found!\n", argv[1]);
        return 1;
    }

    finder_ctx_t finctx = { .bpath = argv[2] };
    deftb_t macros;
    MCTB_init(&macros);
    pp_ctx_t ppctx;
    PP_init_pp_ctx(&ppctx);
    fd = PP_perform(fd, &finctx, &ppctx, &macros);
    MCTB_unload(&macros);
    if (fd < 0) {
        fprintf(stderr, "Processed file %s isn't found!\n", argv[1]);
        return 1;
    }

    char pdata[2048] = { 0 };
    pread(fd, pdata, 2048, 0);

    list_t tokens;
    list_init(&tokens);
    if (!TKN_tokenize(fd, &tokens) || !list_size(&tokens)) {
        fprintf(stderr, "ERROR! tkn == NULL!\n");
        return 1;
    }

    MRKP_mnemonics(&tokens);
    MRKP_variables(&tokens);

    sym_table_t smt;
    SMT_init(&smt);

    ast_ctx_t sctx;
    AST_init_ctx(&sctx);

    if (!AST_parse_tokens(&tokens, &sctx, &smt)) {
        fprintf(stderr, "AST tree creation error!\n");
        return 1;
    }

    AST_finalize_parse(&sctx, &smt);

    hir_ctx_t hirctx = { 0 };
    HIR_generate(&sctx, &hirctx, &smt);
    cfg_ctx_t cfgctx = { .cid = 0 };
    HIR_CFG_build(&hirctx, &cfgctx, &smt);
    call_graph_t callctx;
    HIR_CG_build(&cfgctx, &callctx, &smt);    // Analyzation
    HIR_CG_perform_dfe(&callctx, &smt);       // Transformation
    HIR_CG_apply_dfe(&cfgctx, &smt);      // Analyzation
    HIR_CFG_create_domdata(&cfgctx);          // Analyzation
    ltree_ctx_t lctx;
    map_init(&lctx.lmap, MAP_NO_CMP);
    HIR_LOOP_mark_loops(&cfgctx, &lctx);
    HIR_LTREE_canonicalization(&cfgctx, &lctx);      // Transform
    HIR_CFG_unload_domdata(&cfgctx);          // Analyzation
    HIR_CFG_create_domdata(&cfgctx);          // Analyzation
    ssa_ctx_t ssactx;
    map_init(&ssactx.vers, MAP_NO_CMP);
    HIR_SSA_insert_phi(&cfgctx, &smt);        // Transform
    HIR_SSA_rename(&cfgctx, &ssactx, &smt);   // Transform
    HIR_compute_homes(&hirctx);               // Analyzation
    HIR_LTREE_licm(&cfgctx, &lctx, &smt);            // Transform
    HIR_CFG_make_allias(&cfgctx, &smt);       // Analyzation
    dag_ctx_t dagctx = { .curr_id = 0 };
    HIR_DAG_init(&dagctx);                    // Analyzation
    HIR_DAG_generate(&cfgctx, &dagctx, &smt); // Analyzation
    HIR_DAG_CFG_rebuild(&cfgctx, &dagctx);    // Analyzation
    
    int folded = 0;
    do {
        folded = 0;
        HIR_sparse_const_propagation(&cfgctx, &dagctx, &smt);
        folded = HIR_sparse_const_funcall_propagation(&cfgctx, &smt) || folded;
        folded = HIR_sparce_const_fret_propagation(&cfgctx, &smt)    || folded;
    } while (folded);

    map_foreach (variable_info_t* vi, &smt.v.vartb) {
        printf("id: %li, %s, ", vi->v_id, vi->name->body);
        for (int i = 0; i < vi->vfs.ptr; i++) printf("ptr ");
        printf("%s, s_id: %li", DUMP_format_token_type(vi->type), vi->s_id);
        if (vi->vdi.defined == DEFINED_VARIABLE) {
            printf(", value=%ld", vi->vdi.definition);
        }
        
        printf("\n");
    }

    map_free_force(&ssactx.vers);
    HIR_DAG_unload(&dagctx);
    HIR_LTREE_unload_ctx(&lctx);
    HIR_CG_unload(&callctx);
    HIR_CFG_unload(&cfgctx);
    HIR_unload_blocks(hirctx.hot.h);
    list_free_force_op(&tokens, (int (*)(void *))TKN_unload_token);
    AST_unload_ctx(&sctx);

    SMT_unload(&smt);

    if (mm_get_allocated()) {
        printf("\n<<ERROR>>\tMemory leak!\t%i != 0!\n", mm_get_allocated());
        return EXIT_FAILURE;
    }

    close(fd);
    return EXIT_SUCCESS;
}
