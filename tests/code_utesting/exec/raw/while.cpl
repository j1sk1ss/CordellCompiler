: ASM_ARCH=x86_64_nasm_macho :
: RUN_ASM[args="","",""|args=""|args="","","",""] :
#include "core/raw_syscall.inc"
start(i32 argc) {
    while argc; {
        syscall(0x2000004, 1, ref "Iteration!\n", 11);
        argc -= 1;
    }
}

:/ OUTPUT
@case_index=0
Iteration!
Iteration!
Iteration!
Iteration!
---
@case_index=1
Iteration!
Iteration!
---
@case_index=2
Iteration!
Iteration!
Iteration!
Iteration!
Iteration!
---
/: