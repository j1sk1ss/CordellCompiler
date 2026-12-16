function foo() {
    i32 a = 10;
    i32 b = 12;
    i32 c = 0;

    if (a + b) * c; { :/ CSA: emitted hir.constant_if /:
        exit 1;
    }

    exit 2;
}
