#!/usr/bin/env bash
set -u

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEMO_SCRIPT="$ROOT_DIR/run_stage_demos.sh"

fail() {
  printf 'FAIL: %s\n' "$1" >&2
  exit 1
}

require_contains() {
  local file="$1"
  local pattern="$2"
  if ! grep -q -- "$pattern" "$file"; then
    printf '%s\n' "--- $file ---" >&2
    sed -n '1,160p' "$file" >&2
    fail "expected pattern not found: $pattern"
  fi
}

if [[ ! -x "$DEMO_SCRIPT" ]]; then
  fail "run_stage_demos.sh must exist and be executable"
fi

HELP_OUT="$(mktemp)"
STAGE_OUT="$(mktemp)"
FULL_OUT="$(mktemp)"
trap 'rm -f "$HELP_OUT" "$STAGE_OUT" "$FULL_OUT"' EXIT

"$DEMO_SCRIPT" --help >"$HELP_OUT" 2>&1 || fail "--help should exit successfully"
require_contains "$HELP_OUT" "Usage:"
require_contains "$HELP_OUT" "--stage"
require_contains "$HELP_OUT" "--keep"

"$DEMO_SCRIPT" --stage 1 >"$STAGE_OUT" 2>&1 || fail "--stage 1 should run successfully"
require_contains "$STAGE_OUT" "Stage 1: Lexical Analysis Front End"
require_contains "$STAGE_OUT" "Token output"

"$DEMO_SCRIPT" >"$FULL_OUT" 2>&1 || fail "full demo should run successfully"
require_contains "$FULL_OUT" "Stage 1: Lexical Analysis Front End"
require_contains "$FULL_OUT" "Stage 2: Syntax Analysis Front End"
require_contains "$FULL_OUT" "Stage 3: Semantic Analysis and LLVM IR Generation"
require_contains "$FULL_OUT" "Stage 4: RISC-V Backend Code Generation"
require_contains "$FULL_OUT" "Stage 5: Optimizing RISC-V Backend"

printf 'PASS: run_stage_demos.sh smoke tests passed\n'
