: BLOCK_TEST :
: RUN_ASM :

@[inline(never)]
function value551(i32 value, i32 unused) -> i32 { return value + 1; }

@[inline(never)]
function invoke551(ptr fn(i32, i32)i32 callback) -> i32 {
    return callback(34i32, 0i32);
}

start() {
    i32 direct = value551(6i32, 0i32);
    i32 indirect = invoke551(value551);
    if direct + indirect != 42; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
