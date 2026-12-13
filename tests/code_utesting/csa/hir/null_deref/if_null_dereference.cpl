start() {
    ptr i32 a = 1;
    ptr i32 b = 1;
    if 1; {
        a = 0;
        return dref a;
    }

    return 0;
}

:/ OUTPUT
[WARNING] The 'else' branch is unreachable. Consider refactoring the code.
    at: 4:8
[WARNING] 'if' condition is always 'true'.
    at: 4:8
[WARNING] NULL dereference. (variable 'a' is NULL)
    at: 6:16
/: