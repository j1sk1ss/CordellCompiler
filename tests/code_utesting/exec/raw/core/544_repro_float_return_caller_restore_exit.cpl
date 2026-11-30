: BLOCK_TEST :
: RUN_ASM :

:/ A floating return capture must not change the order of caller-save pops.
The live pointer to the object must survive get(9, 9).
Reproduces the cleanup crash in matrix::out_of_range_access. /:
container sample {
    u64 rows;
    u64 cols;

    @[self] @[abi]
    glob function get(ptr sample self, u64 r, u64 c) -> f64 {
        if r >= self.rows; return 0.0;
        if c >= self.cols; return 0.0;
        1.0
    }
}

start() {
    sample item;
    item.rows = 2u64;
    item.cols = 3u64;
    ptr sample p = ref item;
    f64 value = p.get(9u64, 9u64);
    if p != (ref item); exit 1;
    if value != 0.0; exit 2;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
