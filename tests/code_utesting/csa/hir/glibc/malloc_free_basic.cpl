extern function free(ptr i0 p) -> i0;
extern function malloc(i64 size) -> ptr i0;
start() {
    ptr i0 p = malloc(0);
    free(p);
    ptr i0 null = 0 as ptr i0;
    free(null);
}

:/ OUTPUT
[WARNING] Function 'malloc' has arguments of the wrong type. Consider using the 'as' operator.
    at: 4:13
    trace: Value '0' has type 'i8'. Consider using 'as i64'.
      at: 4:13
[WARNING] The 'malloc' function expects non-zero argument 'size', but the provided value is 0!
    at: 4:13
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 5:14
[WARNING] Possible The 'free' function expects non-NULL argument 'ptr', but the provided value is NULL! (variable 'p' is
          NULL)
    at: 5:14
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 7:17
[WARNING] The 'free' function expects non-NULL argument 'ptr', but the provided value is NULL! (variable 'null' is NULL)
    at: 7:17
/: