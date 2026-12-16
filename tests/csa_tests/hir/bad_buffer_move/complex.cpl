@[section(".bss")]
glob arr _buffer[10, i8];

start(i32 argc, ptr ptr i8 argv) {
    i8 value = _buffer[argc]; :/ CSA: emitted hir.bad_buffer_move /: :/ CSA: not_emitted hir.null.gdref /:
    ptr i8 head = ref _buffer;
    head += argc; :/ CSA: emitted hir.bad_buffer_move /:

    if argc < 0 || argc > 10; exit 0;
    head += argc;
}
