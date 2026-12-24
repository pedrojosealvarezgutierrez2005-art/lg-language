# Auditoria de los Niveles 6, 7 y 8 (PJScript / LG 8.0)

Fechas: 2026-12-24 (Nivel 6, Nivel 7 y Nivel 8).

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

# Auditoria del Nivel 7 (PJScript / LG 7.0)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel7.h` (nuevo), cambios en `lg.c`, `Makefile`, pruebas,
herramientas y documentacion. Todo el codigo nuevo es propio, en C; no se
incrustaron motores, bibliotecas ni lenguajes de otros. Se usaron solo las
bibliotecas C estandar del sistema.

## Motores nuevos revisados

1. **Expresiones regulares**: compilacion a NFA Thompson con lista de parches y
   simulacion por conjuntos de estados. Sin retroceso, por lo que evita el
   crecimiento exponencial. Limites: 2048 estados y patron de texto. `.` no
   cruza saltos de linea. `regex_buscar` devuelve la coincidencia mas larga
   desde la posicion mas a la izquierda.
2. **Compresion LZ (formato LZL1)**: coincidencias con ventana de 4096 bytes y
   longitud maxima de 130 bytes. El descompresor valida limites de entrada,
   offsets y salida maxima de 64 MiB.
3. **Base clave-valor (formato LGKV1)**: registros con longitudes acotadas,
   validacion de cabecera y de limites al cargar, guardado con archivo temporal
   y `rename` (atomico en POSIX). Hasta 16 bases abiertas. La ruta del archivo
   temporal tiene margen suficiente para la ruta de 1023 bytes.
4. **Analizador estatico**: revisa bloques `si`, `mientras`, `para`, `intentar`,
   `funcion`, `clase` y `fin`; parentesis, corchetes y llaves; funciones
   duplicadas; condiciones vacias; tabuladores, espacios al final y lineas de
   mas de 120 caracteres. Ignora comentarios y texto entre comillas.

## Compilacion

- Ubuntu 24.04, gcc, bibliotecas reales `libcurl`, `sqlite3`, `ncurses`
  (extraidas de paquetes oficiales en `/tmp/lgsysroot`, sin sudo).
- `make -B hosted` con `-O2 -Wall -Wextra`: codigo de salida 0. Sin avisos en
  `lg_nivel7.h` ni en `lg_nivel6.h`.

## Pruebas ejecutadas

- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6 y 7 y
  46 pruebas de cripto). Codigo de salida 0.
- `tests/test_nivel7.pj`: 72 comprobaciones, 0 fallos, imprime `NIVEL7 OK`.
  Cubre regex (clases, cuantificadores, grupos, anclas, escapes, UTF-8),
  compresion LZ (texto, UTF-8, texto largo, archivos), KV (poner, obtener,
  actualizar, borrar, listar, volcar, persistencia tras reabrir, limpiar) y
  analizador (codigo valido, errores, avisos, bloques anidados, clases).
- `demo_nivel7.pj`: ejecuta sin errores.
- `herramientas/analizador.pj`: ejecutada sobre `demo_nivel7.pj`,
  `tests/test_nivel7.pj` y todos los `.pj` del repositorio sin fallos.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas): sin errores en `tests/test_nivel7.pj` ni en `demo_nivel7.pj`.

## Hallazgos y correcciones en esta fase

1. La concatenacion de atomos regex devolvia el fragmento equivocado; se
   corrigio `lg7_re_concat` para conservar el estado inicial.
2. `regex_buscar` devolvia la coincidencia mas corta; se cambio a la mas larga
   desde la posicion mas a la izquierda.
3. El texto generado por el analizador podia truncar el nombre de funcion en
   el mensaje; se limito el formato con `%.60s`.
4. `kv_volcar` devolvia lista vacia ante un id invalido; se cambio a
   diccionario vacio.

## Riesgos conocidos del Nivel 7

- Regex: sin cuantificadores perezosos, sin retroreferencias, sin banderas
  (`i`, `m`, `s`), sin rangos Unicode; trabaja por bytes. Un patron muy grande
  falla con error controlado.
- LZ: el descompresor acepta hasta 64 MiB de salida; un archivo malicioso
  puede consumir CPU, aunque la ventana y la longitud estan acotadas.
- KV: guarda los valores como texto UTF-8 (sin bytes nulos); reescribe el
  archivo completo en cada cambio.
- Analizador: analisis de texto, no un comprobador de tipos ni de variables
  sin definir.
- Siguen pendientes: empaquetado final, compilador completo de todo el
  lenguaje a bytecode, WebAssembly, LSP e hilos; probar en Windows, macOS y
  Android reales. (El recolector y la VM de bytecode del Nivel 8 cubren solo
  la VM nueva; ver la auditoria del Nivel 8.)

# Auditoria del Nivel 8 (PJScript / LG 8.0)

Fecha: 2026-12-24.

## Alcance

Revision de `lg_nivel8.h` (nuevo), cambios en `lg.c`, `Makefile`, CI, pruebas
y documentacion. Todo el codigo nuevo es propio, en C; no se incrustaron
motores, bibliotecas ni lenguajes de otros. Se usaron solo las bibliotecas C
estandar del sistema y `libm`.

## Motores nuevos revisados

