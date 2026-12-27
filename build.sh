#!/bin/sh
set -eu

CLEAN=0
for arg in "$@"; do
  case "$arg" in
    --clean) CLEAN=1 ;;
    *)
      echo "usage: $0 [--clean]" >&2
      exit 1
      ;;
  esac
done

JOBS=$(nproc 2>/dev/null || getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1)

echo "building with -j${JOBS}..."

if [ "$CLEAN" -eq 1 ] && [ -f Makefile ]; then
  make clean
fi

if [ ! -f Makefile ] || [ TicTacToe.pro -nt Makefile ]; then
  qmake TicTacToe.pro
fi

make -j"$JOBS"
