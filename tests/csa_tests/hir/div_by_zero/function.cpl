function foo(i32 a) -> i32 {
    return 100 / a; :/ CSA: emmited hir.division_by_zero /:
}

start(i32 a) {
    foo(a); :/ CSA: emmited hir.unused_rtype /:
    if a != 0; {
        foo(a); :/ CSA: emmited hir.unused_rtype /:
    }
}
