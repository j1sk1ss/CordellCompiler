container smth {
    i32 a;
}
container els {
    i32 a;
}

start() {
    ptr fn(i32,i32)i32 fnc;
    fnc(1, 1);

    ptr fn(ptr els)i0 a;
    ptr fn(ptr smth)i0 b;

    smth d;
    els k;

    a(ref d);
    b(ref k);

    a(ref k);
    b(ref d);
}

:/ OUTPUT
[WARNING] Call of 'fnc' has arguments of the wrong type. Consider using the 'as' operator.
    at: 10:13
    trace: Value '1' has type 'i8'. Consider using 'as i32'.
      at: 10:13
    trace: Value '1' has type 'i8'. Consider using 'as i32'.
      at: 10:13
[WARNING] Call of 'a' has arguments of the wrong type. Consider using the 'as' operator.
    at: 18:13
    trace: Variable 'tmp' has type 'smth'. Consider using 'as ptr els'.
      at: 18:13
    trace: Variable 'tmp' is declared here.
      at: 18:13
[WARNING] Call of 'b' has arguments of the wrong type. Consider using the 'as' operator.
    at: 19:13
    trace: Variable 'tmp' has type 'els'. Consider using 'as ptr smth'.
      at: 19:13
    trace: Variable 'tmp' is declared here.
      at: 19:13
/: