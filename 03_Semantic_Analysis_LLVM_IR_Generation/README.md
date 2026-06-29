# Semantic Analysis and LLVM IR Generation

Canonical file:

- `SysY_LLVM_IR_Compiler.cpp`

Original source path:

- `Intermediate_code_generation/compiler.cpp`

This version is a single-file compiler that reads `testfile.txt` and writes
`output.ll`. It contains handwritten lexical analysis, recursive-descent
parsing, AST construction, semantic handling, and LLVM IR emission.
