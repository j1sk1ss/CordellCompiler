: BUG :
: RUN_ASM :

:/ A ptr f64 call result must use an integer register, not XMM0.
The current HIR call-result variable loses pointer depth in its symbol metadata.
Reproduces at -O0 as well as optimized levels. Expected exit code: 42. /:
glob function register_scalar_type() -> f64 { 0.0 }

@[abi] @[inline(never)]
glob function float_pointer_identity(ptr f64 value) -> ptr f64 {
    value
}

start() {
    f64 value = 42.0;
    ptr f64 result = float_pointer_identity(ref value);
    if result != (ref value); exit 1;
    if (dref result) != 42.0; exit 2;
    exit 42;
}

:/ OUTPUT
@exit_code=42
/:
