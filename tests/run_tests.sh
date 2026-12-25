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
./lg test_mejoras.pj > /tmp/lg_test_mejoras.out
grep -q "a_cadena lista: \[1,2,3\]" /tmp/lg_test_mejoras.out
grep -q "formato: Hola Ana, tienes 3" /tmp/lg_test_mejoras.out
grep -q "descifrado: mensaje secreto ñ" /tmp/lg_test_mejoras.out
grep -q "clave mala: 1" /tmp/lg_test_mejoras.out
grep -q "paquete roto: 1" /tmp/lg_test_mejoras.out
printf 'Pedro\n' | ./lg demo_mejoras.pj | grep -q "Descifrado: Mi mensaje privado"

# Vectores de lg_crypto.h contra OpenSSL y RFC 8439
${CC:-gcc} -O2 -Wall -Wextra -I. tests/test_crypto.c -o /tmp/lg_test_crypto
/tmp/lg_test_crypto

# Nivel 6: biblioteca estandar, archivos, herramientas, paquetes, FFI y trazas
TMPHOME=$(mktemp -d)
HOME="$TMPHOME" ./lg tests/test_nivel6.pj > /tmp/lg_test_nivel6.out
grep -q "NIVEL6 OK" /tmp/lg_test_nivel6.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel6.out
if [ "$(uname -s)" = "Linux" ]; then
  ./lg tests/test_ffi.pj | grep -q "FFI OK"
fi
./lg tests/error_pila.pj 2> /tmp/lg_error_pila.err || true
grep -q "en interna" /tmp/lg_error_pila.err
grep -q "en externa" /tmp/lg_error_pila.err
LG_TRAZA=1 ./lg tests/proceso_hijo.pj 2> /tmp/lg_traza.err | grep -q "hijo-ok"
grep -q "\[traza\]" /tmp/lg_traza.err
HOME="$TMPHOME" ./lg herramientas/gestor.pj instalar paquetes/ejemplo_saludo.lgpkg | grep -q "instalar: 1"
HOME="$TMPHOME" ./lg herramientas/gestor.pj listar | grep -q "ejemplo_saludo 1.0.0"
rm -rf "$TMPHOME" tmp_nivel6.txt tmp_formato.pj tmp_formato.pj.bak

# Nivel 7: motores propios (regex, compresion LZ, clave-valor, analizador)
./lg tests/test_nivel7.pj > /tmp/lg_test_nivel7.out
grep -q "NIVEL7 OK" /tmp/lg_test_nivel7.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel7.out
rm -f tmp7_datos.kv tmp7_datos.kv.tmp tmp7_lz.txt tmp7_lz.bin tmp7_lz.out

# Nivel 8: compilador a bytecode, VM propia y recolector mark-sweep
./lg tests/test_nivel8.pj > /tmp/lg_test_nivel8.out
grep -q "NIVEL8 OK" /tmp/lg_test_nivel8.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel8.out
./lg --vm tests/vm_programa.pj > /tmp/lg_vm_programa.out
grep -q "fib(10) = 55" /tmp/lg_vm_programa.out
grep -q "suma = 15" /tmp/lg_vm_programa.out
grep -q "cuadrados = 55" /tmp/lg_vm_programa.out
./lg --bc tests/vm_programa.pj | grep -q "LLAMA"
./lg --vm-demo | grep -q "20"
rm -f tmp8_prog.pj

# Nivel 8 ampliado: clases, diccionarios, intentar/capturar y sino si
./lg tests/test_nivel8_extra.pj > /tmp/lg_test_nivel8_extra.out
grep -q "NIVEL8 AMPLIADO OK" /tmp/lg_test_nivel8_extra.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel8_extra.out
./lg --vm tests/vm_objetos.pj > /tmp/lg_vm_objetos.out
grep -q "saldo = 120" /tmp/lg_vm_objetos.out
grep -q "movimientos = {ingresos: 1, gastos: 1}" /tmp/lg_vm_objetos.out
grep -q "error capturado:" /tmp/lg_vm_objetos.out
./lg --bc tests/vm_objetos.pj | grep -q "NUEVO"
./lg --bc tests/vm_objetos.pj | grep -q "METODO"
./lg --bc tests/vm_objetos.pj | grep -q "PROPIEDAD_SET"
./lg --bc tests/vm_objetos.pj | grep -q "DICT"
./lg --bc tests/vm_objetos.pj | grep -q "FIN_TRY"
./lg demo_nivel8.pj > /tmp/lg_demo_nivel8.out
grep -q "120 holgada" /tmp/lg_demo_nivel8.out
grep -q "capturado 1" /tmp/lg_demo_nivel8.out

