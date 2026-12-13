function foo(i8 a) -> i0;
start() {
    foo(0xFFFF);
    i8 a = 0;
    foo(ref a);
    exit 1;
}

:/ OUTPUT
[WARNING] Illegal argument: cannot assign 'a' to 'i8' (bitness 'max').
    at: 5:18
5 | foo(ref a);
  |     ^^^^^
[WARNING] Illegal argument: cannot assign '65535' (bitness 'max/4') to 'i8' (bitness 'max/8').
    at: 3:18
3 | foo(65535);
  |     ^^^^^
/: