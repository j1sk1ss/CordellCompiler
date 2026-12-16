start() { :/ CSA: emitted ast.no_exit /:
    switch 1; {
        case 1; {}
        case 2; {}
        case 3; {}
    }

    @[select(straight)]
    switch 1; { :/ CSA: emitted ast.inefficient_switch /:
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
    switch 1; { :/ CSA: emitted ast.inefficient_switch /:
        case 1; {}
        case 2; {}
        case 3; {}
        case 4; {}
        case 5; {}
        case 6; {}
    }
}
