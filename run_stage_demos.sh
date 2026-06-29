#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KEEP_OUTPUTS=0
SELECTED_STAGE="all"

usage() {
  cat <<'USAGE'
Usage:
  ./run_stage_demos.sh [--stage 1|2|3|4|5|all] [--keep]

Runs small local demos for the compiler core versions:
  1  Lexical Analysis Front End
  2  Syntax Analysis Front End
  3  Semantic Analysis and LLVM IR Generation
  4  RISC-V Backend Code Generation
  5  Optimizing RISC-V Backend

Options:
  --stage N   Run only one stage. Default: all.
  --keep      Keep the temporary demo directory and print its path.
  -h, --help  Show this help text.

Required tools:
  gcc for stages 1-2.
  g++ for stages 3-5.
  lli is optional; when available, stage 3 also executes generated LLVM IR.
USAGE
}

die() {
  printf 'ERROR: %s\n' "$1" >&2
  exit 1
}

have_cmd() {
  command -v "$1" >/dev/null 2>&1
}

need_cmd() {
  local cmd="$1"
  local stage="$2"
  if ! have_cmd "$cmd"; then
    die "$stage requires '$cmd', but it was not found in PATH."
  fi
}

print_section() {
  printf '\n== %s ==\n' "$1"
}

show_file_head() {
  local title="$1"
  local file="$2"
  local lines="${3:-40}"
  printf '\n-- %s: %s --\n' "$title" "$file"
  if [[ -s "$file" ]]; then
    sed -n "1,${lines}p" "$file"
  else
    printf '(empty or missing)\n'
  fi
}

write_basic_sysy() {
  local file="$1"
  cat >"$file" <<'SYSY'
int square(int x) {
    return x * x;
}

int main() {
    int a;
    a = 7;
    printf("%d\n", square(a));
    return 0;
}
SYSY
}

write_frontend_sysy() {
  local file="$1"
  cat >"$file" <<'SYSY'
const int base = 3;

int add(int a, int b) {
    return a + b;
}

int main() {
    int x;
    x = add(base, 4);
    if (x > 5) {
        return x;
    }
    return 0;
}
SYSY
}

write_llvm_sysy() {
  local file="$1"
  cat >"$file" <<'SYSY'
int main() {
    int a;
    a = 7;
    printf("%d\n", a * a);
    return 0;
}
SYSY
}

write_backend_sysy() {
  local file="$1"
  cat >"$file" <<'SYSY'
int main() {
    int i;
    int sum;
    i = 0;
    sum = 0;
    while (i < 5) {
        sum = sum + i;
        i = i + 1;
    }
    return sum;
}
SYSY
}

build_c() {
  local out="$1"
  shift
  gcc -O2 -std=gnu11 -Wall -Wextra -o "$out" "$@"
}

build_cpp() {
  local std="$1"
  local out="$2"
  local src="$3"
  g++ -O2 "-std=$std" -Wall -Wextra -o "$out" "$src"
}

stage1() {
  print_section "Stage 1: Lexical Analysis Front End"
  need_cmd gcc "Stage 1"

  local work="$DEMO_DIR/stage1_lexical"
  mkdir -p "$work"
  write_frontend_sysy "$work/testfile.txt"
  build_c "$work/lexer" "$ROOT_DIR/01_Lexical_Analysis_Front_End/generated_lexical_analyzer.c"

  (cd "$work" && ./lexer)
  show_file_head "Input SysY source" "$work/testfile.txt" 30
  show_file_head "Token output" "$work/output.txt" 45
}

stage2() {
  print_section "Stage 2: Syntax Analysis Front End"
  need_cmd gcc "Stage 2"

  local work="$DEMO_DIR/stage2_syntax"
  mkdir -p "$work"
  write_frontend_sysy "$work/testfile.txt"
  build_c "$work/parser" \
    "$ROOT_DIR/02_Syntax_Analysis_Front_End/generated_syntax_parser.c" \
    "$ROOT_DIR/02_Syntax_Analysis_Front_End/generated_parser_lexer.c"

  (cd "$work" && ./parser)
  show_file_head "Input SysY source" "$work/testfile.txt" 30
  show_file_head "Grammar reduction output" "$work/output.txt" 60
}

