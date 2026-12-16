function foo() -> ptr i32 {
    return 0;
}

start() {
    ptr i32 a = foo();
    exit dref a; :/ CSA: emitted hir.null.gdref /:
}
