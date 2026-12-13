: BUG :
function free(@[not_null] ptr i0 p) -> i0;

start() {
    i32 a;
    ptr i32 buffer = ref a;

    ptr i32 empty_buffer = 0;

    free(buffer);
    free(empty_buffer);

    if a == 1; empty_buffer = buffer;

    free(buffer);
    free(empty_buffer);
}

:/ OUTPUT
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 9:19
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 10:25
[WARNING] not_null violation in call to 'free': argument #1 ('p') can be NULL. (variable 'empty_buffer' is NULL)
    at: 10:25
[WARNING] The 'free' function expects non-NULL argument 'ptr', but the provided value is NULL! (variable 'empty_buffer'
          is NULL)
    at: 10:25
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 14:19
[WARNING] Function 'free' does not return a value, but its result is used. Consider changing the return type.
    at: 15:25
[WARNING] not_null violation in call to 'free': argument #1 ('p') can be NULL. (variable 'empty_buffer' is NULL)
    at: 15:25
[WARNING] The 'free' function expects non-NULL argument 'ptr', but the provided value is NULL! (variable 'empty_buffer'
          is NULL)
    at: 15:25
/: