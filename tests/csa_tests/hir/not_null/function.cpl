function free(@[not_null] ptr i0 p) -> i0;

start() {
    i32 a;
    ptr i32 buffer = ref a;

    ptr i32 empty_buffer = 0;

    free(buffer); :/ CSA: emmited hir.noret_assign /:
    free(empty_buffer); :/ CSA: emmited hir.noret_assign /: :/ CSA: emmited hir.null_notnull /: :/ CSA: emmited hir.glibc_args /:

    if a == 1; empty_buffer = buffer;

    free(buffer); :/ CSA: emmited hir.noret_assign /:
    free(empty_buffer); :/ CSA: emmited hir.noret_assign /: :/ CSA: emmited hir.null_notnull /: :/ CSA: emmited hir.glibc_args /:
}
