function foo() -> i0 {
    while 1; {
        break;
    }
}

:/ OUTPUT
[INFO] Consider using a 'loop' statement instead of 'while 1;'. It is more efficient and avoids an extra comparison.
    at: 2:11
2 | while 1;
  |       ^
3 | {
3 |     break ;
3 | }
/: