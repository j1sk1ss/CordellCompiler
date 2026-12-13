@[section(".bss")]
glob arr _buffer[10, i8];

start(i32 argc, ptr ptr i8 argv) {
    i8 value = _buffer[argc];
    ptr i8 head = ref _buffer;
    head += argc;

    if argc < 0 || argc > 10; exit 0;
    head += argc;
}

:/ OUTPUT
[ERROR] Possible buffer overflow: buffer '_buffer' is moved by Value, which may be outside [0, 10).
    at: 5:8
    trace: Variable 'no-name' is declared here.
      at: 5:8
[WARNING] Possible NULL dereference. (variable 'Value' is NULL)
    at: 5:8
[ERROR] Possible buffer overflow: buffer '_buffer' is moved by Value, which may be outside [0, 10).
    at: 7:14
    trace: Variable 'no-name' is declared here.
      at: 7:14
/: