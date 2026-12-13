start() {
    ptr i32 a = 1;
    if 1; {
        if 2; {
            a = 0;
        }
        else a = 2;
    }
    dref a = 0;
}

:/ OUTPUT
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 3:8
[WARNING] 'if' condition is always 'true'.
    at: 3:8
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 4:12
[WARNING] 'if' condition is always 'true'.
    at: 4:12
/: