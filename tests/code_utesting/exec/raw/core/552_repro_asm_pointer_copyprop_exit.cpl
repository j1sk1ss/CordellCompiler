: ASM_ARCH=x86_64_nasm_macho,x86_64_nasm_gnu :
: BLOCK_TEST :
: RUN_ASM :

start() {
    u64 value = 0u64;
    ptr u64 first = ref value;
    ptr u64 result = first;
    asm(result) {
        "push rax",
        "mov rax, %0",
        "mov qword [rax], 42",
        "pop rax"
    }
    if value != 42u64; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
