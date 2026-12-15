function foo(i32 a) -> i32 {
    return a - 10;
}

start() {
    ptr i32 a = 0xB8400;
    ptr i32 b = 0xB8400;
    @[no_fall]
    @[select(straight)]
    switch 1; { :/ CSA: emmited hir.constant_if /:
        case 1; { 
            a = foo(10); :/ CSA: emmited hir.wrong_arg_type /:
            if 1; { :/ CSA: emmited hir.constant_if /: :/ CSA: emmited hir.constant_if /:
                b = a;
            }
        }
        case 2; { a = 1002; }
        default { a = 1111; }
    }

    exit dref b; :/ CSA: emmited hir.constant_if /:
}
