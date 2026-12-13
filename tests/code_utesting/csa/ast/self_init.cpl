start() {
    i32 a = a;

    i32 b = a + 10 + 100 * 1 + b;
}

:/ OUTPUT
[WARNING] Found self initialization! The variable 'b' has been initialized with a value from itself. It will lead to UB!
          Consider to delete the variable.
    at: 4:9
    trace: The variable is used here
      at: 4:45
4 | i32 b = a + 10 + 100 * 1 + b;
  |                            ^
[WARNING] Found self initialization! The variable 'a' has been initialized with a value from itself. It will lead to UB!
          Consider to delete the variable.
    at: 2:9
    trace: The variable is used here
      at: 2:18
2 | i32 a = a;
  |         ^
[WARNING] The start block does not have an 'exit' statement on all paths.
    at: 1:7
1 | start ()
3 | {
2 |     i32 a = a;
4 |     i32 b = a + 10 + 100 * 1 + b;
3 | }
/: