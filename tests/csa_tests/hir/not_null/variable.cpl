function always_zero() -> ptr i32 {
    0
}
start() {
    @[not_null] ptr i32 buffer = 0xB0700;
    i32 a = 0;

    if a; buffer = a as ptr i32; :/ CSA: emmited hir.constant_if /:
    else buffer = 1;

    buffer = always_zero();
}
