start() {
    switch 1; {
        case 1; {}
        case 2; {}
        case 3; {}
    }

    @[select(straight)]
    switch 1; {
        case 1; {}
        case 2; {}
    }

    switch 1; {
        case 1; {}
        case 2; {}
        case 3; {}
        case 4; {}
        case 5; {}
        case 6; {}
    }

    @[select(straight)]
    switch 1; {
        case 1; {}
        case 2; {}
        case 3; {}
        case 4; {}
        case 5; {}
        case 6; {}
    }
}

:/ OUTPUT
[WARNING] Switch statement here has a custom annotation. Be aware that it will change code generation and may lower the
          final performance!
    at: 24:12
[WARNING] Switch statement here has a custom annotation. Be aware that it will change code generation and may lower the
          final performance!
    at: 9:12
[WARNING] Start doesn't have the 'exit' keyword on all paths!
    at: 1:7
 1 | start ()
 3 | {
 2 |     switch 1;
 2 |     {
 3 |         case 1;
 3 |         {
 3 |         }
 4 |         case 2;
 4 |         {
 4 |         }
 5 |         case 3;
 5 |         {
 5 |         }
 2 |     }
 9 |     @[select(straight)] switch 1;
 9 |     {
10 |         case 1;
10 |         {
10 |         }
11 |         case 2;
11 |         {
11 |         }
 9 |     }
14 |     switch 1;
14 |     {
15 |         case 1;
15 |         {
15 |         }
16 |         case 2;
16 |         {
16 |         }
17 |         case 3;
17 |         {
17 |         }
18 |         case 4;
18 |         {
18 |         }
19 |         case 5;
19 |         {
19 |         }
20 |         case 6;
20 |         {
20 |         }
14 |     }
24 |     @[select(straight)] switch 1;
24 |     {
25 |         case 1;
25 |         {
25 |         }
26 |         case 2;
26 |         {
26 |         }
27 |         case 3;
27 |         {
27 |         }
28 |         case 4;
28 |         {
28 |         }
29 |         case 5;
29 |         {
29 |         }
30 |         case 6;
30 |         {
30 |         }
24 |     }
 3 | }
/: