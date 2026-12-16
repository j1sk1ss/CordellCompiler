start() {
    arr something[10, i8];
    i8 a = something[11]; :/ CSA: emitted hir.bad_buffer_move /: :/ CSA: not_emitted hir.null.gdref /:
    i8 b = (ref something) + 11; :/ CSA: emitted hir.bad_buffer_move /:
    ptr i8 head = (ref something) + 12; :/ CSA: emitted hir.bad_buffer_move /:
    exit a + b + head; :/ CSA: not_emitted ast.non_idiomatic_exit /:
}
