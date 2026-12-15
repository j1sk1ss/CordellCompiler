@[entry]
function foo() {
    ptr i32 a = 1;
    ptr i32 b = 1;

    @[select(straight)]
    @[no_fall]
    switch 1; { :/ CSA: emmited hir.constant_if /:
        case 1; { a = 3; }
        case 2; { a = 2; } :/ CSA: emmited hir.constant_if /:
        case 3; { a = 0; }
        default { a = 0; }
    }

    @[select(straight)]
    @[no_fall]
    switch 1; { :/ CSA: emmited hir.constant_if /: :/ CSA: emmited hir.constant_if /:
        case 1; { b = 1; } :/ CSA: emmited hir.constant_if /:
        case 2; { b = 2; }
        default { b = 3; }
    }

    dref a = 1;
    dref b = 1;
}
