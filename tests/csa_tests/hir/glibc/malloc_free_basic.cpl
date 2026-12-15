extern function free(ptr i0 p) -> i0;
extern function malloc(i64 size) -> ptr i0;
start() {
    ptr i0 p = malloc(0); :/ CSA: emmited hir.wrong_arg_type /: :/ CSA: emmited hir.glibc_args /:
    free(p); :/ CSA: emmited hir.noret_assign /: :/ CSA: emmited hir.glibc_args /:
    ptr i0 null = 0 as ptr i0;
    free(null); :/ CSA: emmited hir.noret_assign /: :/ CSA: emmited hir.glibc_args /:
}
