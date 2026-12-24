#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./lg --vm-demo | grep -q "20"
./lg test_ia_oficio.pj | grep -q "Pred 1 XOR 0"
./lg test_http.pj | grep -q "200"
./lg test_extras.pj > /tmp/lg_test_extras.out
./lg test_extras.pj | grep -q "125d4e68eacb85aacda4be634242c1d426a5b644a8aac8ee46431a6c71d4c12c"
./lg test_extras.pj | grep -q "b64: PJScript"
./lg test_extras.pj | grep -q "xor: secreto"
./lg test_extras.pj | grep -q "X|0> prob 1: 1"
./lg demo_extras.pj | grep -q "Estado de Bell: 0.7071"
./lg demo_extras.pj | grep -q "WAV guardado: 1"
rm -f escala.wav

echo "OK: suite base del Nivel 5 en verde"
