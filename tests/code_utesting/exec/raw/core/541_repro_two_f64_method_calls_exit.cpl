: ASM_ARCH=x86_64_nasm_gnu :
: RUN_ASM :

:/
Reduced from the matrix library: two consecutive calls of a container method
that returns f64, with both results used afterwards. The caller saving pass
inserted its pushes in the middle of the multi-argument argload sequence and
its pops before the argument-register restoration, so every pop stole its
neighbor's stack slot and live values (for example the second call's index
argument) were scrambled. Observed as a wrong second result on x86_64 GNU
NASM. Expected: both values are read correctly and the program exits 0.
/:
container cell {
    f64 v;

    @[self]
    glob function get(ptr cell self, u64 i) -> f64;
}

glob function cell::get(ptr cell self, u64 i) -> f64 {
    self.v + (i as f64)
}

start() {
    cell c;
    c.v = 10.0;
    u64 zero = 0u64;
    u64 one = 1u64;
    ptr cell p = ref c;
    f64 a = p.get(zero);
    f64 b = p.get(one);
    if a != 10.0; { exit 1; }
    if b != 11.0; { exit 2; }
    exit 0;
}

:/ OUTPUT
@exit_code=0
/:
