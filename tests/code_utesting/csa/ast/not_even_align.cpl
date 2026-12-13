@[align(7)] glob i32 a = 1;
start() {
    @[align(1)] i32 b = 1;
    exit 1;
}

:/ OUTPUT
[WARNING] Variable 'b' has an odd alignment ('1' % 2 != 0).
    at: 3:28
3 | i32 b = 1;
  | ^^^^^^^^^
[WARNING] Variable 'a' has an odd alignment ('7' % 2 != 0).
    at: 1:30
1 | glob i32 a = 1;
  | ^^^^^^^^^^^^^^
/: