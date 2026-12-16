{
    start(i64 argc, ptr u64 argv) {
        if 1; {
            i32 a = 1; :/ CSA: emitted ast.duplicated_branches /:
            a -= 100;
            if 1; {
                exit 1;
            }
            exit 0; :/ CSA: emitted ast.non_idiomatic_exit /:
        }
        else {
            i32 a = 1;
            a -= 100;
            if 1; {
                exit 1;
            }
            exit 0; :/ CSA: emitted ast.non_idiomatic_exit /:
        }
        exit 0; :/ CSA: emitted ast.non_idiomatic_exit /:
    }
}