# Nivel 9: pipelines (|>) y ADN nativo
./lg tests/test_nivel9.pj > /tmp/lg_test_nivel9.out
grep -q "NIVEL9 OK" /tmp/lg_test_nivel9.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel9.out
./lg demo_nivel9.pj > /tmp/lg_demo_nivel9.out
grep -q "Pipeline numerico: 13" /tmp/lg_demo_nivel9.out
grep -q "ARN: UACCGGUAACAUUACCCGGCGACU" /tmp/lg_demo_nivel9.out
grep -q "Proteina: MAIVMGR" /tmp/lg_demo_nivel9.out
grep -q "Original intacto: 1" /tmp/lg_demo_nivel9.out
grep -q "Error capturado: 1" /tmp/lg_demo_nivel9.out

# Nivel 10: motores propios (memoria viva, cuantica, multi-realidad, reversible, fisica, aprendizaje)
./lg tests/test_nivel10.pj > /tmp/lg_test_nivel10.out
grep -q "NIVEL10 OK" /tmp/lg_test_nivel10.out
grep -q "FALLOS: 0" /tmp/lg_test_nivel10.out
./lg demo_nivel10.pj > /tmp/lg_demo_nivel10.out
grep -q "Backend cuantico: simulado" /tmp/lg_demo_nivel10.out
grep -q "Plan realidad: cpu cpu_nativa" /tmp/lg_demo_nivel10.out
grep -q "Ejecucion politica resultado: 42" /tmp/lg_demo_nivel10.out
grep -q "Reversible x: 7" /tmp/lg_demo_nivel10.out
grep -q "Velocidad luz: 299792458" /tmp/lg_demo_nivel10.out
grep -q "Sugerencias: \[guardar -> Ctrl+S\]" /tmp/lg_demo_nivel10.out

# Unificacion interprete/VM: Nivel 9 y Nivel 10 disponibles bajo --vm y --bc
./lg --vm tests/test_vm_unificacion.pj > /tmp/lg_vm_unificacion.out
grep -q "PRUEBAS: 10, FALLOS: 0" /tmp/lg_vm_unificacion.out
./lg --bc tests/test_vm_unificacion.pj | grep -q "LLAMA"

# LSP: servidor minimo
python3 - <<'PY'
import json, subprocess
text="funcion foo(x)\n    retornar x\nfin\n"
m1={"jsonrpc":"2.0","id":1,"method":"initialize","params":{"processId":None,"rootUri":None,"capabilities":{}}}
m2={"jsonrpc":"2.0","method":"textDocument/didOpen","params":{"textDocument":{"uri":"file:///t.pj","languageId":"pjscript","version":1,"text":text}}}
m3={"jsonrpc":"2.0","id":2,"method":"shutdown","params":None}
m4={"jsonrpc":"2.0","method":"exit","params":None}
data=b""
for m in (m1,m2,m3,m4):
    s=json.dumps(m,separators=(",",":"))
    data+=f"Content-Length: {len(s)}\r\n\r\n{s}".encode()
p=subprocess.run(["./lg","--lsp"],input=data,capture_output=True)
assert b"publishDiagnostics" in p.stdout, p.stdout
print("LSP OK")
PY

# Depurador VM
printf 'c\n' | ./lg --dbg tests/vm_programa.pj > /tmp/lg_dbg.out 2>&1
grep -q "fib(10) = 55" /tmp/lg_dbg.out

# Smoke test AST
printf 'x = 5\ny = x * 2 + 1\nimprimir y\nsi y > 10\n    imprimir "grande"\nsino\n    imprimir "pequeno"\nfin\nmientras x < 8\n    x = x + 1\n    imprimir x\nfin\n' > /tmp/lg_ast_smoke.pj
./lg --ast /tmp/lg_ast_smoke.pj > /tmp/lg_ast.out 2>&1
grep -q "11" /tmp/lg_ast.out
grep -q "grande" /tmp/lg_ast.out

echo "OK: suite base del Nivel 5, Nivel 6, Nivel 7, Nivel 8 ampliado, Nivel 9, Nivel 10, unificacion VM, depurador, LSP y AST en verde"
