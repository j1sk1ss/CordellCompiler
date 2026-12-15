function syscall(i64 number, ...) -> i64;
function print(ptr i8 a, i32 len) -> i0 {
    syscall(0x2000004, 1 as i32 as i32, a, len); :/ CSA: emmited hir.syscall /: :/ CSA: emmited hir.syscall /:
}

start() {
    print(0 as ptr i8, 10); :/ CSA: emmited hir.wrong_arg_type /:
}
