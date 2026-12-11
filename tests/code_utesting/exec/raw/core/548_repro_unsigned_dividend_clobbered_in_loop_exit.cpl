: RUN_ASM :

:/ Unsigned division in the loop must not clobber the quotient while zeroing
the high dividend register. At 75 percent load, capacity 16 must grow to 32. /:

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
