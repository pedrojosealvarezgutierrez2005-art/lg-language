#!/usr/bin/env bash
# Compila LG / PJScript para el sistema actual.
# Uso: bash scripts/compilar_todo.sh [linux|macos|windows|servidor]
set -euo pipefail
cd "$(dirname "$0")/.."

TIPO="${1:-}"
if [ -z "$TIPO" ]; then
  case "$(uname -s)" in
    Linux*)  TIPO=linux ;;
    Darwin*) TIPO=macos ;;
    MINGW*|MSYS*|CYGWIN*) TIPO=windows ;;
    *) TIPO=linux ;;
  esac
fi

case "$TIPO" in
  linux)
    gcc -O2 -DPJ_HAS_EVAL_LINEA -o lg lg.c -lncurses -lcurl -lsqlite3 -lm
    echo "OK: ./lg (Linux)"
    ;;
  macos)
    clang -O2 -DPJ_HAS_EVAL_LINEA -o lg lg.c -lncurses -lcurl -lsqlite3 -lm
    echo "OK: ./lg (macOS)"
    ;;
  windows)
    CC="${CC_WIN:-x86_64-w64-mingw32-gcc}"
    "$CC" -O2 -DPJ_HAS_EVAL_LINEA -o lg.exe lg.c -lncurses -lcurl -lsqlite3 -lm -lws2_32 -lbcrypt
    echo "OK: lg.exe (Windows)"
    ;;
  servidor)
    gcc -O2 -DPJ_HAS_EVAL_LINEA -o lg lg.c -lncurses -lcurl -lsqlite3 -lm
    ./lg servidor_web.pj
    ;;
  apk|android)
    bash apk-builder/build.sh "${2:-MiApp}" "${3:-demo16.pj}"
    ;;
  *)
    echo "Uso: bash scripts/compilar_todo.sh [linux|macos|windows|servidor|apk]"
    exit 1
    ;;
esac
