container smth {
    i32 a;
}
container els {
    i32 a;
}

start() {
    ptr fn(i32,i32)i32 fnc;
    fnc(1, 1); :/ CSA: emmited hir.wrong_arg_type /:

    ptr fn(ptr els)i0 a;
    ptr fn(ptr smth)i0 b;

    smth d;
    els k;

    a(ref d); :/ CSA: emmited hir.wrong_arg_type /:
    b(ref k); :/ CSA: emmited hir.wrong_arg_type /:

    a(ref k);
    b(ref d);
}
