function foo() -> i32;
function bar() -> i0;
start() {
    i32 a = bar(); :/ CSA: emitted hir.noret_assign /: :/ CSA: emitted hir.illegal_store /:
    foo(); :/ CSA: emitted hir.unused_rtype /:
    ptr i32 b = ref (10 + 10); :/ CSA: emitted hir.ref_to_expression /:
}
