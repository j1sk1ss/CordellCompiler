function foo() -> i0 {
    while 1; {
        break;
    }
}

:/ OUTPUT
[INFO] Consider to use a 'loop' statement instead of the 'while 1;'! It is more efficient and won't create additional
       compare
    at: 2:11
2 | while 1;
  |       ^
3 | {
3 |     break ;
3 | }
/: