: ASM_ARCH=x86_64_nasm_macho :
: RUN_ASM :
#include "core/raw_syscall.inc"
start() {
    arr dst[13, i8];
    arr src[0, i8] = "Hello world!\n";
    
    i32 index = 0;
    while index < 13; {
        dst[index] = src[index];
        index += 1;
    }

    syscall(0x2000004, 1, ref dst, 13);
}

:/ OUTPUT
Hello world!
/: