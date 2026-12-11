: RUN_ASM :

:/ A reference to an empty string must be a valid zero-length byte string.
The local strlen verifies that the pointer is terminated and returns zero. /:

function strlen(ptr i8 value) -> u64 {
    u64 length = 0u64;
    while dref value; {
        length += 1u64;
        value += 1;
    }
    return length;
}

start() {
    u64 length = strlen(ref "");
    if length != 0u64; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
