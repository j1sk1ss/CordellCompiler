: BLOCK_TEST :
: RUN_ASM :

:/
The result of a float comparison is an 8-bit value in the optimized pipeline.
At -O2/-O3 the peephole pass turns `cmp eax, 0` into `test eax, eax` and
removes the widening moves (`movsx`/`movzx`) that materialize the byte value
into a 32-bit register. `or al, dl` defines only AL, so the upper bits of EAX
are stale and the branch reads garbage. Expected exit code: 42.
Reproduces with `--constant` + `--peephole`; `-O0` and `-O1` pass.
/:

start() {
    f64 a = 6.0;
    f64 b = 2.0;
    if ((a + b != 8.0) as i32) != 0; { exit 1; }
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
