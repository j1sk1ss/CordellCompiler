#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <preproc/pp.h>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Not enough arguments! Expected 3, got %i!\n", argc);
        return 1;
    }

    mm_init();

    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "File %s isn't found!\n", argv[1]);
        return 1;
    }

    header_finder_ctx_t finctx = { .bpath = argv[2] };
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

    char pdata[8192] = { 0 };
    pread(fd, pdata, sizeof(pdata), 0);
    printf("%s\n", pdata);

    close(fd);
    return EXIT_SUCCESS;
}
