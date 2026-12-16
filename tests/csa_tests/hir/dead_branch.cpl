@[entry]
function foo(i32 a) {
    if a > 10 && a <= 20; {
        return 1;
    }

    if a == 15; { :/ CSA: emitted hir.constant_if /:
        return 10;
    }

    return 20;
}
