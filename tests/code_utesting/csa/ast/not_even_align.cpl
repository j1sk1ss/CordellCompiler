@[align(7)] glob i32 a = 1;
start() {
    @[align(1)] i32 b = 1;
    exit 1;
}

:/ OUTPUT
[WARNING] The 'b' variable has align that isn't even! '1' % 2 != 0.
    at: 3:28
3 | i32 b = 1;
  | ^^^^^^^^^
[WARNING] The 'a' variable has align that isn't even! '7' % 2 != 0.
    at: 1:30
1 | glob i32 a = 1;
  | ^^^^^^^^^^^^^^
/: