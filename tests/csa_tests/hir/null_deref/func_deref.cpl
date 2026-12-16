function foo(ptr i8 msg) {
    dref msg = 0 as i8; :/ CSA: emitted hir.ldref /:
}

function bar(ptr i8 msg) {
    dref msg = 0 as i8; :/ CSA: emitted hir.ldref /:
}

start() {
    foo(0 as ptr i8);
    bar(0 as ptr i8);
    bar(1 as ptr i8);
}
