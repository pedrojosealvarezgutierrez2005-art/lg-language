# Auditoria del Nivel 6 (PJScript / LG 6.0)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel6.h`, cambios en `lg.c`, `lg_extras.h`, pruebas y
documentacion. Se comprobo que no se incrustan motores de otros lenguajes:
todo el codigo del lenguaje y de las herramientas es propio, en C o en `.pj`.

## Compilacion

- Entorno: Ubuntu 24.04, gcc, bibliotecas reales `libcurl`, `sqlite3`,
  `ncurses` y `openssl` (cabeceras y bibliotecas de desarrollo extraidas de
  los paquetes oficiales en `/tmp/lgsysroot` porque el entorno no tiene sudo).
- Orden: `make -B hosted` con rutas reales de cabeceras y bibliotecas.
- Resultado: compilacion correcta (codigo de salida 0). Avisos restantes:
  funciones estaticas sin uso en cabeceras antiguas y valores de retorno de
  `fgets` en `lg.c` (preexistentes). Sin errores en `lg_nivel6.h`.

## Pruebas ejecutadas

- `tests/run_tests.sh`: suite completa en verde (Nivel 5 y Nivel 6).
- `tests/test_crypto.c`: 46 pruebas de cripto contra OpenSSL 3.0.13 y
  RFC 8439, incluida prueba de 200 rondas aleatorias de AEAD.
- `tests/test_nivel6.pj`: 75 comprobaciones propias de biblioteca, archivos,
  formateador, paquetes, procesos, argumentos y traza.
- `tests/test_ffi.pj`: 5 comprobaciones de FFI con `libm.so.6` (Linux).
- `tests/error_pila.pj`: comprueba la pila de llamadas en errores no capturados.
- `herramientas/gestor.pj`: instalar y listar el paquete de ejemplo.
- ASAN + UBSAN: sin errores en `tests/test_nivel6.pj`, `tests/test_crypto.c`
  y `tests/test_mejoras.pj` (con `detect_leaks=0` por fugas historicas del
  interprete).

## Hallazgos y correcciones en esta fase

1. El interprete no mostraba la pila de llamadas. Se corrigio `error_suave` y
   se agrego la pila a los dos caminos de llamada de funciones de usuario.
2. El formateador agregaba una linea vacia al final. Se corrigio.
3. Las plantillas de paquetes tenian `strncpy` con posible truncamiento. Se
   cambio a `snprintf` con limite explicito.
4. Se corrigio la revision anterior de `lg_mejoras.h`: controles de memoria,
   decodificador hex local, version de paquete y vectores de cripto.

## Riesgos conocidos y pendientes

- Memoria manual (`val_free`): no hay recolector de basura. Un programa que
  crea valores grandes en un bucle puede consumir memoria.
- FFI, procesos y `borrar_archivo` son potentes y peligrosos. Usarlos solo en
  equipos propios o con autorizacion escrita.
- La VM no compila todo el lenguaje a bytecode. El interprete sigue siendo
  por lineas.
- No hay compilador a WebAssembly ni motor de navegador propio.
- No se probo en Windows, macOS ni Android en este entorno. La CI
  multiplataforma ejecuta compilacion y pruebas basicas cuando hay runner.
- No hay comprobador estatico de tipos ni JIT.
- El gestor de paquetes es local; no hay servidor de paquetes en red.

## Recomendaciones

1. Ejecutar la CI en los tres sistemas antes de publicar una version.
2. No cargar bibliotecas nativas ni ejecutar paquetes de origen desconocido.
3. Tratar `autodestruir` y `borrar_archivo` con respaldo previo.
4. Seguir usando PBKDF2-HMAC-SHA256 + ChaCha20-Poly1305 para secretos.
