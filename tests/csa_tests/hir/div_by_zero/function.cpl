function foo(i32 a) -> i32 {
    return 100 / a; :/ CSA: emitted hir.division_by_zero /:
}

start(i32 a) {
    foo(a); :/ CSA: emitted hir.unused_rtype /:
    if a != 0; {
        foo(a); :/ CSA: emitted hir.unused_rtype /:
    }
}
