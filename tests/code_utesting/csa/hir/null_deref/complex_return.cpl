: BUG :
function foo(i32 a) -> i32 {
    return a - 10;
}

start() {
    ptr i32 a = 0xB8400;
    ptr i32 b = 0xB8400;
    @[no_fall]
    @[select(straight)]
    switch 1; {
        case 1; { 
            a = foo(10);
            if 1; {
                b = a;
            }
        }
        case 2; { a = 1002; }
        default { a = 1111; }
    }

    exit dref b;
}

:/ OUTPUT
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 10:15
[WARNING] Function 'foo' has arguments of the wrong type. Consider using the 'as' operator.
    at: 12:15
    trace: Value '10' has type 'i8'. Consider using 'as i32'.
      at: 12:15
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 13:16
[WARNING] 'if' condition is always 'true'.
    at: 13:16
[WARNING] The 'then' branch is unreachable. Consider refactoring the code.
    at: 21:10
/: