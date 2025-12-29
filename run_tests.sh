#!/usr/bin/env bash
set -euo pipefail

# ---------- Build ----------
CXX="${CXX:-g++}"
CXXFLAGS="${CXXFLAGS:--std=c++20 -O2 -Wall -Wextra -pedantic}"

BIN="./parser"

echo "Building..."
$CXX $CXXFLAGS parser_main.cpp -o "$BIN"
echo "Built: $BIN"
echo

# ---------- Colors ----------
GREEN="\033[0;32m"
RED="\033[0;31m"
YELLOW="\033[1;33m"
RESET="\033[0m"

# ---------- Runner ----------
run_dir () {
  local dir="$1"
  local expected="$2"   # "Success" or "Error"

  if [[ ! -d "$dir" ]]; then
    echo -e "${YELLOW}Warning:${RESET} '$dir' folder not found; skipping."
    return 0
  fi

  echo "== Running $dir tests (expect: $expected) =="

  local total=0
  local passed=0

  shopt -s nullglob
  local files=("$dir"/*.txt)
  shopt -u nullglob

  if [[ ${#files[@]} -eq 0 ]]; then
    echo -e "${YELLOW}Warning:${RESET} No .txt files in '$dir'."
    echo
    return 0
  fi

  for f in "${files[@]}"; do
    total=$((total + 1))

    # Capture only the first line of output (your program prints one line)
    out="$("$BIN" "$f" 2>/dev/null | head -n 1 || true)"

    if [[ "$out" == "$expected" ]]; then
      passed=$((passed + 1))
      echo -e "${GREEN}[PASS]${RESET} $f -> $out"
    else
      echo -e "${RED}[FAIL]${RESET} $f -> got '${out:-<no output>}' expected '$expected'"
    fi
  done

  echo "Summary: $passed/$total passed"
  echo
}

# ---------- Execute ----------
run_dir "Pass" "Success"
run_dir "Fail" "Error"
