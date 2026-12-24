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

# Modulo lg_mejoras.h
./lg test_mejoras.pj | grep -q "a_cadena lista: \[1,2,3\]"
./lg test_mejoras.pj | grep -q "formato: Hola Ana, tienes 3"
./lg test_mejoras.pj | grep -q "descifrado: mensaje secreto ñ"
./lg test_mejoras.pj | grep -q "clave mala: 1"
printf 'Pedro\n' | ./lg demo_mejoras.pj | grep -q "Descifrado: Mi mensaje privado"

echo "OK: suite base del Nivel 5 en verde"
