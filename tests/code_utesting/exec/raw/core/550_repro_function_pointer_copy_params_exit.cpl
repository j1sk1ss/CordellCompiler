: BLOCK_TEST :
: RUN_ASM :

@[inline(never)]
function value550(i32 value, i32 unused) -> i32 { return value + 1; }

start() {
    i32 direct = value550(6i32, 0i32);
    ptr fn(i32, i32)i32 original = value550;
    ptr fn(i32, i32)i32 copied = original;
    i32 indirect = copied(34i32, 0i32);
    if direct + indirect != 42; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
