@[entry]
function foo() {
    i32 a = 1;
    if 1; {
        a = 0;
    }
    ptr i32 b = (ref a) as ptr i32;
    exit dref b;
}

:/ OUTPUT
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 4:8
[WARNING] 'if' condition is always 'true'.
    at: 4:8
/: