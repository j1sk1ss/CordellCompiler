# Integration tests
For a testing purpose, CordellCompiler has a special `tester.c` file with the usage of the entire compilation pipline. The main feature here, is that the pipeline is separated with `#ifdef` keywords. These sections can be either `included` or `excluded` from the compilation by special flags, that are placed in the `misc/paths.js`. Mentioned file is used in the `integrated_testing.py` script, where the `--module` keyword determines wich section is active in a run. List of possible modules:
- `preproc` - Pre-processor testing.
- `prep` - Preparation (Tokenization + Markup) testing.
- `ast` - AST build testing.
- `sem` - AST semantic testing. 
- `hir` - HIR build testing.
- `hir_ssa` - SSA form generator testing.
- `hir_dag` - DAG generator testing.
- `hir_constfold` - Constant fold analysis part testing.
- `lir` - LIR build testing.
- `lir_constfold` - Constant fold usage testing.
- `lir_selector` - Instruction selection testing.
- `lir_instplan` - Instraction planning / scheduling testing.
- `lir_regalloc` - Register allocation and memory allocation testing.
- `lir_peephole` - Peephole optimization testing.
- `asm` - ASM code generator testing.
- `asm_constfold` - ASM code constant forlding testing.

For simple testing, just invoke the tesing script with the next command:
```bash
python3 integrated_testing.py --run --module <name> --debugger <lldb/gdb> --test-code <path> --extra-flags <flag>
```

Flags are:
- `--run` - Build & Run the final executable.
- `--module` - Module name.
- `--debugger` - Enable the debugger (P.S. works only with the `--run` flag).
- `--test-code` - Specify the test code.
- `--extra-flags` - Additional compilation flags such as defines or optimizations.

The basic test of the asm code generation, without additional complex optimizations, can be invoked with the next querry:
```bash
python3 integrated_testing.py --run --module asm
```

According to the existence of a custom memory manager in this project, we have an ability to track meamleaks in a convenient way. For the memleak debbuging, just use the next sequence of commands:
```bash
python3 integrated_testing.py --run --module hir_dag --test-code dummy_data/test2.cpl --extra-flags DMEM_OPERATION_LOGS
python3 leaks.py --log-path <path_to_log>
```

# Module testing
Additionally, the Compiler has a unit tester. To use it, input the next querry:
```bash
python3 test_compiler_in_general.py --path <path>
```
Here:
- `--path` - Path to the unit test folder.

## Unit test folder
Unit test folder is a folder that contains two special files:
- `base.c` - Implementation of the test script that returns the expected result.
- `dependencies.json` - Dependencies file with all used modules of the compiler.

For instance, check the `code_utesting/ast/` folder.

## How to create a new test?
When you add a new directory with all essential files (see the section above), you need to create a bunch of `.cpl` files. These files must include the `OUTPUT` section, like in the example below:
```cpl
start() {
    i32 a = 0;
}

:/ OUTPUT
/:
``` 

In this `OUTPUT` section you should past the expected output from the compiler. For instance, here is the test of AST generation:
```cpl
{
    start(i64 argc, ptr u64 argv) {
    }
}

:/ OUTPUT
{ scope, id=1 }
   [start] (START_TOKEN, v_id=0, s_id=0)
      [i64] (I64_TYPE_TOKEN, v_id=-1, s_id=0)
         [argc] (I64_VARIABLE_TOKEN, v_id=0, s_id=1)
      [u64] (U64_TYPE_TOKEN, ptr, v_id=-1, s_id=0)
         [argv] (U64_VARIABLE_TOKEN, ptr, v_id=1, s_id=1)
      { scope, id=2 }
/:
```

At the file start several flags can be placed:
- `: TEST_DEBUG :` - This flag will launch execution with `gdb/lldb` debug tools directly with this code snippet.
- `: BLOCK_TEST :` - If this flag is placed in a test that fails, it will fail the entire testing.
- `: BUG :` - This flag will ignore test failing (even if there is the 'BLOCK_TEST' flag).
- `: LEAK_TRACE :` - This flag enables the memory logging in the compiler, then uses these logs in leak tool to find the source. 
- `: RUN_ASM :` - Build with the 'nasm' what the compiler has produced and compare the outputs.
    - `: RUN_ASM[args=""|...] :` - `args` keyword says the tester to use an argument with execution.

Also the 'OUTPUT' section has several special formattings that allow us prepare the output log verification. We need this given the compier parts, that print differently regarding the memory region of a compiler instance (for example print of a set or a map, etc. is changing over time). To tell the test framework that sometimes we can 'lower' our 'expectations' from the output log, we can use:
- `{X}` - Accept any string here:
```
lb{X}
mov rax, 10
```

- `{content}` - This line can be placed anywhere in the output:
```
{id 1: variable b}
id 2: variable a
{id 19: variable c}
```

- `<<content>>` - This line must containt these chars (without spaces):
```
{id: 0, owners: <<5 6 7 8 9 11>>}
{id: 8, owners: <<6 7 9 11>>}
```

- `@exit_code=X` - This command compares the exit code. Works with the `: RUN_ASM :`.
- `@case_index=X` - The link to a argument set from the asm's `RUN_ASM[args=""|...]`

The usage of these commands is below:
```cpl
start() {
    i32 a;
    ptr i32 b = ref a;
    ptr ptr i32 c = ref b;
    i32 d = a;
    i32 f = c;
}

:/ OUTPUT
{id: 0, owners: <<7 9 8 5 6 11>>}
{id: 8, owners: <<7 9 6 11>>}
/:
```

And also a runtime test is here:
```cpl
: BLOCK_TEST :
: RUN_ASM[args="apple"|args="banana"] :
function putc(i8 c) -> i0 {
    syscall(0x2000004, 1, ref c, 1);
}

@[entry("_main")]
function main(i32 argc, ptr ptr i8 argv) -> i0 {
    putc(argv[1][0]);
    exit 0;
}

:/ OUTPUT
@case_index=0
a
---
@case_index=1
b
---
/:
```

It says, that we checks if the compiler returns two lines. Then we check if both lines are presented and have the correct content.

# STD lib testing
To make sure, that the std library works properly, the project has the `std_testing.py` script. It works the same as the `test_compiler_in_general.py`.

`std_utesting` also includes direct tests of compiler graph algorithms:
- `cfg/`: exact dominator sets, immediate dominators, dominance frontiers and tree links; CFG traversal, cycle handling, skip/stop and branch-local state.
- `ltree/`: natural loop membership, exits, self-loops, sibling loops and nested loop trees.
- `token/`: token creation, literal conversion, source positions, deep copies, hashing and memory cleanup.
- `unroll/`: guarded loop cloning, label and temporary remapping, CFG rebuild and unsupported cases.

The graph tests build small CFGs directly. Dominance and nested-loop cases also check a different block list order, and the tests check memory cleanup.

```bash
make std-test                             # All standard and graph algorithm tests
make std-test STD_UTEST=std_utesting/cfg   # Dominance and CFG traversal
make std-test STD_UTEST=std_utesting/ltree # Natural loops and loop trees
make std-test STD_UTEST=std_utesting/token # Token creation and copying
make std-test STD_UTEST=std_utesting/unroll # Loop cloning before SSA
```