1. **Compilador a bytecode**: lee `.pj` por lineas, quita comentarios fuera de
   texto, separa funciones en una primera pasada y compila expresiones con
   precedencia (unario, `* / %`, `+ -`, comparaciones, `&&`, `||`), llamadas,
   listas, indices, asignaciones y bloques `si`/`sino`, `mientras`, `para`.
   Las funciones tienen parametros, variables locales (hasta 32), recursion y
   llamadas a nativas. Limites: 64 funciones, 8 parametros, 1024 constantes,
   256 globales, 65535 bytes de codigo. Errores con numero de linea.
2. **VM propia**: pila de 4096 valores, 256 marcos, 20 000 000 de pasos
   maximos, comprobacion de limites de pila, indices, saltos, constantes,
   aridad y operandos truncados. Opcodes propios con desensamblador (`--bc`)
   y ejecucion desde terminal (`--vm`).
3. **Bytecode portable `LGBYT1`**: cabecera propia, codigo, lineas, constantes,
   funciones, globales e inicio de `main` en little-endian. Al cargar se
   validan tamanos, tipos, rangos de codigo y longitudes; el hex se valida y
   se limita a 1 MiB de datos. No ejecuta bytecode arbitrario sin pasar por
   el validador y la VM.
4. **Recolector mark-sweep propio**: objetos texto, lista, funcion y modulo;
   marcas en pila, globales, tabla de modulos y modulo activo; barrido con
   lista enlazada y liberacion de memoria; umbral dinamico (minimo 64 KiB).
   La recoleccion solo se dispara al inicio del bucle de la VM, cuando todos
   los valores vivos estan en raices; durante el compilador se pausa.

## Compilacion

- Ubuntu 24.04, gcc 13.3, bibliotecas reales `libcurl`, `sqlite3`, `ncurses`
  (extraidas en `/tmp/lgsysroot`, sin sudo) y `libm`.
- `make -B hosted` con `-O2 -Wall -Wextra`: codigo de salida 0. Sin avisos en
  `lg_nivel8.h` (los avisos restantes son los historicos de `lg.c`).

## Pruebas ejecutadas

- `bash tests/run_tests.sh`: suite completa en verde (Niveles 5, 6, 7 y 8 y
  46 pruebas de cripto). Codigo de salida 0.
- `tests/test_nivel8.pj`: 56 comprobaciones, 0 fallos, imprime `NIVEL8 OK`.
  Cubre precedencia, texto, comparaciones, logica con cortocircuito,
  variables, `si`/`sino`, `mientras`, `para`, funciones recursivas (`fact`,
  `fib`), listas e indices, nativas, errores capturables de compilacion,
  ejecucion y bloque, compilacion de archivo, desensamblado, `LGBYT1`
  (guardar, cargar y ejecutar), ids invalidos y recolector GC.
- `tests/vm_programa.pj`: ejecutado con `./lg --vm` (imprime `fib(10) = 55`,
  `suma = 15`, `cuadrados = 55`) y desensamblado con `./lg --bc`.
- `demo_nivel8.pj`: ejecuta sin errores; en el bucle de 4000 iteraciones el GC
  hizo 10 recolecciones y libero 12 025 objetos; quedo con 0 objetos.
- ASAN + UBSAN (`-fsanitize=address,undefined`, `detect_leaks=0` por fugas
  historicas del interprete): 0 errores en `tests/test_nivel8.pj` y
  `demo_nivel8.pj`.

## Hallazgos y correcciones en esta fase

1. El cortocircuito `&&`/`||` hacia doble descarte del valor y vaciaba la
   pila. Se corrigio la semantica de `JF_KEEP`/`JT_KEEP`: el salto conserva el
   valor y el `POP` siguiente lo descarta cuando no se salta.
2. El acceso por indice en expresiones (`a[i]`) no existia en el compilador;
   se agrego como operacion postfija de primario.
3. El mensaje de error de ejecucion podia truncarse con aviso del compilador;
   se limito el formato con `%.*s`.
4. La tabla temporal de funciones del compilador usaba el contador de memoria
   del GC y no se descontaba; se cambio a `calloc`/`free` normales.
5. Se ajustaron las pruebas de version del Nivel 6 y 7 a `PJScript 8.0`.

## Riesgos conocidos del Nivel 8

- La VM compila un subconjunto de PJScript: aun no soporta clases, `intentar`,
  `importar`, `leer`, diccionarios, `sino si` ni acceso a objetos.
- El recolector es de detencion del mundo, de un solo hilo y solo para los
  objetos de la VM. El interprete por lineas sigue usando `val_free` manual.
- El bytecode `LGBYT1` no tiene firma ni suma de control; se valida la
  estructura, pero no se autentica el origen. No ejecutar bytecode de fuentes
  no confiables.
- Los errores de compilacion dentro de `vm_evaluar` dejan el modulo a medias
  como basura hasta la siguiente recoleccion; no hay fuga permanente.
- Sin JIT, sin WebAssembly y sin LSP; no se probo en Windows, macOS ni Android
  reales en este entorno (solo CI configurada).

## Recomendaciones

1. Ejecutar la CI en Linux, macOS y Windows antes de publicar una version.
2. No ejecutar bytecode `LGBYT1` ni `.pj` de origen desconocido.
3. Usar `vm_liberar` en programas largos que compilan muchos modulos.
4. Las siguientes ampliaciones naturales son clases/diccionarios en la VM,
   `intentar` compilado y la VM propia del interprete por lineas.
