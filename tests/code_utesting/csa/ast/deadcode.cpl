{
    function foo() -> i0 {
        i32 a = 0;
        a += 1;
        if 1; {
            return;
        }
        return;
        return;
    }

    start(i64 argc, ptr u64 argv) {
        i32 a = 0;
        exit 0;
        exit a;
    }
}

:/ OUTPUT
[WARNING] 'Dead Code' after the termination statement!
    at: 8:16
3 | {
3 |     i32 a = 0;
4 |     a += 1;
5 |     if 1;
6 |     {
6 |         return ;
6 |     }
8 |     return ;
9 |     return ;
  |     ^^^^^^^
3 | }
[WARNING] Non-idiomatic exit operation found. You can use 'exit' without any exit code.
    at: 15:14
15 | exit a;
   |      ^
[WARNING] Non-idiomatic exit operation found. You can use 'exit' without any exit code.
    at: 14:14
14 | exit 0;
   |      ^
[WARNING] 'Dead Code' after the termination statement!
    at: 14:14
13 | {
13 |     i32 a = 0;
14 |     exit 0;
15 |     exit a;
   |     ^^^^^^
13 | }
/: