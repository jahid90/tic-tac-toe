#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BIN="$SCRIPT_DIR/build/perf_bench"

"$BIN" --header
for case_name in board_ops minimax_k9_cold minimax_k9_warm minimax_k8 minimax_k5 naive_turn; do
  "$BIN" --case "$case_name" "$@"
done
