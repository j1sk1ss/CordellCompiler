: ASM_ARCH=x86_64_nasm_macho :
: BUG :
: RUN_ASM :
#include "core/raw_syscall.inc"
function itoa(i32 num, ptr i8 buffer, i32 blen) -> i0 {
    if not num; {
        dref buffer = '0';
        return;
    }

    i32 i = 0;
    arr tmp[32, i8];
    while num > 0; {
        tmp[i] = '0' + (num % 10) as i8;
        num /= 10;
        i += 1;
    }

    i32 j = 0;
    while i > 0 && j < blen; {
        buffer[j] = tmp[i - 1];
        j += 1;
        i -= 1;
    }

    buffer[j] = 0;
}

glob arr buffer[32, i8] = { 0 };

start() {
    itoa(123321, ref buffer, sizeof(buffer) as i32);
    syscall(0x2000004, 1, ref buffer, 7);
}

:/ OUTPUT
123321{X}
/: