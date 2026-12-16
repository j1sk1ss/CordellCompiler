extern function free(ptr i0 p) -> i0;
extern function malloc(i64 size) -> ptr i0;
start() {
    ptr i0 p = malloc(0); :/ CSA: emitted hir.wrong_arg_type /: :/ CSA: emitted hir.glibc_args /:
    free(p); :/ CSA: emitted hir.noret_assign /: :/ CSA: emitted hir.glibc_args /:
    ptr i0 null = 0 as ptr i0;
    free(null); :/ CSA: emitted hir.noret_assign /: :/ CSA: emitted hir.glibc_args /:
}
