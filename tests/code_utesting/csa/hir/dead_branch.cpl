: BUG :
@[entry]
function foo(i32 a) {
    if a > 10 && a <= 20; {
        return 1;
    }

    if a == 15; {
        return 10;
    }

    return 20;
}

:/ OUTPUT
[WARNING] The 'then' branch is unreachable. Consider refactoring the code.
    at: 7:8
/: