{
    function foo() -> i0 {
        i32 a = 0;
        a += 1;
        if 1; {
            return;
        }
        return; :/ CSA: emmited ast.deadcode /:
        return;
    }

    start(i64 argc, ptr u64 argv) {
        i32 a = 0;
        exit 0; :/ CSA: emmited ast.non_idiomatic_exit /: :/ CSA: emmited ast.deadcode /:
        exit a; :/ CSA: emmited ast.non_idiomatic_exit /:
    }
}
