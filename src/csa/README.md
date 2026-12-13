# Cordell Static Analysis

This folder contains CSA (Cordell Static Analyzator) files. Main idea of the `CSA` is detecting all possible errors in a `.cpl` file with `AST`, `HIR` and `z3` usage. 

# Literature

- *Semantic with Application. An appetizer.*
- *Svace static analyzator development experience.*
- *Z3* [[1]](https://www.microsoft.com/en-us/research/project/z3-3/) 
- *Z3: an efficient SMT solver* [[2]](https://www.researchgate.net/publication/225142568_Z3_an_efficient_SMT_solver)

# Navigation

- `ast/` - AST walker, checker files and shared helpers.
- `hir/` - HIR/CFG walker, checker files and shared helpers.
- `misc/` - diagnostics, traces and source restore.
- `csa.c` - checker registry and `SEM_perform_*` entry points.

# Architecture

CSA is built from one-checker-per-file components. Each AST checker file defines
a single static `ast_visitor_t` and exposes `ASTVIS_<NAME>_get_visitor()`. Each
HIR checker file defines a single static `hir_visitor_t` and exposes
`HIRVIS_<NAME>_get_visitor()`. The group header `visitors/checkers.h` declares
all getters for the IR.

The walker owns all traversal state (AST flags, HIR current position, PHI
definitions, DAG, Z3 and the symtable) and passes a single `ast_walker_t*` /
`hir_walker_t*` context to every checker. Checkers are attached through
`ASTWLK_attach_visitor()` / `HIRWLK_attach_visitor()` and filtered by attention
level. Shared analysis helpers live in `visitors/helpers.c`; common macros and
the location formatter live in `visitors/common.h`.

A visitor descriptor contains:
- `name` - stable identifier for logs and future per-check configuration;
- `trg` - bitmask of AST node or HIR instruction types;
- `level` - `attention_level_t`, filtered by the walker;
- `perform` - the checker;
- `data` - optional constants for a parameterized checker.

# How to add a new AST checker?

Create one checker file:

```c
// src/csa/ast/visitors/foo.c
#include <csa/ast/visitors/checkers.h>

static int _check_call(ast_node_t* nd, ast_walker_t* ctx) {
    AST_VISITOR_ARGS_USE;
    return 1; // 1 - the node is correct, 0 - the checker fires.
}

static ast_visitor_t _visitor = {
    .name    = "ast.foo",
    .trg     = CALL_NODE,
    .level   = ATTENTION_MEDIUM_LEVEL,
    .perform = _check_call,
};

ast_visitor_t* ASTVIS_FOO_get_visitor() {
    return &_visitor;
}
```

Add the getter to `include/csa/ast/visitors/checkers.h`:

```c
ast_visitor_t* ASTVIS_FOO_get_visitor();
```

Add the getter call to the `visitors[]` array in `SEM_perform_ast_check`:

```c
ast_visitor_t* visitors[] = {
    ...
    ASTVIS_FOO_get_visitor(),
};
```

# How to add a new HIR checker?

The same as it can be performed in the AST part:

```c
// src/csa/hir/visitors/foo.c
#include <csa/hir/visitors/checkers.h>

static int _check_call(hir_block_t* b, cfg_block_t* bb, hir_walker_t* ctx) {
    HIR_VISITOR_ARGS_USE;
    return 1;
}

static hir_visitor_t _visitor = {
    .name    = "hir.foo",
    .trg     = CALL_INST | RET_CALL_INST,
    .level   = ATTENTION_HIGH_LEVEL,
    .perform = _check_call,
};

hir_visitor_t* HIRVIS_FOO_get_visitor() {
    return &_visitor;
}
```

Add `hir_visitor_t* HIRVIS_FOO_get_visitor();` to
`include/csa/hir/visitors/checkers.h` and `HIRVIS_FOO_get_visitor()` to the
`visitors[]` array in `SEM_perform_hir_check`.

# Z3 SMT Solver

CSA involves Z3 as SMT solver to prove the next list of questions:
- Is a program correct?
- Can program cause a Dereference of Null error?
- Is this code reachable? 

It works through the native Z3 C API in the `z3_wrapper` module. </br>
P.S.: *This is a pure experiment and can't be considered as a solid research. I'm just trying to obtain some experience with SMT solvers.*