stage3() {
  print_section "Stage 3: Semantic Analysis and LLVM IR Generation"
  need_cmd g++ "Stage 3"

  local work="$DEMO_DIR/stage3_llvm_ir"
  mkdir -p "$work"
  write_llvm_sysy "$work/testfile.txt"
  build_cpp c++11 "$work/compiler" \
    "$ROOT_DIR/03_Semantic_Analysis_LLVM_IR_Generation/SysY_LLVM_IR_Compiler.cpp"

  (cd "$work" && ./compiler)
  show_file_head "Input SysY source" "$work/testfile.txt" 30
  show_file_head "Generated LLVM IR" "$work/output.ll" 70

  if have_cmd lli; then
    printf '\n-- Executing LLVM IR with lli --\n'
    (cd "$work" && lli output.ll)
  else
    printf '\n-- LLVM execution skipped: lli was not found in PATH --\n'
  fi
}

stage4() {
  print_section "Stage 4: RISC-V Backend Code Generation"
  need_cmd g++ "Stage 4"

  local work="$DEMO_DIR/stage4_riscv_backend"
  mkdir -p "$work"
  write_backend_sysy "$work/testcase.sy"
  build_cpp c++17 "$work/compiler" \
    "$ROOT_DIR/04_RISCV_Backend_Code_Generation/SysY_RISCV_Code_Generator.cpp"

  "$work/compiler" -S -o "$work/testcase.s" "$work/testcase.sy"
  show_file_head "Input SysY source" "$work/testcase.sy" 35
  show_file_head "Generated RISC-V assembly" "$work/testcase.s" 80
}

stage5() {
  print_section "Stage 5: Optimizing RISC-V Backend"
  need_cmd g++ "Stage 5"

  local work="$DEMO_DIR/stage5_optimizing_backend"
  mkdir -p "$work"
  write_backend_sysy "$work/testcase.sy"
  build_cpp c++17 "$work/compiler" \
    "$ROOT_DIR/05_Optimizing_RISCV_Backend/SysY_Optimizing_RISCV_Compiler.cpp"

  "$work/compiler" -S -o "$work/testcase_O0.s" "$work/testcase.sy"
  "$work/compiler" -S -o "$work/testcase_O1.s" "$work/testcase.sy" -O1
  show_file_head "Input SysY source" "$work/testcase.sy" 35
  show_file_head "Generated RISC-V assembly without -O1" "$work/testcase_O0.s" 55
  show_file_head "Generated RISC-V assembly with -O1" "$work/testcase_O1.s" 55
}

run_selected_stages() {
  case "$SELECTED_STAGE" in
    all)
      stage1
      stage2
      stage3
      stage4
      stage5
      ;;
    1) stage1 ;;
    2) stage2 ;;
    3) stage3 ;;
    4) stage4 ;;
    5) stage5 ;;
    *) die "unknown stage: $SELECTED_STAGE" ;;
  esac
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --stage)
      [[ $# -ge 2 ]] || die "--stage requires 1, 2, 3, 4, 5, or all"
      SELECTED_STAGE="$2"
      shift 2
      ;;
    --keep)
      KEEP_OUTPUTS=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      die "unknown argument: $1"
      ;;
  esac
done

case "$SELECTED_STAGE" in
  all|1|2|3|4|5) ;;
  *) die "--stage must be 1, 2, 3, 4, 5, or all" ;;
esac

DEMO_DIR="$(mktemp -d "${TMPDIR:-/tmp}/compiler-core-demos.XXXXXX")"

cleanup() {
  if [[ "$KEEP_OUTPUTS" -eq 1 ]]; then
    printf '\nDemo outputs kept at: %s\n' "$DEMO_DIR"
  else
    rm -rf "$DEMO_DIR"
  fi
}
trap cleanup EXIT

printf 'Compiler core demo workspace: %s\n' "$DEMO_DIR"
run_selected_stages
printf '\nDemo finished.\n'
