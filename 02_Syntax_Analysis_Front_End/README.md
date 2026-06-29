# Syntax Analysis Front End

Canonical files:

- `sysy_syntax_parser.bison`
- `sysy_parser_lexer.flex`

Included generated files:

- `generated_syntax_parser.c`
- `generated_syntax_parser.h`
- `generated_parser_lexer.c`

Original source path:

- `Syntax_analyzer1/`

Selection rationale:

`Syntax_analyzer1/parser.y` is selected because its `CompUnit` rule uses a
single wrapper reduction and prints `<CompUnit>` once. The newer
`Syntax_analyzer/parser.y` uses recursive `CompUnit` reductions that can print
the root node multiple times for programs with multiple top-level units, which
does not match the syntax-analysis assignment contract.
