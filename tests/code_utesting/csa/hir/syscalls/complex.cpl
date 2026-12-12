: BUG :
function syscall(i64 number, ...) -> i64;
function print(ptr i8 a, i32 len) -> i0 {
    syscall(0x2000004, 1 as i32 as i32, a, len);
}

start() {
    print(0 as ptr i8, 10);
}

:/ OUTPUT
[WARNING] Syscall (write, write bytes from a user buffer to a file descriptor) with number 4 has some wrong typed
          arguments! It can lead to UB, consider to cast them:
    at: 2:13
    trace: 3 argument (cbuf, user buffer) should have the 'ptr i0' type, but the 'ptr i8' is provided! Consider to cast
           it with 'as ptr i0'.
      at: 2:13
    trace: The variable is defined here!
      at: 2:13
[WARNING] Syscall will dereference the 2 argument, but the a can be NULL!
    at: 2:13
[WARNING] Function 'print' has some arguments, which have a wrong type! Consider to use the 'as' operator!
    at: 6:11
    trace: Value '10' has the 'i8' type! Consider the 'as i32' command!
      at: 6:11
/: