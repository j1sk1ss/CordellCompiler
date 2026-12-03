: ASM_ARCH=x86_64_nasm_macho,x86_64_nasm_gnu :
: BUG :
: RUN_ASM :

:/ At -O2/-O3 function return folding treats an ASM-modified local as its
initial value, although the generated function loads the actual memory value.
The current result is 1 instead of the expected 42. /:
@[inline(never)]
function asm_modified_local() -> bool {
    u64 supported = 0u64;
    ptr u64 result = ref supported;
    asm(result) {
        "push rax",
        "mov rax, %0",
        "mov qword [rax], 1",
        "pop rax"
    }
    supported != 0u64
}

start() {
    if asm_modified_local(); exit 42;
    exit 1;
}

:/ OUTPUT
@exit_code=42
/:
