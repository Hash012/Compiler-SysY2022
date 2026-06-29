# Competition SysY Compiler

This directory contains a self-contained C++17 compiler for the competition
task. It translates SysY source files to 64-bit RISC-V assembly.

## Build

```sh
g++ -std=c++17 -O2 Compiler.cpp -o compiler
```

The implementation uses only the C++ standard library. It does not call clang,
LLVM, GCC, parser generators, or other compiler tooling from inside the
submitted compiler.

## Usage

```sh
./compiler -S -o testcase.s testcase.sy
./compiler -S -o testcase.s testcase.sy -O1
```

`-O1` enables conservative constant folding and branch simplification during
code generation.

## Local Verification

```sh
./run_tests.sh
```

The script builds `compiler`, generates assembly for the included SysY fixtures,
and checks the output. If `riscv64-linux-gnu-gcc` and `qemu-riscv64` are
available, it also links and executes the generated RISC-V programs with a small
local runtime stub for runtime-call tests.

