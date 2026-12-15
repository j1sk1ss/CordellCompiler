function foo() -> i32;
function bar() -> i0;
start() {
    i32 a = bar(); :/ CSA: emmited hir.noret_assign /: :/ CSA: emmited hir.illegal_store /:
    foo(); :/ CSA: emmited hir.unused_rtype /:
    ptr i32 b = ref (10 + 10); :/ CSA: emmited hir.ref_to_expression /:
}
