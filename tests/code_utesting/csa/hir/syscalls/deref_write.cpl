function syscall(i64 number, ...) -> i64;
start() {
    syscall(0x2000004, 1 as i32, 0 as ptr i0, 12);
    exit 0;
}

:/ OUTPUT
[ERROR] Syscall will dereference the 2 argument, but the tmp is NULL!
    at: 2:13
/: