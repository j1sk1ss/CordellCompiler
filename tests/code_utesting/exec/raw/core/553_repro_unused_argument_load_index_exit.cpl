: BLOCK_TEST :
: RUN_ASM[args="0"|args="1"] :

@[inline(never)]
function pick553(i32 known, i32 value) -> i32 {
    if known != 7; return 1;
    return value;
}

start(i32 argc, ptr ptr i8 argv) {
    i32 value = (argv[1][0] as i32) - 48 + 42;
    exit pick553(7, value) as u8;
}

:/ OUTPUT
@case_index=0
@exit_code=42
---
@case_index=1
@exit_code=43
---
/:
