function syscall(i64 number, ...) -> i64;
start() {
    syscall(0x2000004, 1, 1, 12);
    syscall(0x2000004, 1 as i32, 1 as ptr i0, 12);
}

:/ OUTPUT
[WARNING] Syscall (write, write bytes from a user buffer to a file descriptor) with number 4 has some wrong typed
          arguments! It can lead to UB, consider to cast them:
    at: 2:13
    trace: 2 argument (fd, file descriptor) should have the 'i32' type, but the 'i8' is provided! Consider to cast it
           with 'as i32'.
      at: 2:13
    trace: 3 argument (cbuf, user buffer) should have the 'ptr i0' type, but the 'i8' is provided! Consider to cast it
           with 'as ptr i0'.
      at: 2:13
/: