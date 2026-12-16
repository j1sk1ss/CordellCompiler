@[entry]
function foo() {
    ptr i32 a = 1;
    ptr i32 b = 1;
    if 1; { :/ CSA: emitted hir.constant_if /: :/ CSA: emitted hir.constant_if /:
        @[no_fall]
        @[select(straight)]
        switch 1; { :/ CSA: emitted hir.constant_if /:
            case 1; { a = 0; }
            case 2; { a = 1; }
            default { a = 1; }
        }
        b = a;
    }
    else {
        a = 2;
    }
    ptr i32 c = b;
    dref c; :/ CSA: emitted hir.null.gdref /:
}
