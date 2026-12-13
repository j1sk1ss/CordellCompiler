{
    start(i64 argc, ptr u64 argv) {
        if 1; {
            i32 a = 1;
            a -= 100;
            if 1; {
                exit 1;
            }
            exit 0;
        }
        else {
            i32 a = 1;
            a -= 100;
            if 1; {
                exit 1;
            }
            exit 0;
        }
        exit 0;
    }
}

:/ OUTPUT
[WARNING] Non-idiomatic exit operation found. You can use 'exit' without any exit code.
    at: 9:18
9 | exit 0;
  |      ^
[WARNING] Non-idiomatic exit operation found. You can use 'exit' without any exit code.
    at: 17:18
17 | exit 0;
   |      ^
[WARNING] Non-idiomatic exit operation found. You can use 'exit' without any exit code.
    at: 19:14
19 | exit 0;
   |      ^
[WARNING] Possible branch duplication! Consider to refactor the logic and delete the copied branch.
    at: 4:17
    trace: The similar branch is here
      at: 12:17
 3 | if 1;
 4 | {
   | ^
 4 |     i32 a = 1;
   | ^^^^^^^^^^^^^^
 5 |     a -= 100;
   | ^^^^^^^^^^^^^
 6 |     if 1;
   | ^^^^^^^^^
 7 |     {
   | ^^^^^
 7 |         exit 1;
   | ^^^^^^^^^^^^^^^
 7 |     }
   | ^^^^^
 9 |     exit 0;
   | ^^^^^^^^^^^
 4 | }
   | ^
12 | else {
   | ^    ^
12 |     i32 a = 1;
   | ^^^^^^^^^^^^^^
13 |     a -= 100;
   | ^^^^^^^^^^^^^
14 |     if 1;
   | ^^^^^^^^^
15 |     {
   | ^^^^^
15 |         exit 1;
   | ^^^^^^^^^^^^^^^
15 |     }
   | ^^^^^
17 |     exit 0;
   | ^^^^^^^^^^^
12 | }
   | ^
   | ^
/: