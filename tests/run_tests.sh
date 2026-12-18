#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./lg --vm-demo | grep -q "20"
./lg test_ia_oficio.pj | grep -q "Pred 1 XOR 0"
./lg test_http.pj | grep -q "200"

echo "OK: suite base del Nivel 5 en verde"
