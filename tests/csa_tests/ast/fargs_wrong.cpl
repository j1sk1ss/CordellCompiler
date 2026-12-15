function foo(i8 a) -> i0;
start() {
    foo(0xFFFF); :/ CSA: emmited ast.wrong_arg_type /:
    i8 a = 0;
    foo(ref a); :/ CSA: emmited ast.wrong_arg_type /:
    exit 1;
}
