@[entry]
function foo() {
    ptr i32 a = 1;
    ptr i32 b = 1;

    @[select(straight)]
    @[no_fall]
    switch 1; {
        case 1; { a = 3; }
        case 2; { a = 2; }
        case 3; { a = 0; }
        default { a = 0; }
    }

    @[select(straight)]
    @[no_fall]
    switch 1; {
        case 1; { b = 1; }
        case 2; { b = 2; }
        default { b = 3; }
    }

    dref a = 1;
    dref b = 1;
}

:/ OUTPUT
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 8:15
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 17:15
[WARNING] The 'then' branch is unreachable. Consider refactoring the code.
    at: 17:15
[WARNING] The 'then' branch is unreachable. Consider refactoring the code.
    at: 18:25
[WARNING] The 'then' branch is unreachable. Consider refactoring the code.
    at: 10:25
/: