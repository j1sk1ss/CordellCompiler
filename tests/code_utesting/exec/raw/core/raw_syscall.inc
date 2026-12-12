#ifndef RAW_CORE_SYSCALL_INC_
#define RAW_CORE_SYSCALL_INC_ 0

:/ Test-local syscall bridge. Do not depend on cpllib from tests. /:

#ifdef CCPL_GNU64
    #define CPL_SYSCALL_INTERNAL_X86_64 1
#endif

#ifdef CCPL_MACHO64
    #define CPL_SYSCALL_INTERNAL_X86_64 1
#endif

#ifdef CCPL_GNUI386
    #define CPL_SYSCALL_INTERNAL_I386 1
#endif

#ifdef CPL_SYSCALL_INTERNAL_X86_64
:/ x86-64 (Linux and macOS): rax = number, rdi, rsi, rdx, r10, r8, r9 = arguments.
   The kernel clobbers rcx and r11, so the wrapper saves them explicitly.

   The assembly below first spills every touched register and every argument to the
   stack. Arguments are then popped into the system-call registers in the required
   order, which avoids the usual "parallel move" conflicts between source and target
   registers. The result is written to the compiler-allocated result operand only
   after the saved registers are restored.

   Params:
    - `number` - System-call number (the mandatory argument).
    - `...` - Up to six system-call arguments.

   Returns the raw value left in rax by the kernel:[i64]
/:
@[inline(never)]
function syscall(i64 number, ...) -> i64 {
    @[poparg] i64 arg1;
    @[poparg] i64 arg2;
    @[poparg] i64 arg3;
    @[poparg] i64 arg4;
    @[poparg] i64 arg5;
    @[poparg] i64 arg6;

    i64 result = 0;
    asm(number, arg1, arg2, arg3, arg4, arg5, arg6, result) {
        "push rcx",
        "push r11",
        "push rdi",
        "push rsi",
        "push rdx",
        "push r10",
        "push r8",
        "push r9",
        "push %0",
        "push %1",
        "push %2",
        "push %3",
        "push %4",
        "push %5",
        "push %6",
        "pop r9",
        "pop r8",
        "pop r10",
        "pop rdx",
        "pop rsi",
        "pop rdi",
        "pop rax",
        "syscall",
        "pop r9",
        "pop r8",
        "pop r10",
        "pop rdx",
        "pop rsi",
        "pop rdi",
        "pop r11",
        "pop rcx",
        "mov %7, rax"
    }

    return result;
}
#endif

#ifdef CPL_SYSCALL_INTERNAL_I386
:/ i386 (Linux and macOS): eax = number, ebx, ecx, edx, esi, edi, ebp = arguments.
   ebp is used as both the frame pointer and the sixth argument register, so the
   original ebp is parked on the stack for the duration of the system call.

   The assembly below first spills every touched register and every argument to the
   stack. Arguments are then popped into the system-call registers in the required
   order, which avoids the usual "parallel move" conflicts between source and target
   registers. The result is written to the compiler-allocated result operand only
   after the saved registers are restored.

   Params:
    - `number` - System-call number (the mandatory argument).
    - `...` - Up to six system-call arguments.

   Returns the raw value left in eax by the kernel:[i64]
/:
@[inline(never)]
function syscall(i64 number, ...) -> i64 {
    @[poparg] i64 arg1;
    @[poparg] i64 arg2;
    @[poparg] i64 arg3;
    @[poparg] i64 arg4;
    @[poparg] i64 arg5;
    @[poparg] i64 arg6;

    i64 result = 0;
    asm(number, arg1, arg2, arg3, arg4, arg5, arg6, result) {
        "push ebx",
        "push ecx",
        "push edx",
        "push esi",
        "push edi",
        "push ebp",
        "push %0",
        "push %1",
        "push %2",
        "push %3",
        "push %4",
        "push %5",
        "push %6",
        "pop ebp",
        "pop edi",
        "pop esi",
        "pop edx",
        "pop ecx",
        "pop ebx",
        "pop eax",
        "int 0x80",
        "pop ebp",
        "pop edi",
        "pop esi",
        "pop edx",
        "pop ecx",
        "pop ebx",
        "mov %7, eax"
    }

    return result;
}
#endif

#ifdef CPL_SYSCALL_INTERNAL_X86_64
    #undef CPL_SYSCALL_INTERNAL_X86_64
#endif

#ifdef CPL_SYSCALL_INTERNAL_I386
    #undef CPL_SYSCALL_INTERNAL_I386
#endif

#ifdef CCPL_MACHO64
    #define RAW_SYS_WRITE 0x2000004
#endif

#ifdef CCPL_GNU64
    #define RAW_SYS_WRITE 1
#endif

#ifdef CCPL_GNUI386
    #define RAW_SYS_WRITE 4
#endif

#endif
