{
    function foo() -> i0 {
        i32 a = 0;
        a += 1;
        if 1; {
            return;
        }
        return; :/ CSA: emitted ast.deadcode /:
        return;
    }

    start(i64 argc, ptr u64 argv) {
        i32 a = 0;
        exit 0; :/ CSA: emitted ast.non_idiomatic_exit /: :/ CSA: emitted ast.deadcode /:
        exit a; :/ CSA: not_emitted ast.non_idiomatic_exit /:
    }
}
