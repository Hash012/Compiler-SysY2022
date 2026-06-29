# RISC-V Backend Code Generation

Canonical file:

- `SysY_RISCV_Code_Generator.cpp`

Original source path:

- `Target_code_generation/Compiler.cpp`

This version translates SysY source files to 64-bit RISC-V assembly using the
required command-line contract:

```sh
compiler -S -o testcase.s testcase.sy
```

It is retained as the non-competition backend stage before the later optimizing
competition compiler.
