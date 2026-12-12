: ASM_ARCH=x86_64_nasm_macho :
: RUN_ASM :
#include "../raw/core/raw_syscall.inc"
function strlen(ptr i8 s) -> i32 {
    i32 l = 0;
    while dref s; {
        l += 1;
        s += 1;
    }

    return l;
}

start(i32 argc, ptr ptr i8 argv) {
    arr msg[0, i8] = "Hello, World!\n";
    syscall(0x2000004, 1, ref msg, strlen(ref msg));
}

:/ OUTPUT
@measure_time
@measure_lines
@repeat=5
Hello, World!
/: