function free(@[not_null] ptr i0 p) -> i0;

start() {
    i32 a;
    ptr i32 buffer = ref a;

    ptr i32 empty_buffer = 0;

    free(buffer); :/ CSA: emitted hir.noret_assign /:
    free(empty_buffer); :/ CSA: emitted hir.noret_assign /: :/ CSA: emitted hir.null_notnull /: :/ CSA: emitted hir.glibc_args /:

    if a == 1; empty_buffer = buffer;

    free(buffer); :/ CSA: emitted hir.noret_assign /:
    free(empty_buffer); :/ CSA: emitted hir.noret_assign /: :/ CSA: emitted hir.null_notnull /: :/ CSA: emitted hir.glibc_args /:
}
