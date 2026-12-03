: ASM_ARCH=x86_64_nasm_macho,x86_64_nasm_gnu :
: BLOCK_TEST :
: RUN_ASM :

:/ Inlining this FNV-1a loop changes its result. The same source exits 42 at
-O0 and 1 at -O1/-O2. Disabling inlining restores the expected -O1 result.
The vector is the standard 64-bit FNV-1a hash of hello. /:

function hash_bytes(ptr u8 key, u64 count) -> u64 {
    u64 hash = 14695981039346656037u64;
    u64 i = 0u64;
    while i < count; {
        hash = hash ^ (key[i] as u64);
        hash = hash * 1099511628211u64;
        i += 1u64;
    }
    hash
}
glob function hash_string(ptr i8 key) -> u64 {
    hash_bytes(key as ptr u8, 5u64)
}
start() {
    u64 result = hash_string(ref "hello");
    if result != 0xa430d84680aabd0bu64; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
