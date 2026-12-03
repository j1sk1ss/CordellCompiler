: BUG :
: RUN_ASM :

:/ At -O2/-O3 an unused test's direct call specializes an exported function.
Calls through a function pointer must still accept other argument values.
This is the same propagation that replaces matrix::get's row with 9. /:
@[abi] @[inline(never)]
glob function exported_index(ptr u64 data, u64 index, u64 unused) -> u64 {
    if index >= 2u64; return 0u64;
    data[index]
}

@[test] @[abi]
function unused_constant_call() -> i0 {
    arr data[2, u64] = {0u64, 42u64};
    exported_index(ref data[0], 9u64, 0u64);
}

start() {
    arr data[2, u64] = {0u64, 42u64};
    ptr i0 reader = exported_index;
    u64 result = reader(ref data[0], 1u64, 0u64);
    if result != 42u64; exit 1;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
