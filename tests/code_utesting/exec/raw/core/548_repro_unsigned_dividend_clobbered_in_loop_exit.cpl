: BUG :
: RUN_ASM :

:/ Unsigned division in the loop can overwrite RAX while zeroing the high
dividend register. The quotient becomes zero, so capacity 16 is incorrectly
considered sufficient for 13 entries at a 75 percent load limit.
Reproduces at -O0, -O1 and -O2; expected capacity is 32. /:

@[inline(never)]
glob function next_capacity(u64 initial, u64 requested) -> u64 {
    u64 target = initial;
    if not target; target = 16u64;
    while requested > target - target / 4u64; {
        target *= 2u64;
    }
    target
}
start() {
    u64 result = next_capacity(16u64, 13u64);
    if result != 32u64; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
