@[entry]
function foo() {
    i32 a = 1;
    if 1; { :/ CSA: emmited hir.constant_if /: :/ CSA: emmited hir.constant_if /:
        a = 0;
    }
    ptr i32 b = (ref a) as ptr i32;
    exit dref b;
}
