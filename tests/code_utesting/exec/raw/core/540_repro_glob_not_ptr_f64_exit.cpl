: ASM_ARCH=x86_64_nasm_gnu :
: RUN_ASM :

:/
Reduced from the matrix library: `glob function` with `if not` over a `ptr f64`
parameter fails in the x86_64 GNU NASM backend with
"invalid combination of opcode and operands". The same logic works for
`ptr i8`, `ptr u64`, non-glob functions and `if p;` (positive form).
Expected: the program builds and exits 42.
/:
glob function pick_f64(ptr f64 p) -> i32 {
    if not p; return 1i32;
    return 2i32;
}

start() {
    f64 cell = 2.5;
    i32 hit = pick_f64(ref cell);
    i32 miss = pick_f64(0 as ptr f64);
    if hit != 2i32; { exit 1; }
    if miss != 1i32; { exit 2; }
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
